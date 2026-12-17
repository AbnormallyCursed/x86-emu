#include <stdint.h>
#include "core.h"
#include "decoder_data.h"

void nop(struct core64* ctx, struct decoded_instr decoded) {
    if (decoded.legacy_prefix_1 == PF_LOCK) {
        // What do you MEAN 'nop' raises #UD if LOCK is present
        // the no operation that does an operation...
        return;
    }

    return;
}

void add_rmxx_rxx(struct core64* ctx, struct decoded_instr decoded) {
    modrm_t modrm = fetch_modrm(ctx);

    
}

typedef void (*InstrPtr)(struct core64* ctx, struct decoded_instr decoded);
static const InstrPtr single_byte_map[256] = { 
    [0x01] = add_rmxx_rxx,
    [0x90] = nop,
};