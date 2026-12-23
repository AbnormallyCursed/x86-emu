format binary
use64

; Opcode 0x01 in 64-bit mode:
;   01 /r          -> ADD r/m32, r32 (writes to 32-bit dst zero-extend to 64-bit)
;   66 01 /r       -> ADD r/m16, r16 (16-bit dst preserves bits 16..63)
;   REX.W + 01 /r  -> ADD r/m64, r64 (64-bit operand size; REX.R/B access R8..R15)
;
; Conventions in comments:
;   [rax], [rbx], [rbp] point to writable scratch buffers.
;   Flags listed: CF, OF, SF, ZF, PF, AF.

start:
        ; --- 1. Basic 32-bit register-to-register (01 /r) ---
        add eax, ebx              ; (initial: eax=32, ebx=16)  (expected: eax=48, ebx=16; CF=0, OF=0, ZF=0, SF=0)
        add ecx, edx              ; (initial: ecx=0x11223344_00000005, edx=7)  (expected: ecx=0x00000000_0000000C [zero-extended], edx=7)
        add eax, eax              ; (initial: eax=0x40000000)  (expected: eax=0x80000000; OF=1 [pos+pos=neg], SF=1, CF=0)

        ; --- 2. 32-bit register-to-memory (01 /r + ModRM/SIB/disp) ---
        add [rax], ebx            ; (initial: [rax]=100, ebx=25)  (expected: [rax]=125, ebx=25)
        add [rbp-8], edx          ; (initial: [rbp-8]=-10 (0xFFFFFFF6), edx=10)  (expected: [rbp-8]=0; ZF=1, CF=1, PF=1, AF=1)
        add [rbx+rcx*4+16], esi   ; (initial: rbx=base, rcx=2, [rbx+24]=0xFFFFFFFF, esi=1)  (expected: [rbx+24]=0; CF=1, ZF=1)

        ; --- 3. 64-bit operand size with REX.W (48..4F 01 /r) ---
        add rax, rbx              ; (initial: rax=0x1_0000_0000, rbx=0x2_0000_0000)  (expected: rax=0x3_0000_0000, rbx=0x2_0000_0000)
        add rcx, rdx              ; (initial: rcx=0xFFFFFFFF_FFFFFFFF, rdx=1)  (expected: rcx=0; CF=1, ZF=1, PF=1, AF=1)
        add [rbp-16], r8          ; (initial: [rbp-16]=0x7FFFFFFFFFFFFFFF, r8=1)  (expected: [rbp-16]=0x8000000000000000; OF=1, SF=1)
        add r9, r10               ; (initial: r9=0x8000000000000000, r10=0x8000000000000000)  (expected: r9=0; CF=1, OF=1, ZF=1)
        add r11, [rax]            ; (initial: r11=0x00000000_00000001, [rax]=0x00000000_00000002)  (expected: r11=3)

        ; --- 4. 16-bit operand size with 0x66 prefix (66 01 /r) ---
        add ax, bx                ; (initial: rax=0x11223344_5566FFFF, bx=0x0001)  (expected: rax=0x11223344_55660000; CF=1, ZF=1)
        add word [rcx], dx        ; (initial: [rcx]=0x7FFF, dx=0x0001)  (expected: [rcx]=0x8000; OF=1, SF=1, AF=1)
        add r8w, r9w              ; (initial: r8=0xAAAA_BBBB_CCCC_00F0, r9=0x000F)  (expected: r8=0xAAAA_BBBB_CCCC_00FF; PF=1)

        ; --- 5. Parity (PF) and Auxiliary Carry (AF) edge cases ---
        add al, bl                ; (initial: al=0x01, bl=0x02 -> result=0x03, two 1-bits -> even parity)  (expected: al=3; PF=1, AF=0)
        add al, cl                ; (initial: al=0x03, cl=0x01 -> result=0x04, one 1-bit -> odd parity)  (expected: al=4; PF=0, AF=0)
        add dl, dh                ; (initial: dl=0x0F, dh=0x01 -> result=0x10, bit 3->4 carry)  (expected: dl=0x10; AF=1, PF=0)