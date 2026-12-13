#pragma once
#include <stdint.h>

typedef struct {
  uint32_t N : 1;
  uint32_t Z : 1;
  uint32_t C : 1;
  uint32_t V : 1;
  uint32_t I : 1;
  uint32_t F : 1;
  uint32_t T : 1;
  uint32_t Reserved : 25;
} CpsrType;

typedef struct {
  uint32_t Registers[16];
  CpsrType Cpsr;
} ContextType;

#define r0 (Context->Registers[0])
#define r1 (Context->Registers[1])
#define r2 (Context->Registers[2])
#define r3 (Context->Registers[3])
#define r4 (Context->Registers[4])
#define r5 (Context->Registers[5])
#define r6 (Context->Registers[6])
#define r7 (Context->Registers[7])
#define r8 (Context->Registers[8])
#define r9 (Context->Registers[9])
#define r10 (Context->Registers[10])
#define r11 (Context->Registers[11])
#define r12 (Context->Registers[12])
#define r13 (Context->Registers[13])
#define r14 (Context->Registers[14])
#define r15 (Context->Registers[15])
#define cpsr (Context->Cpsr)
#define Cpsr (Context->Cpsr)

uint8_t MemoryRead8(ContextType *Context, uint32_t Address);
uint16_t MemoryRead16(ContextType *Context, uint32_t Address);
uint32_t MemoryRead32(ContextType *Context, uint32_t Address);
void MemoryWrite8(ContextType *Context, uint32_t Address, uint8_t Value);
void MemoryWrite16(ContextType *Context, uint32_t Address, uint16_t Value);
void MemoryWrite32(ContextType *Context, uint32_t Address, uint32_t Value);
void Svc(ContextType *Context, uint32_t Immediate);
void UpdateFlags(ContextType *Context, uint32_t Value);

int FetchDecodeExecuteStore(ContextType *Context);
