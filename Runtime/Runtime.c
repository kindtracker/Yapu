#include "Runtime.h"
#include <stdint.h>
#include <stdio.h>
#include <string.h>

uint8_t Memory[1024 * 1024];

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

void Svc(ContextType *Context, uint32_t Immediate) {
  printf("Svc Number: %d\n", r7);
}

void UpdateFlags(ContextType *Context, uint32_t Value) {
  printf("TODO: Implement UpdateFlags\n");
}

int main(int Argc, char *Argv[]) { return GeneratedMainFunction(Argc, Argv); }
