#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <grp.h>
#include <mntent.h>
#include <sched.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/capability.h>
#include <sys/dir.h>
#include <sys/io.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/mount.h>
#include <sys/prctl.h>
#include <sys/ptrace.h>
#include <sys/resource.h>
#include <sys/select.h>
#include <sys/sendfile.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/statfs.h>
#include <sys/sysinfo.h>
#include <sys/time.h>
#include <sys/times.h>
#include <sys/timex.h>
#include <sys/types.h>
#include <sys/uio.h>
#include <sys/vfs.h>
#include <sys/wait.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>

#include "Runtime.h"

uint8_t Memory[MemorySize];

static bool MemoryRangeValid(uint32_t Address, uint32_t Size) {
  return Address <= MemorySize && Size <= MemorySize - Address;
}

uint8_t MemoryRead8(ContextType *Context, uint32_t Address) {
  uint8_t Result = 0;

  if (!MemoryRangeValid(Address, sizeof(uint8_t))) {
    return 0;
  }

  memcpy(&Result, Memory + Address, sizeof(uint8_t));
  return Result;
}

uint16_t MemoryRead16(ContextType *Context, uint32_t Address) {
  uint16_t Result = 0;

  if (!MemoryRangeValid(Address, sizeof(uint16_t))) {
    return 0;
  }

  memcpy(&Result, Memory + Address, sizeof(uint16_t));
  return Result;
}

uint32_t MemoryRead32(ContextType *Context, uint32_t Address) {
  uint32_t Result = 0;

  if (!MemoryRangeValid(Address, sizeof(uint32_t))) {
    return 0;
  }

  memcpy(&Result, Memory + Address, sizeof(uint32_t));
  return Result;
}

void MemoryWrite8(ContextType *Context, uint32_t Address, uint8_t Value) {
  if (!MemoryRangeValid(Address, sizeof(uint8_t))) {
    return;
  }

  memcpy(Memory + Address, &Value, sizeof(uint8_t));
}

void MemoryWrite16(ContextType *Context, uint32_t Address, uint16_t Value) {
  if (!MemoryRangeValid(Address, sizeof(uint16_t))) {
    return;
  }

  memcpy(Memory + Address, &Value, sizeof(uint16_t));
}

void MemoryWrite32(ContextType *Context, uint32_t Address, uint32_t Value) {
  if (!MemoryRangeValid(Address, sizeof(uint32_t))) {
    return;
  }

  memcpy(Memory + Address, &Value, sizeof(uint32_t));
}

void *MemoryReadBytes(ContextType *Context, uint32_t Address, uint32_t Size) {
  if (!MemoryRangeValid(Address, Size)) {
    return NULL;
  }

  uint8_t *Bytes = Malloc(Size);

  if (Bytes == NULL) {
    return NULL;
  }

  memcpy(Bytes, Memory + Address, Size);

  return Bytes;
}

void MemoryWriteBytes(ContextType *Context, uint32_t Address, uint32_t Size,
                      uint8_t *Bytes) {
  if (!MemoryRangeValid(Address, Size) || (Size != 0 && Bytes == NULL)) {
    return;
  }

  memcpy(Memory + Address, Bytes, Size);
}

char *MemoryReadString(ContextType *Context, uint32_t Address) {
  if (!MemoryRangeValid(Address, 1)) {
    return NULL;
  }

  uint32_t Size = 0;
  uint32_t Capacity = 256;
  char *String = Malloc(Capacity);

  if (String == NULL) {
    return NULL;
  }

  while (Address + Size < MemorySize) {
    if (Size + 1 >= Capacity) {
      Capacity *= 2;

      char *NewString = Realloc(String, Capacity);

      if (NewString == NULL) {
        Free(String);
        return NULL;
      }

      String = NewString;
    }

    char Character = Read8(Address + Size);
    String[Size++] = Character;

    if (Character == '\0') {
      return String;
    }
  }

  Free(String);
  return NULL;
}

