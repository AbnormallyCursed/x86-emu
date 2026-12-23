/*
 * Unit tests for ADD opcodes 0x00 (Eb,Gb), 0x01 (Evqp,Gvqp) and 0x03 (Gvqp,Evqp).
 *
 * The instruction bytes are the assembled form of asm/add_Evqp_Gvqp.asm
 * (regenerate/verify with: fasm asm/add_Evqp_Gvqp.asm). The expected values come
 * from the comments in that file, cross-checked against real hardware. All six
 * status flags are asserted, not only the "interesting" ones listed in the asm.
 *
 * Every case runs twice: once with the status flags pre-cleared and once with
 * them pre-set, so a flag the emulator forgets to set AND a flag it forgets to
 * clear are both caught. Non-status RFLAGS bits must be left untouched.
 *
 * Run with: make coverage   (or build bin/tests-cov and run it directly,
 *           e.g. bin/tests-cov --filter 'add_Evqp_Gvqp/c05*')
 */
#include <criterion/criterion.h>
#include <inttypes.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "core.h"
#include "memory_device.h"

#define RAM_SIZE 4096u
#define REG(enc) (1u << (enc))

#define CF RFLAGS_CF
#define PF RFLAGS_PF
#define AF RFLAGS_AF
#define ZF RFLAGS_ZF
#define SF RFLAGS_SF
#define OF RFLAGS_OF

static const uint8_t add_blob[] = {
    0x01, 0xD8, 0x01, 0xD1, 0x01, 0xC0, 0x01, 0x18, 0x01, 0x55, 0xF8, 0x01, 0x74, 0x8B, 0x10,
    0x48, 0x01, 0xD8, 0x48, 0x01, 0xD1, 0x4C, 0x01, 0x45, 0xF0, 0x4D, 0x01, 0xD1, 0x4C, 0x03,
    0x18, 0x66, 0x01, 0xD8, 0x66, 0x01, 0x11, 0x66, 0x45, 0x01, 0xC8, 0x00, 0xD8, 0x00, 0xC8,
    0x00, 0xF2
};
static_assert(sizeof add_blob == 47, "blob must match asm/add_Evqp_Gvqp.asm");

typedef struct {
    uint8_t  off;       /* offset of the instruction inside add_blob       */
    uint8_t  len;       /* instruction length in bytes                     */
    uint64_t in[16];    /* initial registers, indexed by encoding          */
    unsigned chg;       /* REG() mask: registers expected to change        */
    uint64_t out[16];   /* expected value of every register present in chg */
    uint64_t mem_addr;  /* memory operand address, if any                  */
    unsigned mem_size;  /* 0 = no memory operand, otherwise 2, 4 or 8      */
    uint64_t mem_in;    /* memory operand before                           */
    uint64_t mem_out;   /* memory operand after                            */
    uint64_t flags;     /* expected status flags (CF|PF|AF|ZF|SF|OF)       */
} add_case;

static const char *const reg_names[16] = {
    "RAX", "RCX", "RDX", "RBX", "RSP", "RBP", "RSI", "RDI",
    "R8",  "R9",  "R10", "R11", "R12", "R13", "R14", "R15"
};

static const struct { uint64_t bit; const char *name; } flag_names[] = {
    { CF, "CF" }, { PF, "PF" }, { AF, "AF" }, { ZF, "ZF" }, { SF, "SF" }, { OF, "OF" },
};

static void mem_put(struct memory_device *ram, uint64_t addr, unsigned size, uint64_t v)
{
    switch (size) {
    case 2: memory_device_write16(ram, addr, (uint16_t)v); break;
    case 4: memory_device_write32(ram, addr, (uint32_t)v); break;
    case 8: memory_device_write64(ram, addr, v);           break;
    default: break;
    }
}

static uint64_t mem_get(struct memory_device *ram, uint64_t addr, unsigned size)
{
    switch (size) {
    case 2:  return memory_device_read16(ram, addr);
    case 4:  return memory_device_read32(ram, addr);
    case 8:  return memory_device_read64(ram, addr);
    default: return 0;
    }
}

