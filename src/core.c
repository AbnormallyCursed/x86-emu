#include <stdint.h>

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

void step(struct core64* ctx)
{
    /* 
     * Generally speaking, the instruction cycle is expected to change quite a lot
     * throughout the creation of this emulator. I still am micro-optimizing it here
     * because I think it's fun and a little bit more challenging.
     * From what I recall x86 instructions are at most 15 bytes, so we read 8-bytes
     * with one load, if we need more, we do a second load.
     * We simply use bitwise operations to read specific bytes!
     */

    uint64_t qword = memory_device_read64(ctx->ram, ctx->rip);
    uint8_t legacy_prefix_1;
    uint8_t legacy_prefix_2;
    uint8_t legacy_prefix_3;
    uint8_t legacy_prefix_4;
    uint8_t rex_prefix;
    uint8_t primary_opcode;
    enum opcode_group opc_group;

    for (uint8_t i; i < 15; i++) {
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
            most of the time it uses the last-specified prefix. 
            NOTE: I am completely uncertain as to whether or not this system is sufficient 
            for "mandatory prefixes" to work right
            */
            if (byte == PF_LOCK || byte == PF_REPNE_REPNZ || byte == PF_REPE_REPZ) {
                legacy_prefix_1 = byte;
            } else if (byte == PF_OSOP) {
                legacy_prefix_3 = byte;
            } else if (byte == PF_ASOP) {
                legacy_prefix_4 = byte;
            } else {
                legacy_prefix_2 = byte;
            }

            // This architecture is.. something special
            // So if a legacy prefix comes after a REX, the REX is invalidated, no #GP
            rex_prefix = 0;
            continue;
        }

        /* REX */
        if ((byte & 0xF0) == 0x40) {
            rex_prefix = byte;
            continue;
        }

        /* OPCODE */
        if (byte != 0x0F) {
            // 1-byte opcode: PO
            opc_group = SINGLE_BYTE;
            primary_opcode = byte;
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

                opc_group = TRIPLE_BYTE;
                primary_opcode = read_byte_from_qword(qword, i);
            } else {
                // 2-byte-opcode: 0x0F PO
                opc_group = DOUBLE_BYTE;
                primary_opcode = byte;
            }
        }

        /* Increment RIP and break */
        if (i >= 8) {
            ctx->rip += i-8; // It was already incremented +8
        } else {
            ctx->rip += i;
        }

        break;
    }

    /* We have finished basic decoding, instructions themselves are to handle any further decoding */
    // uhh I'f I'm being honest this is where things start getting actually spooky because of pure complexity
    // probably going to work on a instruction compiler similar to what I made in https://github.com/AbnormallyCursed/i386-RBLX
}