void *MemoryPointer_(ContextType *Context, uint32_t Address) {
  if (!MemoryRangeValid(Address, 1)) {
    return NULL;
  }

  return &Memory[Address];
}

uint32_t SvcResult(long Result) {
  if (Result == -1) {
    return -errno;
  }

  return Result;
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

  return -ENOSYS;
}

// 0x3
uint32_t SvcRead(ContextType *Context) {
  uint8_t *Buffer = Malloc(r2);

  ssize_t Result = read(r0, Buffer, r2);

  if (Result == -1) {
    uint32_t Status = SvcResult(Result);
    Free(Buffer);
    return Status;
  }

  WriteBytes(r1, Result, Buffer);
  Free(Buffer);

  return Result;
}

// 0x4
uint32_t SvcWrite(ContextType *Context) {
  uint8_t *Buffer = ReadBytes(r1, r2);

  ssize_t Result = write(r0, Buffer, r2);

  Free(Buffer);

  return SvcResult(Result);
}

// 0x5
uint32_t SvcOpen(ContextType *Context) {
  // TODO: Flags may be different from host
  char *Buffer = ReadString(r0);

  int Fd = open(Buffer, r1, r2);

  Free(Buffer);

  return SvcResult(Fd);
}

// 0x6
uint32_t SvcClose(ContextType *Context) { return SvcResult(close(r0)); }

// 0x8
uint32_t SvcCreate(ContextType *Context) {
  char *FileName = ReadString(r0);

  int Fd = creat(FileName, r1);

  Free(FileName);

  return SvcResult(Fd);
}

// 0x9
uint32_t SvcLink(ContextType *Context) {
  char *OldName = ReadString(r0);
  char *NewName = ReadString(r1);

  int Result = link(OldName, NewName);

  Free(OldName);
  Free(NewName);

  return SvcResult(Result);
}

// 0xa
uint32_t SvcUnlink(ContextType *Context) {
  char *PathName = ReadString(r0);

  int Result = unlink(PathName);

  Free(PathName);

  return SvcResult(Result);
}

// 0xb
uint32_t SvcExecve(ContextType *Context) {
  // TODO: Need process manager

  return -ENOSYS;
}

// 0xc
uint32_t SvcChdir(ContextType *Context) {
  char *FileName = ReadString(r0);

  int Result = chdir(FileName);

  Free(FileName);

  return SvcResult(Result);
}

// 0xe
uint32_t SvcMknod(ContextType *Context) {
  // TODO: Mode and dev may be different from host
  char *FileName = ReadString(r0);

  int Result = mknod(FileName, r1, r2);

  Free(FileName);

  return SvcResult(Result);
}

// 0xf
uint32_t SvcChangeMode(ContextType *Context) {
  char *FileName = ReadString(r0);

  int Result = chmod(FileName, r1);

  Free(FileName);

  return SvcResult(Result);
}

// 0x10
uint32_t SvclChangeOwnership(ContextType *Context) {
  char *FileName = ReadString(r0);

  int Result = lchown(FileName, r1, r2);

  Free(FileName);

  return SvcResult(Result);
}

// 0x13
uint32_t SvcLseek(ContextType *Context) {
  return SvcResult(lseek(r0, (int32_t)r1, r2));
}

// 0x14
uint32_t SvcGetpid(ContextType *Context) { return getpid(); }

// 0x15
uint32_t SvcMount(ContextType *Context) {
  char *Device = ReadString(r0);
  char *Directory = ReadString(r1);
  char *Type = ReadString(r2);
  void *Data = NULL;

  if (r4 != 0) {
    Data = MemoryPointer(r4);
  }

  int Result = mount(Device, Directory, Type, r3, Data);

  Free(Device);
  Free(Directory);
  Free(Type);

  return SvcResult(Result);
}

// 0x17
uint32_t SvcSetuid(ContextType *Context) { return SvcResult(setuid(r0)); }

// 0x18
uint32_t SvcGetuid(ContextType *Context) { return getuid(); }

