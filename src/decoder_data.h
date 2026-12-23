#ifndef DECODER_DATA_H
#define DECODER_DATA_H

#include <stdint.h>
#include <stdbool.h>

typedef struct {
    uint8_t mod;
    uint8_t reg;
    uint8_t rm;
} modrm_t;

typedef struct {
    uint8_t scale;
    uint8_t index;
    uint8_t base;
} sib_byte_t;

typedef struct {
    uint8_t w; // Bit 3: 64-bit operand size
    uint8_t r; // Bit 2: ModR/M.reg extension
    uint8_t x; // Bit 1: SIB.index extension
    uint8_t b; // Bit 0: ModR/M.r/m, SIB.base, or opcode reg extension
} decoded_rex;

enum opcode_group {
    SINGLE_BYTE, DOUBLE_BYTE, TRIPLE_BYTE_38, TRIPLE_BYTE_3A
};

#define __PF_UNKNOWN        0x9B // Remove, this is actually a single-byte instr!
#define __PF_BND            0xF1 // This is FALSE! This uses a context-dependent 0xF2, UTILIZE PF_REPNE_REPNZ IN-PLACE OF THIS!
#define PF_MultiByteGroup   0x0F

/* Prefix Group 1 */
#define PF_LOCK             0xF0 // Makes some read-modify-write memory operations atomic
#define PF_REPNE_REPNZ      0xF2 // REPNE: Repeat Not Equal / REPNZ: Repeat Not Zero
#define PF_REPE_REPZ        0xF3 // REPNE: Repeat Equal / REPZ: Repeat Zero

/* Prefix Group 2 */
#define PF_ES               0x26
#define PF_CS               0x2E
#define PF_SS               0x36
#define PF_DS               0x3E
#define PF_FS               0x64
#define PF_GS               0x65

/* Prefix Group 3 */
#define PF_OSOP             0x66 // Operand-Size Override Prefix

/* Prefix Group 4 */
#define PF_ASOP             0x67 // Address-Size Override Prefix

static inline bool byte_is_prefix(uint8_t byte)
{
    static const bool DECODER__PF_LOOKUP_TABLE[255] = {
        [PF_LOCK] = true,
        [PF_REPNE_REPNZ] = true,
        [PF_REPE_REPZ] = true,

        [PF_ES] = true, 
        [PF_CS] = true, 
        [PF_SS] = true, 
        [PF_DS] = true, 
        [PF_FS] = true, 
        [PF_GS] = true,

        [PF_OSOP] = true,
        [PF_ASOP] = true,
    };
    return DECODER__PF_LOOKUP_TABLE[byte] == true;
}

#endif