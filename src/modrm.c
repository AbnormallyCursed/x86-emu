#include "core.h"
#include <stdint.h>
#include <stdio.h>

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

uint64_t modrm_effective_address_64(struct core64* ctx, modrm_t modrm, struct decoded_instr inst) {
    uint64_t address = 0;
    decoded_rex rex = inst.rex;

    if (modrm.rm == 0b100) {
        /* SIB BYTE */
        sib_byte_t sib = fetch_sib(ctx);
        if (!(sib.index == 0b100 && rex.x == 0)) {
            address += ctx->reg64[(rex.x << 3) | sib.index] << sib.scale; // no index
        }
        if (sib.base == 0b101 && modrm.mod == 0b00 && rex.b == 0) {
            address += fetch_disp32(ctx); // no base
        } else {
            address += ctx->reg64[(rex.b << 3) | sib.base];
        }
    } else if (modrm.mod == 0b00 && modrm.rm == 0b101) {
        /* RIP-RELATIVE DISP32 (disp only in 32-bit mode) */
        int32_t disp = fetch_disp32(ctx);
        /* 
            RIP-relative is meant to point to the next instruction
            imm_size refers to the size (in bytes) of an immediate, it is zero in all
            instructions who do not include an immediate encoding. as a result;
            ALL INSTRUCTIONS WHO ENCODE AN IMMEDIATE MUST SET ctx->imm_size
            PRIOR TO RESOLVING MOD R/M
        */
        return ctx->rip + sizeof(disp) + ctx->imm_size;   // RIP-relative
    } else {
        /* INDIRECT REGISTER ADDRESSING */
        address = ctx->reg64[(rex.b << 3) | modrm.rm];
    }

    /* DISPLACEMENTS */
    if (modrm.mod == 0b10) {
        address += fetch_disp32(ctx);
    } else if (modrm.mod == 0b01) {
        address += fetch_disp8(ctx);
    }

    return address;
}

/* ModR/M - READ */
uint64_t modrm_read64(struct core64* ctx, modrm_t modrm, struct decoded_instr inst) {
    if (modrm.mod == 0b11) {
        /* DIRECT REGISTER ADDRESSING */
        return ctx->reg64[(inst.rex.b << 3) | modrm.rm];
    }
    return memory_device_read64(ctx->ram, modrm_effective_address_64(ctx, modrm, inst));
}
uint64_t modrm_read32(struct core64* ctx, modrm_t modrm, struct decoded_instr inst) {
    if (modrm.mod == 0b11) {
        /* DIRECT REGISTER ADDRESSING */
        return ctx->reg64[(inst.rex.b << 3) | modrm.rm] & 0xFFFFFFFFULL; 
    }
    return memory_device_read32(ctx->ram, modrm_effective_address_64(ctx, modrm, inst));
}
uint64_t modrm_read16(struct core64* ctx, modrm_t modrm, struct decoded_instr inst) {
    if (modrm.mod == 0b11) {
        /* DIRECT REGISTER ADDRESSING */
        return ctx->reg64[(inst.rex.b << 3) | modrm.rm] & 0xFFFFULL; 
    }
    return memory_device_read16(ctx->ram, modrm_effective_address_64(ctx, modrm, inst));
}

/* ModR/M - WRITE */
void modrm_write64(struct core64* ctx, modrm_t modrm, struct decoded_instr inst, uint64_t value) {
    //printf("meower ack\n");
    if (modrm.mod == 0b11) {
        /* DIRECT REGISTER ADDRESSING */
        ctx->reg64[(inst.rex.b << 3) | modrm.rm] = value;
    }
    uint64_t addr = modrm_effective_address_64(ctx, modrm, inst);
    memory_device_write64(ctx->ram, addr, value);
}
void modrm_write32(struct core64* ctx, modrm_t modrm, struct decoded_instr inst, uint64_t value) {
    if (modrm.mod == 0b11) {
        /* DIRECT REGISTER ADDRESSING */
        ctx->reg64[(inst.rex.b << 3) | modrm.rm] = value & 0xFFFFFFFFULL;
    }
    uint64_t addr = modrm_effective_address_64(ctx, modrm, inst);
    memory_device_write32(ctx->ram, addr, (uint32_t)value);
}
void modrm_write16(struct core64* ctx, modrm_t modrm, struct decoded_instr inst, uint64_t value) {
    if (modrm.mod == 0b11) {
        /* DIRECT REGISTER ADDRESSING */
        uint8_t index = (inst.rex.b << 3) | modrm.rm;
        ctx->reg64[index] = (ctx->reg64[index] & ~0xFFFFULL) | (value & 0xFFFFULL);
    }

    uint64_t addr = modrm_effective_address_64(ctx, modrm, inst);
    memory_device_write32(ctx->ram, addr, (uint16_t)value);
}