// 0x1a
uint32_t SvcPtrace(ContextType *Context) {
  errno = 0;

  long Result = ptrace(r0, r1, r2, r3);

  if (Result == -1 && errno != 0) {
    return (uint32_t)-errno;
  }

  return Result;
}

// 0x1d
uint32_t SvcPause(ContextType *Context) { return SvcResult(pause()); }

// 0x21
uint32_t SvcAccess(ContextType *Context) {
  char *FileName = ReadString(r0);

  int Result = access(FileName, r1);

  Free(FileName);

  return SvcResult(Result);
}

// 0x22
uint32_t SvcNice(ContextType *Context) {
  errno = 0;

  int Result = nice(r0);

  if (Result == -1 && errno != 0) {
    return (uint32_t)-errno;
  }

  return Result;
}

// 0x24
uint32_t SvcSync(ContextType *Context) {
  sync();

  return 0;
}

// 0x25
uint32_t SvcKill(ContextType *Context) { return SvcResult(kill(r0, r1)); }

// 0x26
uint32_t SvcRename(ContextType *Context) {
  char *OldName = ReadString(r0);
  char *NewName = ReadString(r1);

  int Result = rename(OldName, NewName);

  Free(OldName);
  Free(NewName);

  return SvcResult(Result);
}

// 0x27
uint32_t SvcMkdir(ContextType *Context) {
  char *PathName = ReadString(r0);

  int Result = mkdir(PathName, r1);

  Free(PathName);

  return SvcResult(Result);
}

// 0x28
uint32_t SvcRmdir(ContextType *Context) {
  char *PathName = ReadString(r0);

  int Result = rmdir(PathName);

  Free(PathName);

  return SvcResult(Result);
}

// 0x29
uint32_t SvcDup(ContextType *Context) { return SvcResult(dup(r0)); }

// 0x2a
uint32_t SvcPipe(ContextType *Context) {
  int Fds[2];

  int Result = pipe(Fds);

  if (Result == -1) {
    return SvcResult(Result);
  }

  WriteBytes(r0, sizeof(Fds), (uint8_t *)Fds);

  return 0;
}

// 0x2b
uint32_t SvcTimes(ContextType *Context) {
  struct tms Times;
  clock_t Result = times(&Times);

  if (Result == (clock_t)-1) {
    return SvcResult(Result);
  }

  if (!MemoryRangeValid(r0, sizeof(Times))) {
    return -EFAULT;
  }

  WriteBytes(r0, sizeof(Times), (uint8_t *)&Times);

  return Result;
}

// 0x2d
uint32_t SvcBrk(ContextType *Context) {
  // TODO: Need heap

  return -ENOSYS;
}

// 0x2e
uint32_t SvcSetGid(ContextType *Context) { return SvcResult(setgid(r0)); }

// 0x2f
uint32_t SvcGetGid(ContextType *Context) { return getgid(); }

// 0x31
uint32_t SvcGeteUid(ContextType *Context) { return geteuid(); }

// 0x32
uint32_t SvcGeteGid(ContextType *Context) { return getegid(); }

// 0x33
uint32_t SvcAcct(ContextType *Context) {
  char *Name = ReadString(r0);

  int Result = acct(Name);

  Free(Name);

  return SvcResult(Result);
}

// 0x34
uint32_t SvcUmount2(ContextType *Context) {
  char *Name = ReadString(r0);

  int Result = umount2(Name, r1);

  Free(Name);

  return SvcResult(Result);
}

// 0x36
uint32_t SvcIoctl(ContextType *Context) {
  void *Argument = (void *)(uintptr_t)r2;

  switch (r1) {
  case FIONREAD:
  case TIOCGWINSZ:
  case TIOCSWINSZ:
  case TCGETS:
  case TCSETS:
  case TCSETSW:
  case TCSETSF:
    Argument = MemoryPointer(r2);

    if (Argument == NULL) {
      return -EFAULT;
    }

    break;
  }

  return SvcResult(ioctl(r0, r1, Argument));
}

