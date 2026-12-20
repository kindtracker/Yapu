#include "Runtime.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

uint8_t Memory[MemorySize];

uint32_t MemoryRead(ContextType *Context, uint32_t Address, int Size) {
  uint32_t Result = 0;

  if (Address >= 0xF0000000) {
    switch (Address) {
    default:
      fprintf(stderr,
              "Kernel attempted to read from unmapped MMIO address 0x%08X\n",
              Address);
      exit(1);
    }
  }

  memcpy(&Result, Memory + Address, Size);
  return Result;
}

void MemoryWrite(ContextType *Context, uint32_t Address, uint32_t Value,
                 int Size) {
  if (Address >= 0xF0000000) {
    switch (Address) {
    case 0xF0000000:
      putc((unsigned char)Value, stderr);
      return;
    default:
      fprintf(stderr,
              "Kernel attempted to write to unmapped MMIO address 0x%08X\n",
              Address);
      exit(1);
    }
  }

  memcpy(Memory + Address, &Value, Size);
}

uint8_t MemoryRead8(ContextType *Context, uint32_t Address) {
  return MemoryRead(Context, Address, 1);
}

uint16_t MemoryRead16(ContextType *Context, uint32_t Address) {
  return MemoryRead(Context, Address, 2);
}

uint32_t MemoryRead32(ContextType *Context, uint32_t Address) {
  return MemoryRead(Context, Address, 4);
}

void MemoryWrite8(ContextType *Context, uint32_t Address, uint8_t Value) {
  MemoryWrite(Context, Address, Value, 1);
}

void MemoryWrite16(ContextType *Context, uint32_t Address, uint16_t Value) {
  MemoryWrite(Context, Address, Value, 2);
}

void MemoryWrite32(ContextType *Context, uint32_t Address, uint32_t Value) {
  MemoryWrite(Context, Address, Value, 4);
}

int Svc(ContextType *Context, uint32_t Immediate) {
  printf("Svc Number: %d\n", r7);
  return 1;
}

void UpdateFlags(ContextType *Context, uint32_t Value) {
  Context->Cpsr.N = (Value >> 31) & 1;
  Context->Cpsr.Z = (Value == 0);
}

void UpdateArithmeticFlags(ContextType *Context, uint32_t Left, uint32_t Right,
                           uint32_t Result, bool Subtract, uint32_t CarryIn) {
  uint32_t Borrow = 1 - CarryIn;

  cpsr.N = (Result >> 31) & 1;
  cpsr.Z = (Result == 0);

  if (Subtract) {
    uint64_t Subtrahend = (uint64_t)Right + Borrow;
    cpsr.C = (uint64_t)Left >= Subtrahend;

    int64_t SignedResult =
        (int64_t)(int32_t)Left - (int64_t)(int32_t)Right - Borrow;

    cpsr.V = SignedResult > INT32_MAX || SignedResult < INT32_MIN;
  } else {
    uint64_t WideResult = (uint64_t)Left + Right + CarryIn;
    cpsr.C = (WideResult >> 32) & 1;

    int64_t SignedResult =
        (int64_t)(int32_t)Left + (int64_t)(int32_t)Right + CarryIn;

    cpsr.V = SignedResult > INT32_MAX || SignedResult < INT32_MIN;
  }
}

int main(int Argc, char *Argv[]) { return GeneratedMainFunction(Argc, Argv); }
