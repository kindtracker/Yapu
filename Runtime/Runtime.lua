Context = {}

Context.Registers = {}
Context.Memory = {}
Context.Cpsr = 0
Context.ThumbMode = true

local MemorySize = 1024 * 1024

for Idx = 0, 15 do
  Context.Registers[Idx] = 0
end

Context.Registers[13] = MemorySize

function Read8(Address)
  return Context.Memory[Address] or 0
end

function Read16(Address)
  return Read8(Address) | (Read8(Address + 1) << 8)
end

function Read32(Address)
  return Read8(Address) | (Read8(Address + 1) << 8) | (Read8(Address + 2) << 16) | (Read8(Address + 3) << 24)
end

function Write8(Address, Value)
  Context.Memory[Address] = Value & 0xFF
end

function Write16(Address, Value)
  Write8(Address, Value)
  Write8(Address + 1, Value >> 8)
end

function Write32(Address, Value)
  Write8(Address, Value)
  Write8(Address + 1, Value >> 8)
  Write8(Address + 2, Value >> 16)
  Write8(Address + 3, Value >> 24)
end

function UpdateFlags(Result)
  Context.Cpsr = Context.Cpsr & ~(1 << 31) | (((Result >> 31) & 1) << 31)
  Context.Cpsr = Context.Cpsr & ~(1 << 30) | ((Result == 0 and 1 or 0) << 30)
end

function UpdateArithmeticFlags(Left, Right, Result, Subtract, CarryIn)
  local Borrow = 1 - CarryIn

  Left = Left & 0xFFFFFFFF
  Right = Right & 0xFFFFFFFF
  Result = Result & 0xFFFFFFFF

  local C
  local V

  if Subtract then
    C = Left >= Right + Borrow and 1 or 0
    V = (((Left ~ Right) & (Left ~ Result) & 0x80000000) ~= 0) and 1 or 0
  else
    local WideResult = Left + Right + CarryIn
    C = (WideResult >> 32) & 1
    V = ((~(Left ~ Right) & (Left ~ Result) & 0x80000000) ~= 0) and 1 or 0
  end

  UpdateFlags(Result)

  Context.Cpsr = Context.Cpsr & ~(1 << 29) | (C << 29)
  Context.Cpsr = Context.Cpsr & ~(1 << 28) | (V << 28)
end

function Svc(Immediate)
  return
end