// 0x37
uint32_t SvcFcntl(ContextType *Context) {
  long Argument = r2;

  switch (r1) {
  case F_GETLK:
  case F_SETLK:
  case F_SETLKW:
    Argument = (long)MemoryPointer(r2);

    if (Argument == 0) {
      return -EFAULT;
    }

    break;
  }

  return SvcResult(fcntl(r0, r1, Argument));
}

// 0x39
uint32_t SvcSetpGid(ContextType *Context) { return SvcResult(setpgid(r0, r1)); }

// 0x3c
uint32_t SvcUmask(ContextType *Context) { return umask(r0); }

// 0x3d
uint32_t SvcChangeRoot(ContextType *Context) {
  char *FileName = ReadString(r0);

  int Result = chroot(FileName);

  Free(FileName);

  return SvcResult(Result);
}

// 0x3e
uint32_t SvcuStat(ContextType *Context) {
  struct statfs Buffer;
  int Result = -1;

  FILE *Mounts = fopen("/proc/self/mounts", "r");
  struct mntent *Entry;

  while (Mounts && (Entry = getmntent(Mounts))) {
    struct stat Stat;

    if (stat(Entry->mnt_dir, &Stat) == 0 && Stat.st_dev == r0) {
      Result = statfs(Entry->mnt_dir, &Buffer);
      break;
    }
  }

  if (Mounts) {
    fclose(Mounts);
  }

  if (Result != 0) {
    return SvcResult(Result);
  }

  WriteBytes(r1, sizeof(Buffer), (uint8_t *)&Buffer);

  return SvcResult(Result);
}

// 0x3f
uint32_t SvcDuplicate2(ContextType *Context) {
  int Result = dup2(r0, r1);

  return SvcResult(Result);
}

// 0x40
uint32_t SvcGetpPid(ContextType *Context) { return getppid(); }

// 0x41
uint32_t SvcGetpGrp(ContextType *Context) { return getpgrp(); }

// 0x42
uint32_t SvcSetSid(ContextType *Context) {
  int Result = setsid();

  return SvcResult(Result);
}

// 0x43
uint32_t SvcSigAction(ContextType *Context) {
  struct sigaction *Action =
      r1 ? (struct sigaction *)ReadBytes(r1, sizeof(struct sigaction)) : NULL;
  struct sigaction *OldAction =
      r2 ? (struct sigaction *)Malloc(sizeof(struct sigaction)) : NULL;

  int Result = sigaction(r0, Action, OldAction);

  if (Result == 0 && OldAction) {
    WriteBytes(r2, sizeof(struct sigaction), (uint8_t *)OldAction);
  }

  Free(Action);
  Free(OldAction);

  return SvcResult(Result);
}

// 0x46
uint32_t SvcSetReUid(ContextType *Context) {
  int Result = setreuid(r0, r11);

  return SvcResult(Result);
}

// 0x47
uint32_t SvcSetReGid(ContextType *Context) {
  int Result = setregid(r0, r11);

  return SvcResult(Result);
}

// 0x48
uint32_t SvcSigSuspend(ContextType *Context) {
  sigset_t *Set = (sigset_t *)ReadBytes(r0, sizeof(sigset_t));

  int Result = sigsuspend(Set);

  Free(Set);

  return SvcResult(Result);
}

// 0x49
uint32_t SvcSigPending(ContextType *Context) {
  sigset_t *Set = Malloc(sizeof(sigset_t));

  int Result = sigpending(Set);

  if (Result == 0) {
    WriteBytes(r0, sizeof(sigset_t), (uint8_t *)Set);
  }

  Free(Set);

  return SvcResult(Result);
}

// 0x4a
uint32_t SvcSetHostname(ContextType *Context) {
  char *Name = (char *)ReadBytes(r0, r1);

  int Result = sethostname(Name, r1);

  Free(Name);

  return SvcResult(Result);
}

