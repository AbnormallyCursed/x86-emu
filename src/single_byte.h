#include <stdint.h>
#include <stdio.h>
#include "core.h"
#include "decoder_data.h"

void nop(struct core64* ctx, struct decoded_instr inst) {
    if (inst.legacy_prefix_1 == PF_LOCK) {
        // What do you MEAN 'nop' raises #UD if LOCK is present
        // the no operation that does an operation...
        return;
    }

    return;
}

void add_Evqp_Gvqp(struct core64* ctx, struct decoded_instr inst) {
    modrm_t modrm = fetch_modrm(ctx);
    decoded_rex rex = inst.rex;
    uint64_t a;
    uint64_t b;
    uint64_t res;
    int width_bits;

    if (inst.rex.w == 1) {
        // r/m64, r64
        width_bits = 64;
        a = modrm_read64(ctx, modrm, inst);
        b = MODRM_REG64;
        res = a+b;
        modrm_write64(ctx, modrm, inst, res);
    } else if (inst.legacy_prefix_3 == PF_OSOP) {
        // r/m16, r16
        width_bits = 16;
        a = modrm_read16(ctx, modrm, inst);
        b = MODRM_REG16;
        res = a+b;
        modrm_write16(ctx, modrm, inst, res);
    } else {
        // r/m32, r32
        width_bits = 32;
        a = modrm_read32(ctx, modrm, inst);
        b = MODRM_REG32;
        res = a+b;
        modrm_write32(ctx, modrm, inst, res);
    }

    /* 
     * Updates RFLAGS for testing. Note: realistically speaking, computing all 6 flags
     * on every instruction is redundant, this system is here temporarily for testing
     * but the future hope would be to store the last operation's data (a,b,res,width)
     * and then compute it as needed (e.g, Jcc)
    */
    uint64_t* rflags = &ctx->rflags;
    uint64_t mask = (width_bits == 64) ? ~0ULL : ((1ULL << width_bits) - 1);
    uint64_t sign_bit = 1ULL << (width_bits - 1);
    a &= mask; b &= mask; res &= mask;
    uint64_t new_flags = calc_common_flags(res, width_bits);
    if (res < a) new_flags |= RFLAGS_CF; // note: For ADC with CF=1, use (res <= a)?
    if (~(a ^ b) & (a ^ res) & sign_bit) new_flags |= RFLAGS_OF;
    if ((a ^ b ^ res) & 0x10) new_flags |= RFLAGS_AF;
    *rflags = (*rflags & ~STATUS_FLAGS_MASK) | new_flags | RFLAGS_FIXED;
}

typedef void (*InstrPtr)(struct core64* ctx, struct decoded_instr inst);
static const InstrPtr single_byte_map[256] = { 
    [0x01] = add_Evqp_Gvqp,
    [0x90] = nop,
};