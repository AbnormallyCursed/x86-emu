-- icv2 instruction compiler (ic) v2
local ftcsv = require('ftcsv')

local data, headers = ftcsv.parse("x86-csv/x86.csv")
--[[
1	Instruction
2	Opcode
3	Valid 64-bit
4	Valid 32-bit
5	Valid 16-bit
6	Feature Flags
7	Operand 1
8	Operand 2
9	Operand 3
10	Operand 4
11	Tuple Type
12	Description
--]]

local function split(inputstr, sep)
    sep = sep or "%s" -- Defaults to whitespace if no separator is provided
    local t = {}
    for str in string.gmatch(inputstr, "([^" .. sep .. "]+)") do
        table.insert(t, str)
    end
    return t
end

local function is_prefix(n)
    return n == 0xF0 or n == 0xF2 or n == 0xF3 or n == 0x26 or n == 0x2E or n == 0x36 or n == 0x3E or n == 0x64 or n == 0x65 or n == 0x66 or n == 0x67
end

local DataResult = {base = {map_single = {}}}

local t = {}

for rowIndex, row in ipairs(data) do
    if row["Feature Flags"] ~= "" then
        --goto continue
    end

    -- Sanitize The Text:
    row.Opcode = row.Opcode:gsub(" %+ ", " ")

    -- Variables:
    local MANDATORY_PREFIX = {}
    local IS_PLUS_R = false
    local target = DataResult["base"]
    local mnemonic_split = split(row.Instruction, " ")
    local opcode_split = split(row.Opcode, " ")
    local base_opcode = opcode_split[1]
    local opcode_num

    -- NP: NO-PREFIX, we don't really use this in this instruction compiler, so remove it
    if base_opcode == "NP" then
        table.remove(opcode_split, 1)
        base_opcode = opcode_split[1]
    end

    -- This handles cases where the first opcode cannot be converted into a number
    opcode_num = tonumber(base_opcode, 16)
    if opcode_num == nil then
        if opcode_split[1]:find("VEX") then
            -- TODO: extract opcode from it
            goto continue -- this seems like it needs a lot of its own decoding
        else
            if base_opcode:find("REX") then
                -- REX is mandatory here, but REX is a prefix, so we can't get a opc from it
                table.insert(MANDATORY_PREFIX, base_opcode)
                table.remove(opcode_split, 1)
                base_opcode = opcode_split[1]
                opcode_num = tonumber(base_opcode, 16)
            end

            if opcode_num == nil then
                -- this is those +r ones where it uses the last 3 bits of the opc to encode reg
                IS_PLUS_R = true
                opcode_num = tonumber(split(base_opcode, "+")[1], 16)
            end
        end
    end
    
    -- Handle cases where the opcode is a prefix
    if is_prefix(opcode_num) then
        if opcode_split[2] == nil then
            warn("warn: encoding identified as prefix, but there is no subsequent opcode present, data is as follows: ", row.Opcode, row.Instruction)
            goto continue
        else
            table.insert(MANDATORY_PREFIX, base_opcode)
            table.remove(opcode_split, 1)
            base_opcode = opcode_split[1]
            opcode_num = tonumber(base_opcode, 16)
        end

        goto continue -- yeah I'll do something more with this later, sir I just want the opc
    end

    if opcode_num == 0x0F then
        -- Multi-Byte
        base_opcode = opcode_split[2]
        opcode_num = tonumber(base_opcode, 16)

        if opcode_num == nil then
            goto continue -- no not right now
        else
            -- YAY WE FINALLY HAVE THE PRIMARY OPCODE!!
            -- we have more than two maps here.. will make in the future
            goto continue
        end
    else
        -- YAY WE FINALLY HAVE THE PRIMARY OPCODE!!

        -- ok so most likely, we need funcs to decode operands, this is what we did last time
        -- here: https://github.com/AbnormallyCursed/i386-RBLX/blob/main/src/compiler/InstructionCompiler.lua
        if IS_PLUS_R then
            for i = 0, 7 do
                target.map_single[opcode_num] = "" -- further decode +R instruction here
            end
        end

        target.map_single[opcode_num] = "" -- further decode here
        target = target.map_single[opcode_num]
    end

    ::continue::
end

for i,v in pairs(DataResult.base.map_single) do
    print("Opcode: "..string.format("%X", i))
end