// 0x4b
uint32_t SvcSetrLimit(ContextType *Context) {
  struct rlimit *rLimit = ReadBytes(r1, sizeof(struct rlimit));

  int Result = setrlimit(r0, rLimit);

  Free(rLimit);

  return SvcResult(Result);
}

// 0x4d
uint32_t SvcGetrUsage(ContextType *Context) {
  struct rusage *rUsage = Malloc(sizeof(struct rusage));

  int Result = getrusage(r0, rUsage);

  if (Result == 0) {
    WriteBytes(r2, sizeof(struct rusage), (uint8_t *)rUsage);
  }

  Free(rUsage);

  return SvcResult(Result);
}

// 0x4e
uint32_t SvcGetTimeOfDay(ContextType *Context) {
  struct timeval *TimeValue = Malloc(sizeof(struct timeval));
  struct timezone *TimeZone = Malloc(sizeof(struct timezone));

  int Result = gettimeofday(TimeValue, TimeZone);

  if (Result == 0) {
    WriteBytes(r0, sizeof(struct timeval), (uint8_t *)TimeValue);
    WriteBytes(r1, sizeof(struct timezone), (uint8_t *)TimeZone);
  }

  Free(TimeValue);
  Free(TimeZone);

  return SvcResult(Result);
}

// 0x4f
uint32_t SvcSetTimeOfDay(ContextType *Context) {
  struct timeval *TimeValue = ReadBytes(r0, sizeof(struct timeval));
  struct timezone *TimeZone = ReadBytes(r1, sizeof(struct timezone));

  int Result = settimeofday(TimeValue, TimeZone);

  Free(TimeValue);
  Free(TimeZone);

  return SvcResult(Result);
}

// 0x50
uint32_t SvcGetGroups(ContextType *Context) {
  gid_t *GroupList = Malloc(r0 * sizeof(gid_t));

  int Result = getgroups(r0, GroupList);

  if (Result >= 0) {
    WriteBytes(r1, Result * sizeof(gid_t), (uint8_t *)GroupList);
  }

  Free(GroupList);

  return SvcResult(Result);
}

// 0x52
uint32_t SvcSelect(ContextType *Context) {
  struct {
    int N;
    fd_set *Read;
    fd_set *Write;
    fd_set *Except;
    struct timeval *Timeout;
  } *Arguments = MemoryPointer(r0);

  return SvcResult(select(Arguments->N, Arguments->Read, Arguments->Write,
                          Arguments->Except, Arguments->Timeout));
}

// 0x51
uint32_t SvcSetGroups(ContextType *Context) {
  gid_t *GroupList = ReadBytes(r1, r0 * sizeof(gid_t));

  int Result = setgroups(r0, GroupList);

  Free(GroupList);

  return SvcResult(Result);
}

// 0x53
uint32_t SvcSymLink(ContextType *Context) {
  char *Old = ReadString(r0);
  char *New = ReadString(r1);

  int Result = symlink(Old, New);

  Free(Old);
  Free(New);

  return SvcResult(Result);
}

// 0x55
uint32_t SvcReadLink(ContextType *Context) {
  char *Path = ReadString(r0);
  char *Buffer = ReadBytes(r1, r2);

  int Result = readlink(Path, Buffer, r2)

      Free(Buffer);

  return SvcResult(Result);
}

// 0x56
uint32_t SvcUseLib(ContextType *Context) {
  // TODO: Need to recompile library
  return SvcResult(-ENOSYS);
}

// 0x57
uint32_t SvcSwapOn(ContextType *Context) {
  char *SpecialFile = ReadString(r0);

  int Result = swapon(SpecialFile, r1);

  Free(SpecialFile);

  return SvcResult(Result);
}

// 0x58
uint32_t SvcReboot(ContextType *Context) {
  int Result = reboot(r0, r1, r2);

  return SvcResult(Result);
}

// 0x5b
uint32_t SvcMunMap(ContextType *Context) {
  // TODO: Need memory managent
  return SvcResult(-ENOSYS);
}

