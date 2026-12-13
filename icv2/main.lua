local ftcsv = require('ftcsv')
local data, headers = ftcsv.parse("x86ref-group-single.csv")

local function split(text, sep)
    local parts = {}
    local pattern = "(.-)" .. sep:gsub("%p", "%%%0")
    for part in (text .. sep):gmatch(pattern) do
        parts[#parts + 1] = part
    end
    return parts
end

-- NOTE: sign extension belongs in the instruction!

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
    [1] = "reg16[__REG_REGN_VALUE__]", -- READ64
    [2] = "reg16[__REG_REGN_VALUE__] & 0xFFFFFFFFULL", -- READ32
    [3] = "reg16[__REG_REGN_VALUE__] & 0xFFFFULL", -- READ16
    [4] = "(reg16[__REG_REGN_VALUE__] >> 8) & 0xFFULL", -- READ8H
    [5] = "reg16[__REG_REGN_VALUE__] & 0xFFULL", -- READ8L
}
local register_write = {
    [1] = "reg16[__REG_REGN_VALUE__] = (__xx_WRITE_VALUE__)",
    [2] = "reg16[__REG_REGN_VALUE__] = (__xx_WRITE_VALUE__ & 0xFFFFFFFFULL)",
    [3] = "reg16[__REG_REGN_VALUE__] = (reg16[__REG_REGN_VALUE__] & ~0xFFFF) | (__xx_WRITE_VALUE__ & 0xFFFF)",
    [4] = "reg16[__REG_REGN_VALUE__] = (reg16[__REG_REGN_VALUE__] & ~0xFF00) | ((__xx_WRITE_VALUE__ & 0xFF) << 8))",
    [5] = "reg16[__REG_REGN_VALUE__] = (reg16[__REG_REGN_VALUE__] & ~0xFF) | (__xx_WRITE_VALUE__ & 0xFF)",
}

local RegisterNameToN = {}
for __REG_REGN_VALUE__ = 0,15 do
    local register = reg64[__REG_REGN_VALUE__]
    for pos,v in ipairs(register) do
        RegisterNameToN[v] = {__REG_REGN_VALUE__, pos} -- The pos is to tell you what size it is, i.e is its 1 its 64-bit, 2, 32-bit, etc..
    end
end

local function ParseOperand(operand, who)
    local read = ""
    local write = ""
    local OperandType
    local AddressingMethod
    local Part1, Part2 = string.match(operand, "(%l+)(%u+)")
    local OperandNumberSize = 0

    if Part1 == nil then
        Part1, Part2 = string.match(operand, "(%u+)(%l+)")
        OperandType = Part2
        AddressingMethod = Part1
    else
        OperandType = Part1
        AddressingMethod = Part2
    end

    local RegisterMapping = RegisterNameToN[tostring(operand):upper()]
    if RegisterMapping ~= nil then
        read = register_read[RegisterMapping[2]]
        write = register_write[RegisterMapping[2]]
        
        read = read:gsub("__REG_REGN_VALUE__", tostring(RegisterMapping[1]))
        write = write:gsub("__REG_REGN_VALUE__", tostring(RegisterMapping[1]))
        write = write:gsub("__xx_WRITE_VALUE__", "__"..who.."_WRITE_VALUE__")
    end

    return read,write
end

local function CompileOpcodeGroup(data)
    local result = {}

    for _, row in ipairs(data) do
        if (row.po == "") then
            goto continue
        end

        local PrimaryOpcode = row.po;
        local NumericOpcode = tonumber(row.po, 16)
        local OperandRead, OperandWrite = ParseOperand(row.op1, "op1")
        if OperandRead == "" and OperandWrite == "" then
            goto continue
        end

        print("OperandRead: "..OperandRead)
        print("OperandWrite: "..OperandWrite)
        print("")
        ::continue::
    end

    return result
end

CompileOpcodeGroup(data)