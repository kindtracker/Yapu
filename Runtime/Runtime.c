#include "Runtime.h"
#include <poll.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <termios.h>
#include <unistd.h>

struct pollfd Fd = {.fd = STDIN_FILENO, .events = POLLIN};
uint8_t Memory[MemorySize];
struct termios OldAttributes;

void Exit(int Status) {
  tcsetattr(STDIN_FILENO, TCSANOW, &OldAttributes);
  exit(Status);
}

uint32_t MemoryRead(ContextType *Context, uint32_t Address, int Size) {
  uint32_t Result = 0;

  if (Address >= 0xF0000000) {
    switch (Address) {
    case 0xF0000000: {
      int Status = poll(&Fd, 1, 0);

      if (Status > 0 && (Fd.revents & POLLIN)) {
        int Character = getchar();
        return Character;
      }

      return 0;
    }
    default:
      fprintf(stderr,
              "Kernel attempted to read from unmapped MMIO address 0x%08X\n",
              Address);
      Exit(1);
    }
  }

  memcpy(&Result, Memory + Address, Size);
  return Result;
}

void MemoryWrite(ContextType *Context, uint32_t Address, uint32_t Value,
                 int Size) {
  if (Address >= 0xF0000000) {
    switch (Address) {
    case 0xF0000000: {
      putc((unsigned char)Value, stderr);
      return;
    }
    default:
      fprintf(stderr,
              "Kernel attempted to write to unmapped MMIO address 0x%08X\n",
              Address);
      Exit(1);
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

int main(int Argc, char *Argv[]) {
  struct termios Attributes;

  tcgetattr(STDIN_FILENO, &OldAttributes);

  tcgetattr(STDIN_FILENO, &Attributes);
  Attributes.c_lflag &= ~(ECHO | ICANON);
  tcsetattr(STDIN_FILENO, TCSANOW, &Attributes);

  int Status = GeneratedMainFunction(Argc, Argv);
  Exit(Status);
}