// 0x5c
uint32_t SvcTruncate(ContextType *Context) {
  char *Path = ReadString(r0);

  int Result = truncate(Path, r1);

  Free(Path);

  return SvcResult(Result);
}

// 0x5d
uint32_t SvcfTruncate(ContextType *Context) {
  int Result = truncate(r0, r1);

  return SvcResult(Result);
}

// 0x5e
uint32_t SvcfChangeMode(ContextType *Context) {
  int Result = fchmod(r0, r1);

  return SvcResult(Result);
}

// 0x5f
uint32_t SvcfChOwnership(ContextType *Context) {
  int Result = fchown(r0, r1);

  return SvcResult(Result);
}

// 0x60
uint32_t SvcGetPriority(ContextType *Context) { return getpriority(r0, r1); }

// 0x61
uint32_t SvcSetPriority(ContextType *Context) {
  int Result = setpriority(r0, r1, r2);

  return SvcResult(Result);
}

// 0x63
uint32_t SvcStatFs(ContextType *Context) {
  char *Path = ReadString(r0);
  struct statfs *Buffer = ReadBytes(r1, sizeof(struct statfs));

  int Result = statfs(Path, Buffer);

  return SvcResult(Result);
}

// 0x64
uint32_t SvcfStatFs(ContextType *Context) {
  struct statfs *Buffer = ReadBytes(r1, sizeof(struct statfs));

  int Result = statfs(r0, Buffer);

  return SvcResult(Result);
}

// 0x67
uint32_t SvcSyslog(ContextType *Context) {
  char *Buffer = ReadBytes(r1, r2);

  int Result = klogctl(r0, Buffer, r2);

  if (Result > 0) {
    WriteBytes(r1, Result, (uint8_t *)Buffer);
  }

  Free(Buffer);

  return SvcResult(Result);
}

// 0xa3
uint32_t SvcMreMap(ContextType *Context) {
  // TODO: Guest memory management.
  return -ENOSYS;
}

// 0xa4
uint32_t SvcSetResUid(ContextType *Context) {
  return SvcResult(setresuid(r0, r1, r2));
}

// 0xa5
uint32_t SvcGetResUid(ContextType *Context) {
  uid_t Real, Effective, Saved;
  getresuid(&Real, &Effective, &Saved);

  r0 = Real;
  r1 = Effective;
  r2 = Saved;
  return 0;
}

// 0xa8
uint32_t SvcPoll(ContextType *Context) {
  // TODO: Translate guest pollfd structures.
  return -ENOSYS;
}

// 0xaa
uint32_t SvcSetResGid(ContextType *Context) {
  return SvcResult(setresgid(r0, r1, r2));
}

// 0xab
uint32_t SvcGetResGid(ContextType *Context) {
  gid_t Real, Effective, Saved;
  getresgid(&Real, &Effective, &Saved);

  r0 = Real;
  r1 = Effective;
  r2 = Saved;
  return 0;
}

// 0xac
uint32_t SvcPrctl(ContextType *Context) {
  return SvcResult(prctl(r0, r1, r2, r3, r4));
}

// 0xad
uint32_t SvcRtSigReturn(ContextType *Context) {
  // TODO: Restore guest signal context.
  return -ENOSYS;
}

// 0xae
uint32_t SvcRtSigAction(ContextType *Context) {
  // TODO: Translate guest sigaction structures.
  return -ENOSYS;
}

// 0xaf
uint32_t SvcRtSigProcMask(ContextType *Context) {
  // TODO: Translate guest signal sets.
  return -ENOSYS;
}

// 0xb0
uint32_t SvcRtSigPending(ContextType *Context) {
  // TODO: Translate guest signal sets.
  return -ENOSYS;
}

// 0xb1
uint32_t SvcRtSigTimedWait(ContextType *Context) {
  // TODO: Translate guest signal sets and siginfo.
  return -ENOSYS;
}