static void check_u64(const char *pass, const char *what, uint64_t got, uint64_t want)
{
    cr_expect(got == want, "[%s] %s: expected 0x%016" PRIx64 ", got 0x%016" PRIx64,
              pass, what, want, got);
}

/* Runs one instruction of the blob under one pre-seeded RFLAGS status pattern. */
static void run_once(const add_case *c, uint64_t seed_status, const char *pass)
{
    static uint8_t before[RAM_SIZE];
    struct memory_device *ram = memory_device_create(RAM_SIZE);
    struct core64 core;
    char label[48];

    cr_assert_not_null(ram);
    memset(&core, 0, sizeof core);
    core.ram = ram;
    /* Non-zero filler: a stray write of zeros (e.g. a 32-bit store used for a
       16-bit operand) would otherwise be invisible against zeroed RAM. */
    memset(ram->ram, 0xCC, RAM_SIZE);
    memcpy(ram->ram, add_blob, sizeof add_blob);
    memcpy(core.reg64, c->in, sizeof core.reg64);
    core.rip = c->off;
    /* DF/IF-style bits outside STATUS_FLAGS_MASK must survive the instruction */
    core.rflags = RFLAGS_FIXED | RFLAGS_DF | seed_status;
    if (c->mem_size) {
        mem_put(ram, c->mem_addr, c->mem_size, c->mem_in);
    }
    memcpy(before, ram->ram, RAM_SIZE);
    ram->err = 0;

    step(&core);

    for (unsigned r = 0; r < 16; r++) {
        uint64_t want = (c->chg & REG(r)) ? c->out[r] : c->in[r];
        snprintf(label, sizeof label, "%s", reg_names[r]);
        check_u64(pass, label, core.reg64[r], want);
    }

    if (c->mem_size) {
        check_u64(pass, "memory operand", mem_get(ram, c->mem_addr, c->mem_size), c->mem_out);
    }

    uint64_t got_flags = core.rflags & STATUS_FLAGS_MASK;
    for (size_t i = 0; i < sizeof flag_names / sizeof flag_names[0]; i++) {
        bool want = (c->flags & flag_names[i].bit) != 0;
        bool got  = (got_flags & flag_names[i].bit) != 0;
        cr_expect(got == want, "[%s] %s: expected %d, got %d (RFLAGS=0x%" PRIx64 ")",
                  pass, flag_names[i].name, want, got, core.rflags);
    }
    cr_expect((core.rflags & ~STATUS_FLAGS_MASK) == (RFLAGS_FIXED | RFLAGS_DF),
              "[%s] non-status RFLAGS bits changed: 0x%" PRIx64, pass, core.rflags);

    check_u64(pass, "RIP", core.rip, (uint64_t)c->off + c->len);
    cr_expect(ram->err == 0, "[%s] memory device reported error %d", pass, ram->err);

    /* Nothing outside the destination operand may have been written. */
    unsigned stray = 0;
    uint64_t first_stray = 0;
    for (uint64_t a = 0; a < RAM_SIZE; a++) {
        if (c->mem_size && a >= c->mem_addr && a < c->mem_addr + c->mem_size) {
            continue;
        }
        if (ram->ram[a] != before[a]) {
            if (!stray) first_stray = a;
            stray++;
        }
    }
    cr_expect(stray == 0, "[%s] %u stray byte write(s) outside the operand, first at 0x%" PRIx64,
              pass, stray, first_stray);

    memory_device_destroy(ram);
}

static void run_case(const add_case *c)
{
    run_once(c, 0, "flags pre-cleared");
    run_once(c, STATUS_FLAGS_MASK, "flags pre-set");
}

TestSuite(add_Evqp_Gvqp);


#define ADD_TEST(NAME, ...)                      \
    Test(add_Evqp_Gvqp, NAME) {                  \
        static const add_case c = { __VA_ARGS__ }; \
        run_case(&c);                            \
    }

