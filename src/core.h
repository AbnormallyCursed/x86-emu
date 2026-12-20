#ifndef CORE_H
#define CORE_H

#include <stdint.h>
#include "decoder_data.h"
#include "memory_device.h"

struct core64 {
    struct memory_device* ram;

    uint64_t reg64[16];
    uint64_t rip;
    uint64_t rflags;

    uint8_t imm_size;
};

struct decoded_instr {
    uint8_t legacy_prefix_1; // When LOCK is present, default to #UD unless specified otherwise
    uint8_t legacy_prefix_2;
    uint8_t legacy_prefix_3;
    uint8_t legacy_prefix_4;
    uint8_t rex_byte;
    uint8_t primary_opcode;

    pf_rex_t rex;
};

void step(struct core64* ctx);
uint64_t modrm_read64(struct core64* ctx, modrm_t modrm, struct decoded_instr inst);
uint64_t modrm_read32(struct core64* ctx, modrm_t modrm, struct decoded_instr inst);
uint64_t modrm_read16(struct core64* ctx, modrm_t modrm, struct decoded_instr inst);

void modrm_write64(struct core64* ctx, modrm_t modrm, struct decoded_instr inst, uint64_t value);
void modrm_write32(struct core64* ctx, modrm_t modrm, struct decoded_instr inst, uint64_t value);
void modrm_write16(struct core64* ctx, modrm_t modrm, struct decoded_instr inst, uint64_t value);


static inline modrm_t fetch_modrm(struct core64* ctx) {
    uint8_t byte = memory_device_read8(ctx->ram, ctx->rip);
    modrm_t tmp;
    tmp.mod = (byte >> 6) & 0x03;
    tmp.reg = (byte >> 3) & 0x07;
    tmp.rm = byte & 0x07;
    ctx->rip += 1;
    return tmp;
}

static inline sib_byte_t fetch_sib(struct core64* ctx) {
    uint8_t byte = memory_device_read8(ctx->ram, ctx->rip);
    sib_byte_t tmp;
    tmp.scale = (byte >> 6) & 0x03;
    tmp.index = (byte >> 3) & 0x07;
    tmp.base = byte & 0x07;
    ctx->rip += 1;
    return tmp;
}

#endif