// 0xb2
uint32_t SvcRtSigQueueInfo(ContextType *Context) {
  // TODO: Translate guest siginfo.
  return -ENOSYS;
}

// 0xb3
uint32_t SvcRtSigSuspend(ContextType *Context) {
  // TODO: Translate guest signal sets.
  return -ENOSYS;
}

// 0xb4
uint32_t SvcPread64(ContextType *Context) {
  uint8_t *Buffer = Malloc(r2);
  ssize_t Result = pread(r0, Buffer, r2, ((uint64_t)r4 << 32) | r3);

  if (Result > 0)
    WriteBytes(r1, Result, Buffer);

  Free(Buffer);
  return SvcResult(Result);
}

// 0xb5
uint32_t SvcPwrite64(ContextType *Context) {
  uint8_t *Buffer = ReadBytes(r1, r2);
  ssize_t Result = pwrite(r0, Buffer, r2, ((uint64_t)r4 << 32) | r3);

  Free(Buffer);
  return SvcResult(Result);
}

// 0xb6
uint32_t SvcChown(ContextType *Context) {
  char *Path = ReadString(r0);
  int Result = chown(Path, r1, r2);
  Free(Path);

  return SvcResult(Result);
}

// 0xb7
uint32_t SvcGetCwd(ContextType *Context) {
  char *Buffer = Malloc(r1);
  char *Result = getcwd(Buffer, r1);

  if (Result != NULL)
    WriteBytes(r0, strlen(Buffer) + 1, (uint8_t *)Buffer);

  Free(Buffer);
  return Result == NULL ? SvcResult(-1) : (uint32_t)(strlen(Buffer) + 1);
}

// 0xb8
uint32_t SvcCapGet(ContextType *Context) {
  // TODO: Translate guest capability structures.
  return -ENOSYS;
}

// 0xb9
uint32_t SvcCapSet(ContextType *Context) {
  // TODO: Translate guest capability structures.
  return -ENOSYS;
}

// 0xba
uint32_t SvcSigAltStack(ContextType *Context) {
  // TODO: Translate guest stack structures.
  return -ENOSYS;
}

// 0xbb
uint32_t SvcSendFile(ContextType *Context) {
  return SvcResult(sendfile(r0, r1, (off_t *)MemoryPointer(r2), r3));
}

// 0xbe
uint32_t SvcVFork(ContextType *Context) {
  // TODO: Guest process management.
  return -ENOSYS;
}

// 0xbf
uint32_t SvcUGetRLimit(ContextType *Context) {
  struct rlimit Limit;
  int Result = getrlimit(r0, &Limit);

  if (Result == 0)
    WriteBytes(r1, sizeof(Limit), (uint8_t *)&Limit);

  return SvcResult(Result);
}

// 0xc0
uint32_t SvcMemoryMap2(ContextType *Context) {
  // TODO: Map host memory into guest memory.
  return -ENOSYS;
}