/* ---- 1. 32-bit register-to-register (01 /r) ---------------------------- */

/* add eax, ebx  (01 D8) */
ADD_TEST(c01_add_eax_ebx, 0x00, 2,
    .in  = { [RAX_ENCODING] = 32, [RBX_ENCODING] = 16 },
    .chg = REG(RAX_ENCODING), .out = { [RAX_ENCODING] = 48 },
    .flags = PF)

/* add ecx, edx  (01 D1): 32-bit result zero-extends into RCX */
ADD_TEST(c02_add_ecx_edx_zero_extends, 0x02, 2,
    .in  = { [RCX_ENCODING] = 0x1122334400000005ULL, [RDX_ENCODING] = 7 },
    .chg = REG(RCX_ENCODING), .out = { [RCX_ENCODING] = 0x0C },
    .flags = PF)

/* add eax, eax  (01 C0): positive + positive = negative -> OF/SF */
ADD_TEST(c03_add_eax_eax_signed_overflow, 0x04, 2,
    .in  = { [RAX_ENCODING] = 0x40000000u },
    .chg = REG(RAX_ENCODING), .out = { [RAX_ENCODING] = 0x80000000u },
    .flags = PF | SF | OF)

/* ---- 2. 32-bit register-to-memory (01 /r + ModRM/SIB/disp) -------------- */

/* add [rax], ebx  (01 18) */
ADD_TEST(c04_add_mem_rax_ebx, 0x06, 2,
    .in  = { [RAX_ENCODING] = 0x400, [RBX_ENCODING] = 25 },
    .mem_addr = 0x400, .mem_size = 4, .mem_in = 100, .mem_out = 125,
    .flags = PF)

/* add [rbp-8], edx  (01 55 F8): disp8, -10 + 10 = 0 */
ADD_TEST(c05_add_mem_rbp_disp8_edx, 0x08, 3,
    .in  = { [RBP_ENCODING] = 0x600, [RDX_ENCODING] = 10 },
    .mem_addr = 0x5F8, .mem_size = 4, .mem_in = 0xFFFFFFF6u, .mem_out = 0,
    .flags = CF | PF | AF | ZF)

/* add [rbx+rcx*4+16], esi  (01 74 8B 10): SIB + disp8, 0xFFFFFFFF + 1 = 0 */
ADD_TEST(c06_add_mem_sib_esi, 0x0B, 4,
    .in  = { [RBX_ENCODING] = 0x500, [RCX_ENCODING] = 2, [RSI_ENCODING] = 1 },
    .mem_addr = 0x518, .mem_size = 4, .mem_in = 0xFFFFFFFFu, .mem_out = 0,
    .flags = CF | PF | AF | ZF)

/* ---- 3. 64-bit operand size with REX.W (48..4F 01 /r) ------------------- */

/* add rax, rbx  (48 01 D8) */
ADD_TEST(c07_add_rax_rbx, 0x0F, 3,
    .in  = { [RAX_ENCODING] = 0x100000000ULL, [RBX_ENCODING] = 0x200000000ULL },
    .chg = REG(RAX_ENCODING), .out = { [RAX_ENCODING] = 0x300000000ULL },
    .flags = PF)

/* add rcx, rdx  (48 01 D1): unsigned wrap to 0 */
ADD_TEST(c08_add_rcx_rdx_wraps_to_zero, 0x12, 3,
    .in  = { [RCX_ENCODING] = 0xFFFFFFFFFFFFFFFFULL, [RDX_ENCODING] = 1 },
    .chg = REG(RCX_ENCODING), .out = { [RCX_ENCODING] = 0 },
    .flags = CF | PF | AF | ZF)

/* add [rbp-16], r8  (4C 01 45 F0): REX.R selects R8 as the source */
ADD_TEST(c09_add_mem_rbp_disp8_r8, 0x15, 4,
    .in  = { [RBP_ENCODING] = 0x600, [R8_ENCODING] = 1 },
    .mem_addr = 0x5F0, .mem_size = 8,
    .mem_in = 0x7FFFFFFFFFFFFFFFULL, .mem_out = 0x8000000000000000ULL,
    .flags = PF | AF | SF | OF)

