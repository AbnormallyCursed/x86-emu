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
    uint8_t src_index = (inst.rex.r << 3) | modrm.reg;
    printf("modrm.reg=%d\n", modrm.reg);
    if (inst.rex.w == 1) {
        // r/m64, r64
        uint64_t result = modrm_read64(ctx, modrm, inst) + ctx->reg64[src_index];
        modrm_write64(ctx, modrm, inst, result);
    } else if (inst.legacy_prefix_3 == PF_OSOP) {
        // r/m16, r16
        uint64_t result = (modrm_read16(ctx, modrm, inst) + ctx->reg64[src_index]) & 0xFFFFULL; 
        modrm_write64(ctx, modrm, inst, result);
    } else {
        // r/m32, r32
        uint64_t result = (modrm_read32(ctx, modrm, inst) + ctx->reg64[src_index]) & 0xFFFFFFFFULL; 
        modrm_write64(ctx, modrm, inst, result);
    }
}

typedef void (*InstrPtr)(struct core64* ctx, struct decoded_instr inst);
static const InstrPtr single_byte_map[256] = { 
    [0x01] = add_Evqp_Gvqp,
    [0x90] = nop,
};