void Svc(ContextType *Context, uint32_t Immediate) {
  uint32_t Status;

  switch (svcnumber) {
  case 0x1:
    Status = SvcExit(Context);
    return;
  case 0x2:
    Status = SvcFork(Context);
    break;
  case 0x3:
    Status = SvcRead(Context);
    break;
  case 0x4:
    Status = SvcWrite(Context);
    break;
  case 0x5:
    Status = SvcOpen(Context);
    break;
  case 0x6:
    Status = SvcClose(Context);
    break;
  case 0x8:
    Status = SvcCreate(Context);
    break;
  case 0x9:
    Status = SvcLink(Context);
    break;
  case 0xa:
    Status = SvcUnlink(Context);
    break;
  case 0xb:
    Status = SvcExecve(Context);
    break;
  case 0xc:
    Status = SvcChdir(Context);
    break;
  case 0xe:
    Status = SvcMknod(Context);
    break;
  case 0xf:
    Status = SvcChangeMode(Context);
    break;
  case 0x10:
    Status = SvclChangeOwnership(Context);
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
  case 0x2e:
    Status = SvcSetGid(Context);
    break;
  case 0x2f:
    Status = SvcGetGid(Context);
    break;
  case 0x31:
    Status = SvcGeteUid(Context);
    break;
  case 0x32:
    Status = SvcGeteGid(Context);
    break;
  case 0x33:
    Status = SvcAcct(Context);
    break;
  case 0x34:
    Status = SvcUmount2(Context);
    break;
  case 0x36:
    Status = SvcIoctl(Context);
    break;
  case 0x37:
    Status = SvcFcntl(Context);
    break;
  case 0x39:
    Status = SvcSetpGid(Context);
    break;
  case 0x3c:
    Status = SvcUmask(Context);
    break;
  case 0x3d:
    Status = SvcChangeRoot(Context);
    break;
  case 0x3e:
    Status = SvcuStat(Context);
    break;
  case 0x3f:
    Status = SvcDuplicate2(Context);
    break;
  case 0x40:
    Status = SvcGetpPid(Context);
    break;
  case 0x41:
    Status = SvcGetpGrp(Context);
    break;
  case 0x42:
    Status = SvcSetSid(Context);
    break;
  case 0x43:
    Status = SvcSigAction(Context);
    break;
  case 0x46:
    Status = SvcSetReUid(Context);
    break;
  case 0x47:
    Status = SvcSetReGid(Context);
    break;
  case 0x48:
    Status = SvcSigSuspend(Context);
    break;
  case 0x49:
    Status = SvcSigPending(Context);
    break;
  case 0x4a:
    Status = SvcSetHostname(Context);
    break;
  case 0x4b:
    Status = SvcSetrLimit(Context);
    break;
  case 0x4d:
    Status = SvcGetrUsage(Context);
    break;
  case 0x4e:
    Status = SvcGetTimeOfDay(Context);
    break;
  case 0x4f:
    Status = SvcSetTimeOfDay(Context);
    break;
  case 0x50:
    Status = SvcGetGroups(Context);
    break;
  case 0x51:
    Status = SvcSetGroups(Context);
    break;
  case 0xa3:
    Status = SvcMremap(Context);
    break;
  case 0xa4:
    Status = SvcSetResUid(Context);
    break;
  case 0xa5:
    Status = SvcGetResUid(Context);
    break;
  case 0xa8:
    Status = SvcPoll(Context);
    break;
  case 0xaa:
    Status = SvcSetResGid(Context);
    break;
  case 0xab:
    Status = SvcGetResGid(Context);
    break;
  case 0xac:
    Status = SvcPrctl(Context);
    break;
  case 0xad:
    Status = SvcRtSigReturn(Context);
    break;
  case 0xae:
    Status = SvcRtSigAction(Context);
    break;
  case 0xaf:
    Status = SvcRtSigProcMask(Context);
    break;
  case 0xb0:
    Status = SvcRtSigPending(Context);
    break;
  case 0xb1:
    Status = SvcRtSigTimedWait(Context);
    break;
  case 0xb2:
    Status = SvcRtSigQueueInfo(Context);
    break;
  case 0xb3:
    Status = SvcRtSigSuspend(Context);
    break;
  case 0xb4:
    Status = SvcPread64(Context);
    break;
  case 0xb5:
    Status = SvcPwrite64(Context);
    break;
  case 0xb6:
    Status = SvcChown(Context);
    break;
  case 0xb7:
    Status = SvcGetCwd(Context);
    break;
  case 0xb8:
    Status = SvcCapGet(Context);
    break;
  case 0xb9:
    Status = SvcCapSet(Context);
    break;
  case 0xba:
    Status = SvcSigAltStack(Context);
    break;
  case 0xbb:
    Status = SvcSendFile(Context);
    break;
  case 0xbe:
    Status = SvcVFork(Context);
    break;
  case 0xbf:
    Status = SvcUGetRLimit(Context);
    break;
  case 0xc0:
    Status = SvcMMap2(Context);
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
