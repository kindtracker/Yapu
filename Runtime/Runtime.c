#include "Runtime.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

uint8_t Memory[MemorySize];

uint8_t MemoryRead8(ContextType *Context, uint32_t Address) {
  uint8_t Result;
  memcpy(&Result, Memory + Address, sizeof(uint8_t));
  return Result;
}

uint16_t MemoryRead16(ContextType *Context, uint32_t Address) {
  uint16_t Result;
  memcpy(&Result, Memory + Address, sizeof(uint16_t));
  return Result;
}

uint32_t MemoryRead32(ContextType *Context, uint32_t Address) {
  uint32_t Result;
  memcpy(&Result, Memory + Address, sizeof(uint32_t));
  return Result;
}

void MemoryWrite8(ContextType *Context, uint32_t Address, uint8_t Value) {
  memcpy(Memory + Address, &Value, sizeof(uint8_t));
}

void MemoryWrite16(ContextType *Context, uint32_t Address, uint16_t Value) {
  memcpy(Memory + Address, &Value, sizeof(uint16_t));
}

void MemoryWrite32(ContextType *Context, uint32_t Address, uint32_t Value) {
  memcpy(Memory + Address, &Value, sizeof(uint32_t));
}

uint8_t *MemoryReadBytes(ContextType *Context, uint32_t Address,
                         uint32_t Size) {
  uint8_t *Bytes = Malloc(Size);

  for (uint32_t Pointer = Address, Idx = 0; Idx < Size; Pointer++) {
    uint8_t Byte = MemoryRead8(Context, Pointer);
    Bytes[Idx] = Byte;

    Idx++;
  }

  return Bytes;
}

void MemoryWriteBytes(ContextType *Context, uint32_t Address, uint32_t Size,
                      uint8_t *Bytes) {
  for (int Pointer = Address, Idx = 0; Idx < Size; Pointer++) {
    uint8_t Byte = Bytes[Idx];
    MemoryWrite8(Context, Pointer, Byte);

    Idx++;
  }
}

// 0x4
uint32_t SvcWrite(ContextType *Context) {
  uint32_t Size = r2;
  uint8_t *Buffer = ReadBytes(r1, Size);
  fwrite(Buffer, 1, Size, stdout);
  free(Buffer);

  return 0;
}

void Svc(ContextType *Context, uint32_t Immediate) {
  printf("Svc Number: %d\n", svcnumber);

  uint32_t Status;

  switch (svcnumber) {
  case 0x4: {
    Status = SvcWrite(Context);
    return;
  }
  }

  r0 = Status;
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
