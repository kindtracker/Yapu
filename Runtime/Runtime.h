#pragma once
#include <stdint.h>

typedef struct {
  uint32_t Mode : 5;
  uint32_t T : 1;
  uint32_t F : 1;
  uint32_t I : 1;
  uint32_t Reserved : 20;
  uint32_t V : 1;
  uint32_t C : 1;
  uint32_t Z : 1;
  uint32_t N : 1;
} PsrType;

typedef struct {
  uint32_t Reserved : 28;
  uint32_t V : 1;
  uint32_t C : 1;
  uint32_t Z : 1;
  uint32_t N : 1;
} ApsrType;

typedef struct {
  uint32_t Registers[16];
  PsrType Cpsr;
  PsrType Spsr;
  ApsrType Apsr;
  bool ThumbMode;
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
#define r16 (Context->Registers[16])
#define r17 (Context->Registers[17])
#define r18 (Context->Registers[18])
#define r19 (Context->Registers[19])
#define r20 (Context->Registers[20])
#define r21 (Context->Registers[21])
#define r22 (Context->Registers[22])
#define r23 (Context->Registers[23])
#define r24 (Context->Registers[24])
#define r25 (Context->Registers[25])
#define r26 (Context->Registers[26])
#define r27 (Context->Registers[27])
#define r28 (Context->Registers[28])
#define r29 (Context->Registers[29])
#define r30 (Context->Registers[30])
#define r31 (Context->Registers[31])
#define cpsr (Context->Cpsr)
#define spsr (Context->Spsr)
#define apsr (Context->Apsr)
#define thumb (Context->ThumbMode)

#define thumb (Context->ThumbMode)

#define Read8(Address) MemoryRead8(Context, Address)
#define Read16(Address) MemoryRead16(Context, Address)
#define Read32(Address) MemoryRead32(Context, Address)
#define Write8(Address, Value) MemoryWrite8(Context, Address, Value)
#define Write16(Address, Value) MemoryWrite16(Context, Address, Value)
#define Write32(Address, Value) MemoryWrite32(Context, Address, Value)

#define ReadBytes(Address, Size) MemoryReadBytes(Context, Address, Size)
#define WriteBytes(Address, Size, Bytes)                                       \
  MemoryWriteBytes(Context, Address, Size, Bytes)
#define ReadString(Address) MemoryReadString(Context, Address)
#define MemoryPointer(Address) MemoryPointer_(Context, Address)

#define YapuOk 1
#define YapuError 0

#define Malloc(Size)                                                           \
  ({                                                                           \
    void *Memory = malloc(Size);                                               \
    if (Memory == NULL) {                                                      \
      LogError("Failed to allocate %zu bytes of memory", Size);                \
    }                                                                          \
    memset(Memory, 0, Size);                                                   \
    Memory;                                                                    \
  })

#define Free(Pointer) free(Pointer)
#define StrDup(String) strcpy(Malloc(strlen((char *)String) + 1), String)

#define LogTrace(...) Log(LogTraceLevel, __FILE__, __LINE__, __VA_ARGS__)
#define LogDebug(...) Log(LogDebugLevel, __FILE__, __LINE__, __VA_ARGS__)
#define LogInfo(...) Log(LogInfoLevel, __FILE__, __LINE__, __VA_ARGS__)
#define LogWarn(...) Log(LogWarnLevel, __FILE__, __LINE__, __VA_ARGS__)
#define LogError(...) Log(LogErrorLevel, __FILE__, __LINE__, __VA_ARGS__)
#define LogFatal(...) Log(LogFatalLevel, __FILE__, __LINE__, __VA_ARGS__)

#define MemorySize (1024 * 1024)

enum {
  LogTraceLevel,
  LogDebugLevel,
  LogInfoLevel,
  LogWarnLevel,
  LogErrorLevel,
  LogFatalLevel
};

enum { MemoryAccess8 = 1, MemoryAccess16 = 2, MemoryAccess32 = 4 };

uint8_t MemoryRead8(ContextType *Context, uint32_t Address);
uint16_t MemoryRead16(ContextType *Context, uint32_t Address);
uint32_t MemoryRead32(ContextType *Context, uint32_t Address);
void MemoryWrite8(ContextType *Context, uint32_t Address, uint8_t Value);
void MemoryWrite16(ContextType *Context, uint32_t Address, uint16_t Value);
void MemoryWrite32(ContextType *Context, uint32_t Address, uint32_t Value);

int Svc(ContextType *Context, uint32_t Immediate);
void UpdateFlags(ContextType *Context, uint32_t Value);
void UpdateArithmeticFlags(ContextType *Context, uint32_t Left, uint32_t Right,
                           uint32_t Result, bool Subtract, uint32_t CarryIn);

int FetchDecodeExecuteStore(ContextType *Context);
int GeneratedMainFunction(int Argc, char *Argv[]);
