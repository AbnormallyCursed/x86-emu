#ifndef CORE_H
#define CORE_H

#include <stdint.h>
#include "decoder_data.h"
#include "memory_device.h"

#define MODRM_REG64         (ctx->reg64[(rex.r << 3) | modrm.reg])
#define MODRM_REG32         (MODRM_REG64 & 0xFFFFFFFFULL)
#define MODRM_REG16         (MODRM_REG64 & 0xFFFFULL)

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

    decoded_rex rex;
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

/* FLAG HANDLING */
#define RFLAGS_CF (1ULL << 0)   // Carry Flag
#define RFLAGS_FIXED (1ULL << 1) // Reserved, always 1
#define RFLAGS_PF (1ULL << 2)   // Parity Flag
#define RFLAGS_AF (1ULL << 4)   // Auxiliary Carry Flag
#define RFLAGS_ZF (1ULL << 6)   // Zero Flag
#define RFLAGS_SF (1ULL << 7)   // Sign Flag
#define RFLAGS_DF (1ULL << 10)  // Direction Flag
#define RFLAGS_OF (1ULL << 11)  // Overflow Flag

#define STATUS_FLAGS_MASK (RFLAGS_CF | RFLAGS_PF | RFLAGS_AF | RFLAGS_ZF | RFLAGS_SF | RFLAGS_OF)

static const uint8_t parity_table[256] = {
    1, 0, 0, 1, 0, 1, 1, 0, 0, 1, 1, 0, 1, 0, 0, 1,
    0, 1, 1, 0, 1, 0, 0, 1, 1, 0, 0, 1, 0, 1, 1, 0,
    0, 1, 1, 0, 1, 0, 0, 1, 1, 0, 0, 1, 0, 1, 1, 0,
    1, 0, 0, 1, 0, 1, 1, 0, 0, 1, 1, 0, 1, 0, 0, 1,
    0, 1, 1, 0, 1, 0, 0, 1, 1, 0, 0, 1, 0, 1, 1, 0,
    1, 0, 0, 1, 0, 1, 1, 0, 0, 1, 1, 0, 1, 0, 0, 1,
    1, 0, 0, 1, 0, 1, 1, 0, 0, 1, 1, 0, 1, 0, 0, 1,
    0, 1, 1, 0, 1, 0, 0, 1, 1, 0, 0, 1, 0, 1, 1, 0,
    0, 1, 1, 0, 1, 0, 0, 1, 1, 0, 0, 1, 0, 1, 1, 0,
    1, 0, 0, 1, 0, 1, 1, 0, 0, 1, 1, 0, 1, 0, 0, 1,
    1, 0, 0, 1, 0, 1, 1, 0, 0, 1, 1, 0, 1, 0, 0, 1,
    0, 1, 1, 0, 1, 0, 0, 1, 1, 0, 0, 1, 0, 1, 1, 0,
    1, 0, 0, 1, 0, 1, 1, 0, 0, 1, 1, 0, 1, 0, 0, 1,
    0, 1, 1, 0, 1, 0, 0, 1, 1, 0, 0, 1, 0, 1, 1, 0,
    0, 1, 1, 0, 1, 0, 0, 1, 1, 0, 0, 1, 0, 1, 1, 0,
    1, 0, 0, 1, 0, 1, 1, 0, 0, 1, 1, 0, 1, 0, 0, 1,
};

static inline uint64_t calc_common_flags(uint64_t res, int width_bits) {
    uint64_t mask = (width_bits == 64) ? ~0ULL : ((1ULL << width_bits) - 1);
    uint64_t sign_bit = 1ULL << (width_bits - 1);
    uint64_t flags = 0;
    res &= mask;
    if (res == 0)        flags |= RFLAGS_ZF;
    if (res & sign_bit)  flags |= RFLAGS_SF;
    if (parity_table[res & 0xFF]) flags |= RFLAGS_PF;
    return flags;
}

/* Register Helper Macros    (X.REG) */
#define RAX		(core->reg64[0b0000])
#define RCX		(core->reg64[0b0001])
#define RDX		(core->reg64[0b0010])
#define RBX		(core->reg64[0b0011])
#define RSP		(core->reg64[0b0100])
#define RBP		(core->reg64[0b0101])
#define RSI		(core->reg64[0b0110])
#define RDI		(core->reg64[0b0111])
#define R8		(core->reg64[0b1000])
#define R9		(core->reg64[0b1001])
#define R10		(core->reg64[0b1010])
#define R11		(core->reg64[0b1011])
#define R12		(core->reg64[0b1100])
#define R13		(core->reg64[0b1101])
#define R14		(core->reg64[0b1110])
#define R15		(core->reg64[0b1111])

#define RAX_ENCODING		(0b0000)
#define RCX_ENCODING		(0b0001)
#define RDX_ENCODING		(0b0010)
#define RBX_ENCODING		(0b0011)
#define RSP_ENCODING		(0b0100)
#define RBP_ENCODING		(0b0101)
#define RSI_ENCODING		(0b0110)
#define RDI_ENCODING		(0b0111)
#define R8_ENCODING		    (0b1000)
#define R9_ENCODING		    (0b1001)
#define R10_ENCODING		(0b1010)
#define R11_ENCODING		(0b1011)
#define R12_ENCODING		(0b1100)
#define R13_ENCODING		(0b1101)
#define R14_ENCODING		(0b1110)
#define R15_ENCODING		(0b1111)

#endif