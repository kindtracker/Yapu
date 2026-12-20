require("Runtime/Runtime")
local Read8 = Read8
local Read16 = Read16
local Read32 = Read32
local Write8 = Write8
local Write16 = Write16
local Write32 = Write32
local Context = Context
local R = Context.Registers
local Cpsr = Context.Cpsr
function FetchDecodeExecuteStore(Context)
local PreviousPc = R[15]
if false then
elseif R[15] == 0x10074 then
-- 0x00010074: push {r4, r7, lr} (0x0000B590)
local Address = R[13] - (3 * 4)
Write32(Address + (0 * 4), R[4])
Write32(Address + (1 * 4), R[7])
Write32(Address + (2 * 4), R[14])
R[13] = Address
elseif R[15] == 0x10076 then
-- 0x00010076: sub sp, #0xc (0x0000B083)
R[13] = R[13] - 0xc
elseif R[15] == 0x10078 then
-- 0x00010078: mov r3, sp (0x0000466B)
R[3] = R[13]
elseif R[15] == 0x1007a then
-- 0x0001007A: ldr r2, [pc, #0x1c] (0x00004A07)
local Address = ((R[15] + 4) & ~3) + 0x1c
R[2] = Read32(Address)
elseif R[15] == 0x1007c then
-- 0x0001007C: ldr r1, [r2] (0x00006811)
local Address = R[2]
R[1] = Read32(Address)
elseif R[15] == 0x1007e then
-- 0x0001007E: str r1, [r3] (0x00006019)
local Address = R[3]
Write32(Address, R[1])
elseif R[15] == 0x10080 then
-- 0x00010080: ldrh r2, [r2, #4] (0x00008892)
local Address = R[2] + 0x4
R[2] = Read16(Address)
elseif R[15] == 0x10082 then
-- 0x00010082: strh r2, [r3, #4] (0x0000809A)
local Address = R[3] + 0x4
Write16(Address, R[2])
elseif R[15] == 0x10084 then
-- 0x00010084: mov r3, sp (0x0000466B)
R[3] = R[13]
elseif R[15] == 0x10086 then
-- 0x00010086: movs r4, #5 (0x00002405)
R[4] = 0x5
UpdateFlags(R[4])
elseif R[15] == 0x10088 then
-- 0x00010088: movs r0, #1 (0x00002001)
R[0] = 0x1
UpdateFlags(R[0])
elseif R[15] == 0x1008a then
-- 0x0001008A: adds r1, r3, #0 (0x00001C19)
R[1] = R[3] + 0x0
local CarryIn = (Cpsr >> 29) & 1
local Result = R[1]
UpdateArithmeticFlags(R[3], 0x0, Result, false, 1)
elseif R[15] == 0x1008c then
-- 0x0001008C: adds r2, r4, #0 (0x00001C22)
R[2] = R[4] + 0x0
local CarryIn = (Cpsr >> 29) & 1
local Result = R[2]
UpdateArithmeticFlags(R[4], 0x0, Result, false, 1)
elseif R[15] == 0x1008e then
-- 0x0001008E: movs r7, #4 (0x00002704)
R[7] = 0x4
UpdateFlags(R[7])
elseif R[15] == 0x10090 then
-- 0x00010090: svc #0 (0x0000DF00)
Svc(0x0)
elseif R[15] == 0x10092 then
-- 0x00010092: movs r0, #0 (0x00002000)
R[0] = 0x0
UpdateFlags(R[0])
elseif R[15] == 0x10094 then
-- 0x00010094: movs r7, #1 (0x00002701)
R[7] = 0x1
UpdateFlags(R[7])
elseif R[15] == 0x10096 then
-- 0x00010096: svc #0 (0x0000DF00)
Svc(0x0)
elseif R[15] == 0x10098 then
-- 0x00010098: lsls r4, r3, #2 (0x0000009C)
R[4] = R[3] << 0x2
UpdateFlags(R[4])
elseif R[15] == 0x1009a then
-- 0x0001009A: movs r1, r0 (0x00000001)
R[1] = R[0]
UpdateFlags(R[1])
elseif R[15] == 0x1009c then
-- 0x0001009C: str r5, [r1, #0x54] (0x0000654D)
local Address = R[1] + 0x54
Write32(Address, R[5])
elseif R[15] == 0x1009e then
-- 0x0001009E: strb r7, [r5, #0x1d] (0x0000776F)
local Address = R[5] + 0x1d
Write8(Address, R[7])
elseif R[15] == 0x100a0 then
-- 0x000100A0: movs r2, r1 (0x0000000A)
R[2] = R[1]
UpdateFlags(R[2])
else
return false, "UnmappedProgramCounter"
end
if Context.Registers[15] == PreviousPc then
Context.Registers[15] = Context.Registers[15] + (Context.ThumbMode and 2 or 4)
end
return true
end
local function GeneratedMainFunction(Argc, Argv)
Write32(0x00010000, 0x464C457F)
Write32(0x00010004, 0x00010101)
Write32(0x00010008, 0x00000000)
Write32(0x0001000C, 0x00000000)
Write32(0x00010010, 0x00280002)
Write32(0x00010014, 0x00000001)
Write32(0x00010018, 0x00010075)
Write32(0x0001001C, 0x00000034)
Write32(0x00010020, 0x000002B4)
Write32(0x00010024, 0x05000400)
Write32(0x00010028, 0x00200034)
Write32(0x0001002C, 0x00280002)
Write32(0x00010030, 0x00070008)
Write32(0x00010034, 0x00000001)
Write32(0x00010038, 0x00000000)
Write32(0x0001003C, 0x00010000)
Write32(0x00010040, 0x00010000)
Write32(0x00010044, 0x000000A2)
Write32(0x00010048, 0x000000A2)
Write32(0x0001004C, 0x00000005)
Write32(0x00010050, 0x00001000)
Write32(0x00010054, 0x6474E551)
Write32(0x00010058, 0x00000000)
Write32(0x0001005C, 0x00000000)
Write32(0x00010060, 0x00000000)
Write32(0x00010064, 0x00000000)
Write32(0x00010068, 0x00000000)
Write32(0x0001006C, 0x00000006)
Write32(0x00010070, 0x00000010)
Write32(0x00010074, 0xB083B590)
Write32(0x00010078, 0x4A07466B)
Write32(0x0001007C, 0x60196811)
Write32(0x00010080, 0x809A8892)
Write32(0x00010084, 0x2405466B)
Write32(0x00010088, 0x1C192001)
Write32(0x0001008C, 0x27041C22)
Write32(0x00010090, 0x2000DF00)
Write32(0x00010094, 0xDF002701)
Write32(0x00010098, 0x0001009C)
Write32(0x0001009C, 0x776F654D)
Write16(0x000100A0, 0x000A)
Context.Registers[15] = 0x00010074
Context.ThumbMode = true
while FetchDecodeExecuteStore(Context) == true do
end
return 0;
end
GeneratedMainFunction(#arg, arg)
