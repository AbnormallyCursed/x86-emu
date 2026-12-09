#include <stdint.h>
#include <stdbool.h>

enum opcode_group {
        SINGLE_BYTE, DOUBLE_BYTE, TRIPLE_BYTE
    };


const uint8_t __PF_UNKNOWN = 0x9B; // Remove, this is actually a single-byte instr!
const uint8_t __PF_BND = 0xF1; // This is FALSE! This uses a context-dependent 0xF2, UTILIZE PF_REPNE_REPNZ IN-PLACE OF THIS!
const uint8_t PF_MultiByteGroup = 0x0F;

/* Prefix Group 1 */
const uint8_t PF_LOCK = 0xF0; // Makes some read-modify-write memory operations atomic
const uint8_t PF_REPNE_REPNZ = 0xF2; // REPNE: Repeat Not Equal / REPNZ: Repeat Not Zero
const uint8_t PF_REPE_REPZ = 0xF3; // REPNE: Repeat Equal / REPZ: Repeat Zero

/* Prefix Group 2 */
const uint8_t PF_ES = 0x26;
const uint8_t PF_CS = 0x2E;
const uint8_t PF_SS = 0x36;
const uint8_t PF_DS = 0x3E;
const uint8_t PF_FS = 0x64;
const uint8_t PF_GS = 0x65;

/* Prefix Group 3 */
const uint8_t PF_OSOP = 0x66; // Operand-Size Override Prefix

/* Prefix Group 4 */
const uint8_t PF_ASOP = 0x67; // Address-Size Override Prefix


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