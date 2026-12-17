#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mount.h>
#include <sys/ptrace.h>
#include <sys/stat.h>
#include <sys/times.h>
#include <time.h>
#include <unistd.h>

#include "Runtime.h"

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

char *MemoryReadString(ContextType *Context, uint32_t Address) {
  uint32_t Size = 0;
  uint32_t Capacity = 256;
  char *String = Malloc(Capacity);
  char Character;

  while (Character != '\0') {
    Character = Read8(Address + Size);

    if (Size >= Capacity) {
      Capacity *= 2;
      String = Realloc(String, Capacity);
    }

    String[Size++] = Character;
  }

  return String;
}

// 0x1
uint32_t SvcExit(ContextType *Context) {
  fprintf(stderr, "Process exited with %x\n", r0);
  exit(r0);

  return 0;
}

// 0x2
uint32_t SvcFork(ContextType *Context) {
  // TODO: Need process manager

  return 0;
}

// 0x3
uint32_t SvcRead(ContextType *Context) {
  char *Buffer = Malloc(r3);
  read(r0, Buffer, r3);
  WriteBytes(r2, r3, Buffer);

  return 0;
}

// 0x4
uint32_t SvcWrite(ContextType *Context) {
  uint8_t *Buffer = ReadBytes(r1, r2);
  fwrite(Buffer, 1, r2, stdout);
  free(Buffer);

  return 0;
}

// 0x5
uint32_t SvcOpen(ContextType *Context) {
  // TODO: Flags may be different from host
  uint8_t *Buffer = ReadString(r0);
  int Fd = open(Buffer, r1, r2);

  return Fd;
}

// 0x6
uint32_t SvcClose(ContextType *Context) {
  close(r0);

  return 0;
}

// 0x8
uint32_t SvcCreate(ContextType *Context) {
  r1 |= O_WRONLY | O_CREAT | O_TRUNC;
  int Fd = SvcOpen(Context);

  return Fd;
}

// 0x9
uint32_t SvcLink(ContextType *Context) {
  uint8_t *OldName = ReadString(r0);
  uint8_t *NewName = ReadString(r1);

  link(OldName, NewName);

  return 0;
}

// 0x10
uint32_t SvcUnlink(ContextType *Context) {
  uint8_t *PathName = ReadString(r0);

  unlink(PathName);

  return 0;
}

// 0xb
uint32_t SvcExecve(ContextType *Context) {
  // TODO: Need process manager

  return 0;
}

// 0xc
uint32_t SvcChdir(ContextType *Context) {
  const char *FileName = ReadString(r0);
  chdir(FileName);

  return 0;
}

// 0xe
uint32_t SvcMknod(ContextType *Context) {
  // TODO: Mode and dev may be different from host
  const char *FileName = ReadString(r0);
  mknod(FileName, r1, r2);

  return 0;
}

// 0xf
uint32_t SvcChmod(ContextType *Context) {
  const char *FileName = ReadString(r0);
  chmod(FileName, r1);

  return 0;
}

// 0x10
uint32_t SvcLchown(ContextType *Context) {
  char *FileName = ReadString(r0);
  lchown(FileName, r1, r2);

  return 0;
}

// 0x13
uint32_t SvcLseek(ContextType *Context) {
  lseek(r0, r1, r2);

  return 0;
}

// 0x14
uint32_t SvcGetpid(ContextType *Context) {
  int Pid = getpid();

  return Pid;
}

// 0x15
uint32_t SvcMount(ContextType *Context) {
  char *Device = ReadString(r0);
  char *Directory = ReadString(r1);
  char *Type = ReadString(r2);

  mount(Device, Directory, Type, r3, NULL);

  return 0;
}

// 0x17
uint32_t SvcSetuid(ContextType *Context) {
  setuid(r0);

  return 0;
}

// 0x18
uint32_t SvcGetuid(ContextType *Context) {
  int Uid = getuid();

  return Uid;
}

// 0x1a
uint32_t SvcPtrace(ContextType *Context) {
  ptrace(r0, r1, r2, r3);

  return 0;
}

// 0x1d
uint32_t SvcPause(ContextType *Context) {
  pause();

  return 0;
}

