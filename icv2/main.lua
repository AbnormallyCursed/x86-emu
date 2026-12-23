--[[
icv2: Instruction Compiler Version 2

In my i386 emulator there was a very similar system, this system improves upon that by a lot
I did originally elect to want to use a different database other than x86ref.x86asm.net
but the first two alternative databases I used did not have sufficient metadata per instruction
and I did not want to parse Intel XED, so I went back here, I also thought about using the coder64
edition rather than geek64.. But coder64 does not introduce sufficient granularity and
I would rather have too much metadata to deal with than too little

With that said, this system probably cannot support extra-modern x86-64 as x86ref is dated 2017
which suits our purposes because we're targeting at most a x86-64-v2 microarchitecture base.

Everything is string concatencation because it makes for veery fast bugfixing rather than
some bytecode-esque thing like LLVM-IR.
--]]

local ftcsv = require('ftcsv')

local function split(text, sep)
    local parts = {}
    local pattern = "(.-)" .. sep:gsub("%p", "%%%0")
    for part in (text .. sep):gmatch(pattern) do
        parts[#parts + 1] = part
    end
    return parts
end

-- NOTE: sign extension belongs in the instruction!

local reg64_map_pos_to_size = { [1] = 64, [2] = 32, [3] = 16, [4] = 8, [5] = 8 }
local reg64 = {
    [0] = {"RAX","EAX","AX","AH","AL", "Accumulator"},
    [1] = {"RBX","EBX","BX","BH","BL", "Base"},
    [2] = {"RCX","ECX","CX","CH","CL", "Counter"},
    [3] = {"RDX","EDX","DX","DH","DL", "Data"},
    [4] = {"RSI","ESI","SI","NA","SIL", "Source index"},
    [5] = {"RDI","EDI","DI","NA","DIL", "Destination index"},
    [6] = {"RSP","ESP","SP","NA","SPL", "Stack Pointer"},
    [7] = {"RBP","EBP","BP","NA","BPL", "Base Pointer"},
    [8] = {"R8","R8D","R8W","NA","R8B", "General purpose"},
    [9] = {"R9","R9D","R9W","NA","R9B", "General purpose"},
    [10] = {"R10","R10D","R10W","NA","R10B", "General purpose"},
    [11] = {"R11","R11D","R11W","NA","R11B", "General purpose"},
    [12] = {"R12","R12D","R12W","NA","R12B", "General purpose"},
    [13] = {"R13","R13D","R13W","NA","R13B", "General purpose"},
    [14] = {"R14","R14D","R14W","NA","R14B", "General purpose"},
    [15] = {"R15","R15D","R15W","NA","R15B", "General purpose"}
}
local register_read = {
    [1] = "reg64[__REG_REGN_VALUE__]", -- READ64
    [2] = "reg64[__REG_REGN_VALUE__] & 0xFFFFFFFFULL", -- READ32
    [3] = "reg64[__REG_REGN_VALUE__] & 0xFFFFULL", -- READ16
    [4] = "(reg64[__REG_REGN_VALUE__] >> 8) & 0xFFULL", -- READ8H
    [5] = "reg64[__REG_REGN_VALUE__] & 0xFFULL", -- READ8L
}
local register_write = {
    [1] = "reg64[__REG_REGN_VALUE__] = (__xx_WRITE_VALUE__)",
    [2] = "reg64[__REG_REGN_VALUE__] = (__xx_WRITE_VALUE__ & 0xFFFFFFFFULL)",
    [3] = "reg64[__REG_REGN_VALUE__] = (reg64[__REG_REGN_VALUE__] & ~0xFFFF) | (__xx_WRITE_VALUE__ & 0xFFFF)",
    [4] = "reg64[__REG_REGN_VALUE__] = (reg64[__REG_REGN_VALUE__] & ~0xFF00) | ((__xx_WRITE_VALUE__ & 0xFF) << 8))",
    [5] = "reg64[__REG_REGN_VALUE__] = (reg64[__REG_REGN_VALUE__] & ~0xFF) | (__xx_WRITE_VALUE__ & 0xFF)",
}

local RegisterNameToN = {}
for __REG_REGN_VALUE__ = 0,15 do
    local register = reg64[__REG_REGN_VALUE__]
    for pos,v in ipairs(register) do
        RegisterNameToN[v] = {__REG_REGN_VALUE__, pos} -- The pos is to tell you what size it is, i.e is its 1 its 64-bit, 2, 32-bit, etc..
    end
end

local ctr_cuz_fun = 0

local function ParseOperand(operand, who, opcode)
    if operand == nil or operand == "" or operand == "..." then return end

    local OPERAND_WRITE_TARGET = "__"..who.."_WRITE_VALUE__"
    local read = "READ NOT AVAILABLE"
    local write = "WRITE NOT AVAILABLE"
    local OperandType
    local AddressingMethod
    local sizeof = "SIZEOF NOT AVAILABLE"
    local Part1, Part2 = string.match(operand, "(%l+)(%u+)")

    if Part1 == nil then
        Part1, Part2 = string.match(operand, "(%u+)(%l+)")
        OperandType = Part2
        AddressingMethod = Part1
    else
        OperandType = Part1
        AddressingMethod = Part2
    end

    -- Handles hardcoded register operands: e.g (single-byte group: opc-0x04, op1)
    local RegisterMapping = RegisterNameToN[tostring(operand):upper()]

    if RegisterMapping ~= nil then
        read = register_read[RegisterMapping[2]]
        write = register_write[RegisterMapping[2]]
        read = read:gsub("__REG_REGN_VALUE__", tostring(RegisterMapping[1]))
        write = write:gsub("__REG_REGN_VALUE__", tostring(RegisterMapping[1]))
        write = write:gsub("__xx_WRITE_VALUE__", OPERAND_WRITE_TARGET)
        return {
            read = read, 
            write = write, 
            size = reg64_map_pos_to_size[RegisterMapping[2]]
        }
    end

    -- TODO: I'll do these later
    local op_to_n = tonumber(operand)
    if op_to_n ~= nil then
        
        return false;
    end

    -- this is all hardcoded spaghetti because it's temporary
    -- I just wanted to make sure I can read all the other operands normally
    
    if operand == "FS" then
        return false;
    elseif operand == "GS" then
        return false;
    elseif operand == "ES" then
        return false;
    elseif operand == "CS" then
        return false;
    elseif operand == "SS" then
        return false;
    elseif operand == "DS" then
        return false;
    end
    if operand == "ST" 
    or operand == "ST1" 
    or operand == "ST2" 
    or operand == "ST3" 
    or operand == "ST4" 
    or operand == "ST5" 
    or operand == "ST6" 
    or operand == "ST7" then
        return false
    end
    if operand == "LDTR" then
        return false
    elseif operand == "TR" then
        return false
    elseif operand == "GDTR" then
        return false
    elseif operand == "XCR" then
        return false
    elseif operand == "IDTR" then
        return false
    elseif operand == "MSW" then
        return false
    elseif operand == "MSR" then
        return false
    elseif operand == "CR0" then
        return false
    elseif operand == "XMM0" then
        return false
    elseif operand == "I..." then
        return false
    elseif operand == "PMC" then
        return false
    end

    -- NOTE: We ignore sign extension for the most part, we expect either the instruction
    -- or a later part of the compiler to handle it, in-theory it should be via typecasting
    -- HOWEVER, this may change in the future!

    -- NOTE 2: So there are quite a few of these intructions that use veery specific operand-types
    -- and/or addressing modes, and while they may be listed here this does NOT mean they won't be overriden
    -- The ones that throw an error stating it should be overriden were just deemed too complex to bother

    -- NOTE 3: So some of these entries may be outright incorrect, but that's also why they are ALL listed
    -- it's moreso we don't know yet whether or not their "special meaning" should be handled by
    -- the instruction itself, or the instruction compiler, for the sake of getting things done
    -- we by default assume instructions themselves pull most of the weight until deemed otherwise

    if OperandType == "a" then
        -- Two one-word operands in memory or two double-word operands in memory, depending on operand-size attribute (only BOUND).
        print("warning: Operands with Type 'a' should be overriden")
        return false
    elseif OperandType == "b" then
        sizeof = "8" -- Byte, regardless of operand-size attribute.
    elseif OperandType == "bcd" then
        sizeof = "80" -- Packed-BCD. 80-bits, not entirely sure how this will work..
    elseif OperandType == "bs" then
        sizeof = "8" -- Byte, sign-extended to the size of the destination operand.
    elseif OperandType == "bsq" then
        sizeof = "8"-- (Byte, sign-extended to 64 bits.)
    elseif OperandType == "bss" then
        sizeof = "8" -- Byte, sign-extended to the size of the stack pointer
    elseif OperandType == "c" then
        sizeof = "0" -- Byte or word, depending on operand-size attribute. (unused even by Intel?)
    elseif OperandType == "d" then
        sizeof = "32" -- Doubleword, regardless of operand-size attribute.
    elseif OperandType == "di" then
        sizeof = "32" -- Doubleword-integer. Only x87 FPU instructions
    elseif OperandType == "dq" then
        sizeof = "128" -- Double-quadword, regardless of operand-size attribute
    elseif OperandType == "dqp" then
        sizeof = "(rex_prefix == PF_REX_W) ? 64 : 32" -- Doubleword, or quadword, promoted by REX.W in 64-bit mode
    elseif OperandType == "dr" then
        sizeof = "64" -- Double-real. Only x87 FPU instructions 
    elseif OperandType == "ds" then
        sizeof = "32" -- Doubleword, sign-extended to 64 bits
    elseif OperandType == "e" then
        -- x87 FPU environment (for example, FSTENV).
        print("warning: Operands with Type 'e' should be overriden")
        return false
    elseif OperandType == "er" then
        sizeof = "80" -- Extended-real. Only x87 FPU instructions
    elseif OperandType == "p" then
        sizeof = "16 + osa" -- 32-bit or 48-bit pointer, depending on operand-size attribute
    elseif OperandType == "pi" then
        sizeof = "64" -- Quadword MMX technology data. 
    elseif OperandType == "pd" then
        sizeof = "128" -- 128-bit packed double-precision floating-point data.
    elseif OperandType == "ps" then
        sizeof = "128" -- 128-bit packed single-precision floating-point data.
    elseif OperandType == "psq" then
        sizeof = "64" -- 64-bit packed single-precision floating-point data.
    elseif OperandType == "pt" then
        sizeof = "80" -- (80-bit far pointer.)
    elseif OperandType == "ptp" then
        sizeof = "(rex_prefix == PF_REX_W) ? 80 : 16 + osa" -- 32-bit or 48-bit pointer, depending on operand-size attribute, or 80-bit far pointer, promoted by REX.W in 64-bit mode
    elseif OperandType == "q" then
        sizeof = "64" -- Quadword, regardless of operand-size attribute
    elseif OperandType == "qi" then
        sizeof = "64" -- Qword-integer. Only x87 FPU instructions
    elseif OperandType == "qp" then
        sizeof = "64" -- Quadword, promoted by REX.W (NOTE: Promoted from/into what??)
    elseif OperandType == "s" or OperandType == "-" then
        -- 6-byte pseudo-descriptor, or 10-byte pseudo-descriptor in 64-bit mode (for example, SGDT).
        print("warning: Operands with Type 's'/'-' should be overriden")
        return false
    elseif OperandType == "sd" then
        sizeof = "64" -- Scalar element of a 128-bit packed double-precision floating data.
    elseif OperandType == "si" then
        sizeof = "0" -- Doubleword integer register (e. g., eax). (unused even by Intel?)
    elseif OperandType == "sr" then
        sizeof = "32" -- Single-real. Only x87 FPU instruction
    elseif OperandType == "ss" then
        sizeof = "32" -- Scalar element of a 128-bit packed single-precision floating data.
    elseif OperandType == "st" then
        -- x87 FPU state 
        print("warning: Operands with Type 'st' should be overriden")
        return false
    elseif OperandType == "stx" then
        -- x87 FPU and SIMD state
        print("warning: Operands with Type 'st' should be overriden")
        return false
    elseif OperandType == "t" then
        sizeof = "80" -- 10-byte far pointer.
    elseif OperandType == "v" then
        sizeof = "osa" -- Word or doubleword, depending on operand-size attribute 
    elseif OperandType == "vds" then
        sizeof = "osa" -- Word or doubleword, depending on operand-size attribute, or doubleword, sign-extended to 64 bits for 64-bit operand size.
    elseif OperandType == "vq" then
        sizeof = "(legacy_prefix_3 == PF_OSOP) ? 16 : 64" -- Quadword (default) or word if operand-size prefix is used
    elseif OperandType == "vqp" then
        sizeof = "(rex_prefix == PF_REX_W) ? 64 : osa" -- Word or doubleword, depending on operand-size attribute, or quadword, promoted by REX.W in 64-bit mode.
    elseif OperandType == "vs" then
        sizeof = "osa" -- Word or doubleword sign extended to the size of the stack pointer
    elseif OperandType == "w" then
        sizeof = "16" -- Word, regardless of operand-size attribute
    elseif OperandType == "wi" then
        sizeof = "16" -- Word-integer. Only x87 FPU instructions

    -- TODO: Come back to these later, note taken from x86ref:
    --[[
        The following abbreviations are used for operand types and are accessible 
        only in HTML geek's editions as operand's code title. 
        They are issued to indicate a dependency on address-size attribute instead of 
        operand-size attribute. As for source XML document, 
        they are used within address atribute of syntax/dst or syntax/src elements. 
        All of them are added: 
    --]]
    elseif OperandType == "va" then
        sizeof = "(self.asa and 32 or 16)"
    elseif OperandType == "dqa" then
        sizeof = "(self.asa and 64 or 32)"
    elseif OperandType == "wa" then
        sizeof = "16" -- I think?
    elseif OperandType == "wo" then
        sizeof = "16"
    elseif OperandType == "ws" then
        sizeof = "16"
    elseif OperandType == "da" then
        sizeof = "32"
    elseif OperandType == "do" then
        sizeof = "32"
    elseif OperandType == "qa" then
        sizeof = "64"
    elseif OperandType == "qs" then
        sizeof = "64"
    else
        if OperandType == nil then
            print("warning: 0x"..opcode.." could not decode operand-type from operand '"..operand.."' as a backup, AddressingMethod = operand to ensure decoding of addressing-method only operands")
            AddressingMethod = operand
        else
            error("fatal: icv2 fault: 0x"..opcode.." operand-type '"..tostring(OperandType).."' from operand '"..operand.."' is INVALID.")
        end
    end

    local ImplicitSize = tonumber(sizeof) == nil
    local ModRM_Hint = false

    -- Memory R/W optimizations:
    local mem_genericRead = ""
    local mem_genericWrite = ""
    local mem_implicitRead = "memory_readImplicit(dev, "..sizeof..", %s)"
    local mem_implicitWrite = "memory_writeImplicit(dev, "..sizeof..", %s, %s)"
    -- TODO: Update to support 80-bit you know..
    local mem_directRead = "memory_device_read"..sizeof.."(dev, %s)"
    local mem_directWrite = "memory_device_read"..sizeof.."(dev, %s, %s)"
    if ImplicitSize then
        mem_genericRead = mem_implicitRead
        mem_genericWrite = mem_implicitWrite
    else
        mem_genericRead = mem_directRead
        mem_genericWrite = mem_directWrite
    end

    if AddressingMethod == "A" then
        -- Direct address. The instruction has no ModR/M byte; the address of the operand is encoded in the instruction;
        -- no base register, index register, or scaling factor can be applied
        -- NOTE: The wording is kind of weird, it COULD be equivalent to "I"/imm
        -- but I think that this is the correct implementation:
        read = mem_genericRead:format(mem_genericRead:format("RIP"))
        write = mem_genericWrite:format(mem_genericRead:format("RIP"), OPERAND_WRITE_TARGET) -- ???
    elseif AddressingMethod == "BA" then
        print("warning: Operands with Method 'BA' should be overriden")
        return false
    elseif AddressingMethod == "BB" then
        print("warning: Operands with Method 'BB' should be overriden")
        return false
    elseif AddressingMethod == "BD" then
        print("warning: Operands with Method 'BD' should be overriden")
        return false
    elseif AddressingMethod == "C" then
        -- The reg field of the ModR/M byte selects a control register (only MOV
        ModRM_Hint = true
        read =  "regCr[(modrm >> 3) & 0x07]"
        write = "regCr[(modrm >> 3) & 0x07] = "..OPERAND_WRITE_TARGET
    elseif AddressingMethod == "D" then
        -- The reg field of the ModR/M byte selects a debug register
        ModRM_Hint = true
        read =  "regDb[(modrm >> 3) & 0x07]"
        write = "regDb[(modrm >> 3) & 0x07] = "..OPERAND_WRITE_TARGET
    elseif AddressingMethod == "E" or AddressingMethod == "M" then
        --[[
            A ModR/M byte follows the opcode and specifies the operand. 
            The operand is either a general-purpose register or a memory address. 
            If it is a memory address, the address is computed from a segment register 
            and any of the following values: a base register, an index register, 
            a scaling factor, or a displacement.
        --]]
        
        -- NOTE: Method == "M": The ModR/M byte may refer only to memory: mod != 11bin
        -- It acts identically to "E" so this is moreso a instruction-side distinction

        ModRM_Hint = true
        read = "__"..who.."_MODRM_READ__"
        write = "__"..who.."_MODRM_WRITE_VALUE__"
    elseif AddressingMethod == "ES" then
        -- Identical to E except for x87
        ModRM_Hint = true
        -- TODO: NOT DONE!!
    elseif AddressingMethod == "EST" then
        -- A ModR/M byte follows the opcode and specifies the x87 FPU stack register
        ModRM_Hint = true
        -- TODO: NOT DONE!!!
    elseif AddressingMethod == "F" then
        -- rFLAGS register
        read = "rflags"
        write = "rflags = "..OPERAND_WRITE_TARGET
    elseif AddressingMethod == "G" or AddressingMethod == "H" then
        -- The reg field of the ModR/M byte selects a general register (for example, AX (000)).
        -- && The r/m field of the ModR/M byte always selects a general register, regardless of the mod field
        -- These two operand-codes act identically, and the documentation agrees defining both as "r"
        -- I think the only difference is the position (e.g, op1? op2? op3?) which is irrelevant to us
        ModRM_Hint = true
        read =  "reg64[(modrm >> 3) & 0x07]"
        write = "reg64[(modrm >> 3) & 0x07] = "..OPERAND_WRITE_TARGET
    elseif AddressingMethod == "I" or AddressingMethod == "J" then
        -- Immediate data. The operand value is encoded in subsequent bytes of the instruction.
        -- && Original 	The instruction contains a relative offset to be added to the instruction pointer register
        -- These two methods are identical in implementation
        read = mem_genericRead:format("RIP")
        write = mem_genericWrite:format("RIP", OPERAND_WRITE_TARGET) -- ???
    elseif AddressingMethod == "N" then
        -- The R/M field of the ModR/M byte selects a packed quadword MMX technology register.
        ModRM_Hint = true
        read = "regMMX[modrm & 0x07]"
        write = "regMMX[modrm & 0x07] = "..OPERAND_WRITE_TARGET
    elseif AddressingMethod == "O" then
        -- The instruction has no ModR/M byte; 
        -- the offset of the operand is coded as a word, double word or quad word 
        -- (depending on address size attribute) in the instruction. 
        -- No base register, index register, or scaling factor can be applied
        ModRM_Hint = true
        read = "memory_readImplicit(dev, asa, RIP)"
        write = "memory_writeImplicit(dev, asa, RIP, "..OPERAND_WRITE_TARGET..")"
    elseif AddressingMethod == "P" then
        -- The reg field of the ModR/M byte selects a packed quadword MMX technology register.
        ModRM_Hint = true
        read =  "regMMX[(modrm >> 3) & 0x07]"
        write = "regMMX[(modrm >> 3) & 0x07] = "..OPERAND_WRITE_TARGET
    elseif AddressingMethod == "Q" then
        -- Equivalent to ES but for MMX
        --[[
            A ModR/M byte follows the opcode and specifies the operand. 
            The operand is either an MMX technology register or a memory address. 
            If it is a memory address, the address is computed from a segment register 
            and any of the following values: a base register, an index register, 
            a scaling factor, and a displacement.
        --]]
        ModRM_Hint = true
        -- TODO: NOT DONE!!
    elseif AddressingMethod == "R" then
        -- The mod field of the ModR/M byte may refer only to a general register
        -- Identical to "E" except the mod field is ignored
        -- the operand reads the modrm byte as mod==0b11 ALWAYS.
        ModRM_Hint = true
        -- TODO: NOT DONE!!
    elseif AddressingMethod == "S" then
        -- The reg field of the ModR/M byte selects a segment register
        ModRM_Hint = true
        read =  "regSeg[(modrm >> 3) & 0x07]"
        write = "regSeg[(modrm >> 3) & 0x07] = "..OPERAND_WRITE_TARGET
    elseif AddressingMethod == "SC" then
        --[[
            Stack operand, used by instructions which either push an operand to the stack
            or pop an operand from the stack. Pop-like instructions are, for example, 
            POP, RET, IRET, LEAVE. Push-like are, for example, PUSH, CALL, INT. 
            No Operand type is provided along with this method because it depends 
            on source/destination operand(s).
        --]]
        -- sir this is a wendy's
        print("warning: Operands with Method 'SC' should be overriden")
        return false
    elseif AddressingMethod == "T" then
        -- The reg field of the ModR/M byte selects a test register
        ModRM_Hint = true
        read =  "regTr[(modrm >> 3) & 0x07]"
        write = "regTr[(modrm >> 3) & 0x07] = "..OPERAND_WRITE_TARGET
    elseif AddressingMethod == "U" then
        -- The R/M field of the ModR/M byte selects a 128-bit XMM register.
        -- but why does it do that
        ModRM_Hint = true
        read = "reXMM[modrm & 0x07]"
        write = "regXMM[modrm & 0x07] = "..OPERAND_WRITE_TARGET
    elseif AddressingMethod == "V" then
        -- The reg field of the ModR/M byte selects a 128-bit XMM register.
        ModRM_Hint = true
        read = "reXMM[(modrm >> 3) & 0x07]"
        write = "regXMM[(modrm >> 3) & 0x07] = "..OPERAND_WRITE_TARGET
    elseif AddressingMethod == "W" then
        --[[
            A ModR/M byte follows the opcode and specifies the operand. 
            The operand is either a 128-bit XMM register or a memory address. 
            If it is a memory address, the address is computed from a segment register 
            and any of the following values: a base register, an index register, 
            a scaling factor, and a displacement
        --]]

        -- Equivalent to Q except for XMM
    elseif AddressingMethod == "X" then
        print("warning: Operands with Method 'X' should be overriden")
        return false
    elseif AddressingMethod == "Y" then
        print("warning: Operands with Method 'Y' should be overriden")
        return false
    elseif AddressingMethod == "Z" then
        -- The instruction has no ModR/M byte; the three least-significant bits of the opcode byte selects a general-purpose register
        read = "reg64["..tostring(tonumber(opcode, 16) & 0x07).."]"
        write = "reg64["..tostring(tonumber(opcode, 16) & 0x07).."] = "..OPERAND_WRITE_TARGET
    else
        error("fatal: icv2 fault: 0x"..opcode.." addressing-method '"..tostring(AddressingMethod).."' from operand '"..operand.."' is INVALID.")
    end
    

    ctr_cuz_fun = ctr_cuz_fun + 1
    return {
        read = read, 
        write = write,
        size = sizeof,
        modrm = ModRM_Hint,
        AddressingMethod = AddressingMethod,
        OperandType = OperandType
    }
end

local count_mnemonics = {}

local function CompileOpcodeGroup(data)
    local result = {}

    for _, row in ipairs(data) do
        if (row.po == "") then
            goto continue
        end

        local PrimaryOpcode = row.po;
        local NumericOpcode = tonumber(row.po, 16)
        local Operand1 = ParseOperand(row.op1, "op1", PrimaryOpcode)
        local Operand2 = ParseOperand(row.op2, "op2", PrimaryOpcode)
        local Operand3 = ParseOperand(row.op3, "op3", PrimaryOpcode)
        local Operand4 = ParseOperand(row.op4, "op4", PrimaryOpcode)

        if NumericOpcode and (row.mnemonic:match("^[A-Z0-9]+$") ~= nil) == true then
            count_mnemonics[row.mnemonic] = true
        end

        ::continue::
    end

    return result
end

do
    local data, headers = ftcsv.parse("x86ref-group-single.csv")
    CompileOpcodeGroup(data)
    local i = 0
    for k in pairs(count_mnemonics) do
        i = i + 1
    end
    count_mnemonics = {}
    print("there are "..i.." unique instruction mnemonics in single-group")
    print("Single-Group OK.\n\n")
end

do
    local data, headers = ftcsv.parse("x86ref-group-multi.csv")
    CompileOpcodeGroup(data)
    local i = 0
    for k in pairs(count_mnemonics) do
        i = i + 1
    end
    count_mnemonics = {}
    print("there are "..i.." unique instruction mnemonics in multi-group")
    print("Multi-Group OK.")
end

print("Registered "..tostring(ctr_cuz_fun).." valid operands")

do
    -- Somewhat temporary, mostly used to automate some code writing:
    local data, headers = ftcsv.parse("x86-64-registers.csv")
    for _, row in ipairs(data) do
        local binary = row["X.Reg"]:sub(1,5):gsub("%D", "")
        print("#define "..row["64-bit GP"].."\t\t(core.reg64[0b"..binary.."])")
    end
end