/* add r9, r10  (4D 01 D1): REX.R + REX.B, 0x8000... + 0x8000... */
ADD_TEST(c10_add_r9_r10, 0x19, 3,
    .in  = { [R9_ENCODING] = 0x8000000000000000ULL, [R10_ENCODING] = 0x8000000000000000ULL },
    .chg = REG(R9_ENCODING), .out = { [R9_ENCODING] = 0 },
    .flags = CF | PF | ZF | OF)

/* add r11, [rax]  (4C 03 18): opcode 0x03 (Gvqp, Evqp), memory source */
ADD_TEST(c11_add_r11_mem_rax_opcode_03, 0x1C, 3,
    .in  = { [RAX_ENCODING] = 0x700, [R11_ENCODING] = 1 },
    .chg = REG(R11_ENCODING), .out = { [R11_ENCODING] = 3 },
    .mem_addr = 0x700, .mem_size = 8, .mem_in = 2, .mem_out = 2,
    .flags = PF)

/* ---- 4. 16-bit operand size with 0x66 prefix (66 01 /r) ----------------- */

/* add ax, bx  (66 01 D8): bits 16..63 of RAX are preserved */
ADD_TEST(c12_add_ax_bx_preserves_upper_bits, 0x1F, 3,
    .in  = { [RAX_ENCODING] = 0x112233445566FFFFULL, [RBX_ENCODING] = 1 },
    .chg = REG(RAX_ENCODING), .out = { [RAX_ENCODING] = 0x1122334455660000ULL },
    .flags = CF | PF | AF | ZF)

/* add word [rcx], dx  (66 01 11): only 2 bytes of memory may be written */
ADD_TEST(c13_add_word_mem_rcx_dx, 0x22, 3,
    .in  = { [RCX_ENCODING] = 0x800, [RDX_ENCODING] = 1 },
    .mem_addr = 0x800, .mem_size = 2, .mem_in = 0x7FFF, .mem_out = 0x8000,
    .flags = PF | AF | SF | OF)

/* add r8w, r9w  (66 45 01 C8): 66 prefix followed by REX.R+REX.B */
ADD_TEST(c14_add_r8w_r9w, 0x25, 4,
    .in  = { [R8_ENCODING] = 0xAAAABBBBCCCC00F0ULL, [R9_ENCODING] = 0x000F },
    .chg = REG(R8_ENCODING), .out = { [R8_ENCODING] = 0xAAAABBBBCCCC00FFULL },
    .flags = PF)

/* ---- 5. 8-bit forms: parity (PF) and auxiliary carry (AF) edge cases ---- */

/* add al, bl  (00 D8): opcode 0x00 (Eb, Gb), 0x03 has two 1-bits -> PF=1 */
ADD_TEST(c15_add_al_bl_even_parity, 0x29, 2,
    .in  = { [RAX_ENCODING] = 0x01, [RBX_ENCODING] = 0x02 },
    .chg = REG(RAX_ENCODING), .out = { [RAX_ENCODING] = 0x03 },
    .flags = PF)

/* add al, cl  (00 C8): 0x04 has one 1-bit -> PF=0 */
ADD_TEST(c16_add_al_cl_odd_parity, 0x2B, 2,
    .in  = { [RAX_ENCODING] = 0x03, [RCX_ENCODING] = 0x01 },
    .chg = REG(RAX_ENCODING), .out = { [RAX_ENCODING] = 0x04 },
    .flags = 0)

/* add dl, dh  (00 F2): 0x0F + 0x01 carries out of bit 3 -> AF=1, high byte of DX stays */
ADD_TEST(c17_add_dl_dh_aux_carry, 0x2D, 2,
    .in  = { [RDX_ENCODING] = 0x010F },
    .chg = REG(RDX_ENCODING), .out = { [RDX_ENCODING] = 0x0110 },
    .flags = AF)
