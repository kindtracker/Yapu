#pragma once
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

#define YapuOk 1
#define YapuFail 0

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

enum {
  LogTraceLevel,
  LogDebugLevel,
  LogInfoLevel,
  LogWarnLevel,
  LogErrorLevel,
  LogFatalLevel
};

const char *Fopen(const char *FileName, const char *Mode, size_t *FileSize);
int Log(int Level, const char *FileName, int Line, const char *Format, ...);
int LogSetLevel(int Level);

void DecompileElfFile(const char *File, size_t FileSize);