// 0x21
uint32_t SvcAccess(ContextType *Context) {
  char *FileName = ReadString(r0);
  access(FileName, r1);

  return 0;
}

// 0x22
uint32_t SvcNice(ContextType *Context) {
  nice(r0);

  return 0;
}

// 0x24
uint32_t SvcSync(ContextType *Context) {
  sync();

  return 0;
}

// 0x25
uint32_t SvcKill(ContextType *Context) {
  kill(r0, r1);

  return 0;
}

// 0x26
uint32_t SvcRename(ContextType *Context) {
  char *OldName = ReadString(r0);
  char *NewName = ReadString(r1);

  rename(OldName, NewName);

  return 0;
}

// 0x27
uint32_t SvcMkdir(ContextType *Context) {
  char *PathName = ReadString(r0);
  mkdir(PathName, r1);

  return 0;
}

// 0x28
uint32_t SvcRmdir(ContextType *Context) {
  char *PathName = ReadString(r0);
  rmdir(PathName);

  return 0;
}

// 0x29
uint32_t SvcDup(ContextType *Context) { return dup(r0); }

// 0x2a
uint32_t SvcPipe(ContextType *Context) {
  int Fds[2];
  pipe(Fds);
  WriteBytes(r0, sizeof(Fds), (uint8_t *)Fds);

  return 0;
}

// 0x2b
uint32_t SvcTimes(ContextType *Context) {
  struct tms Times;
  clock_t Result = times(&Times);
  WriteBytes(r0, sizeof(Times), (uint8_t *)&Times);

  return Result;
}

// 0x2d
uint32_t SvcBrk(ContextType *Context) {
  // TODO: Need heap

  return 0;
}

void Svc(ContextType *Context, uint32_t Immediate) {
  uint32_t Status;

  switch (svcnumber) {
  case 0x1:
    Status = SvcExit(Context);
    return;
  case 0x2:
    Status = SvcFork(Context);
    return;
  case 0x3:
    Status = SvcRead(Context);
    return;
  case 0x4:
    Status = SvcWrite(Context);
    return;
  case 0x5:
    Status = SvcOpen(Context);
    return;
  case 0x6:
    Status = SvcClose(Context);
    return;
  case 0x8:
    Status = SvcCreate(Context);
    return;
  case 0x9:
    Status = SvcLink(Context);
    return;
  case 0xa:
    Status = SvcUnlink(Context);
    return;
  case 0xb:
    Status = SvcExecve(Context);
    return;
  case 0xc:
    Status = SvcChdir(Context);
    return;
  case 0xe:
    Status = SvcMknod(Context);
    return;
  case 0xf:
    Status = SvcChmod(Context);
    return;
  case 0x10:
    Status = SvcLchown(Context);
    break;
  case 0x13:
    Status = SvcLseek(Context);
    break;
  case 0x14:
    Status = SvcGetpid(Context);
    break;
  case 0x15:
    Status = SvcMount(Context);
    break;
  case 0x17:
    Status = SvcSetuid(Context);
    break;
  case 0x18:
    Status = SvcGetuid(Context);
    break;
  case 0x1a:
    Status = SvcPtrace(Context);
    break;
  case 0x1d:
    Status = SvcPause(Context);
    break;
  case 0x21:
    Status = SvcAccess(Context);
    break;
  case 0x22:
    Status = SvcNice(Context);
    break;
  case 0x24:
    Status = SvcSync(Context);
    break;
  case 0x25:
    Status = SvcKill(Context);
    break;
  case 0x26:
    Status = SvcRename(Context);
    break;
  case 0x27:
    Status = SvcMkdir(Context);
    break;
  case 0x28:
    Status = SvcRmdir(Context);
    break;
  case 0x29:
    Status = SvcDup(Context);
    break;
  case 0x2a:
    Status = SvcPipe(Context);
    break;
  case 0x2b:
    Status = SvcTimes(Context);
    break;
  case 0x2d:
    Status = SvcBrk(Context);
    break;

  default: {
    LogFatal("Unsupported Svc number: 0x%x", svcnumber);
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
