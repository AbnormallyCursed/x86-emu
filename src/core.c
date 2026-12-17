#include <stdint.h>
#include <string.h>

#include "single_byte.h"
#include "memory_device.h"
#include "decoder_data.h"
#include "core.h"

static inline bool is_long_mode() 
{
    return false;
}

static inline uint8_t read_byte_from_qword(uint64_t qword, uint8_t i)
{
    return (qword >> (i * 8)) & 0xFF;
}

static void ud_unimplemented(struct core64* ctx, struct decoded_instr decoded) {
    (void)ctx;
    (void)decoded;
    // Raise #UD exception or log unimplemented opcode
    return;
}

/* NOTE: this map is redundant, but I am keeping it here for context 
so I can have this comment make sense in the future:

As according to: https://wiki.osdev.org/X86-64_Instruction_Encoding#Registers
I think I am just misconceiving the encodings.
Although you have to admit, thinking they're in alphabetical order was a nice thought

I previously assumed: EAX, EBX, etc.. now I am enlightened, we must update systems
to reflect this though!
 */
static const uint8_t rm_to_reg_map[8] = {
    [0b000] = 0, // EAX
    [0b001] = 2, // ECX
    [0b010] = 3, // EDX
    [0b011] = 1, // EBX
    [0b100] = 6, // ESP
    [0b101] = 7, // EBP
    [0b110] = 4, // ESI
    [0b111] = 5, // EDI
};

// TODO: just make a function in memory device that fetches sign extended variants
// these are honestly just here because I think it makes the code look nicer
static int32_t fetch_disp32(struct core64* ctx) {
    int32_t disp = (int32_t)memory_device_read32(ctx->ram, ctx->rip);
    ctx->rip += 4;
    return disp;
}

static int8_t fetch_disp8(struct core64* ctx) {
    int8_t disp = (int8_t)memory_device_read8(ctx->ram, ctx->rip);
    ctx->rip += 1;
    return disp;
}

// TODO: REX prefix interacting with mod r/m
// NOTE: The "no index" check uses the full 4-bit index so R12 is a valid index
uint64_t modrm_effective_address(struct core64* ctx, modrm_t modrm) {
    uint64_t address;

    if (modrm.rm == 0b100) {
        /* SIB BYTE */
        sib_byte_t sib = fetch_sib(ctx);
        if (sib.index != 0b100) { // 0b100 = no index
            address += ctx->reg64[sib.index] << sib.scale;
        }
        if (sib.base == 0b101 && modrm.mod == 0b00) {
            address += fetch_disp32(ctx); // no base
        } else {
            address += ctx->reg64[sib.base];
        }
    } else if (modrm.mod == 0b00 && modrm.rm == 0b101) {
        /* RIP-RELATIVE DISP32 */
        int32_t disp = fetch_disp32(ctx);
        /* 
        TODO/NOTE: instructions where an immediate follows, i.e cmp dword [rip+x], imm8 
        from what I understand the offset is meant to be relative to the NEXT instruction..
        but I want to wait to confirm especially because this changes how I decode somewhat
        */
        return ctx->rip + disp;   // RIP-relative
    } else {
        /* INDIRECT REGISTER ADDRESSING */
        address = ctx->reg64[modrm.rm];
    }

    /* DISPLACEMENTS */
    if (modrm.mod == 0b10) {
        address += fetch_disp32(ctx);
    } else if (modrm.mod == 0b01) {
        address += fetch_disp8(ctx);
    }

    return address;
}

uint64_t modrm_read64mode(struct core64* ctx, modrm_t modrm) {
    if (modrm.mod == 0b11) {
        /* DIRECT REGISTER ADDRESSING */
        return ctx->reg64[modrm.rm];
    }

    /* Compartmentalized for the sake of instructions like LEA */
    return memory_device_read64(ctx->ram, modrm_effective_address(ctx, modrm));
}

void step(struct core64* ctx)
{
    uint64_t qword = memory_device_read64(ctx->ram, ctx->rip);
    struct decoded_instr instr;
    enum opcode_group opc_group;
    uint8_t i;

    memset(&instr, 0, sizeof(struct decoded_instr));

    for (i = 0; i < 15; i++) {
        if (i == 8) {
            /* We already read the previous 8 bytes, 
               so it *should* be safe to increment RIP & reuse the qword var */
            ctx->rip += 8;
            qword = memory_device_read64(ctx->ram, ctx->rip);
        }

        uint8_t byte = read_byte_from_qword(qword, i);
        
        /* LEGACY PREFIX */
        if (byte_is_prefix(byte)) {
            /* We are doing this for the sake of accuracy, 
            although when there are two or more prefixes from a group the behavior is undefined, 
            most of the time it uses the last-specified prefix. */
            if (byte == PF_LOCK || byte == PF_REPNE_REPNZ || byte == PF_REPE_REPZ) {
                instr.legacy_prefix_1 = byte;
            } else if (byte == PF_OSOP) {
                instr.legacy_prefix_3 = byte;
            } else if (byte == PF_ASOP) {
                instr.legacy_prefix_4 = byte;
            } else {
                instr.legacy_prefix_2 = byte;
            }

            // This architecture is.. something special
            // So if a legacy prefix comes after a REX, the REX is invalidated, no #GP
            instr.rex_byte = 0;
            continue;
        }

        /* REX */
        if ((byte & 0xF0) == 0x40) {
            instr.rex_byte = byte;
            continue;
        }
        
        /* OPCODE */
        if (byte != 0x0F) {
            // 1-byte opcode: PO
            opc_group = SINGLE_BYTE;
            instr.primary_opcode = byte;
        } else {
            i++;
            if (i > 7) {
                ctx->rip += 8;
                qword = memory_device_read64(ctx->ram, ctx->rip);
            }
            byte = read_byte_from_qword(qword, i);
            
            if (byte == 0x38 || byte == 0x3A) {
                // 3-byte-opcode: 0x0F (0x38/0x3A) PO
                // TODO: we don't store whether or not it's 0x38/0x3A, we probably should
                i++;
                if (i > 7) {
                    ctx->rip += 8;
                    qword = memory_device_read64(ctx->ram, ctx->rip);
                }

                opc_group = byte == 0x38 ? TRIPLE_BYTE_38 : TRIPLE_BYTE_3A;
                instr.primary_opcode = read_byte_from_qword(qword, i);
            } else {
                // 2-byte-opcode: 0x0F PO
                opc_group = DOUBLE_BYTE;
                instr.primary_opcode = byte;
            }
        }

        /* Increment RIP and break */
        if (i >= 8) {
            ctx->rip += (i-8)+1; // It was already incremented +8
        } else {
            ctx->rip += i+1;
        }
        
        break;
    }

    if (instr.rex_byte != 0) {
        pf_rex_t rex = instr.rex;
        uint8_t rex_byte = instr.rex_byte;
        rex.w = (rex_byte >> 3) & 0x1;
        rex.r = (rex_byte >> 2) & 0x1;
        rex.x = (rex_byte >> 1) & 0x1;
        rex.b =  rex_byte       & 0x1;
    }

    if (opc_group == SINGLE_BYTE) {
        InstrPtr fn = single_byte_map[instr.primary_opcode];
        if (!fn) {
            fn = ud_unimplemented;
        }
        return fn(ctx, instr);
    }

    /* We have finished basic decoding, instructions themselves are to handle any further decoding */
    // uhh I'f I'm being honest this is where things start getting actually spooky because of pure complexity
    // probably going to work on a instruction compiler similar to what I made in https://github.com/AbnormallyCursed/i386-RBLX
}