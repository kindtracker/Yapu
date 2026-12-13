#include "Yapu.h"
#include <elf.h>
#include <stdio.h>

void DecompileElfFile(const char *File, size_t FileSize) {
  if (File == NULL || FileSize < sizeof(Elf32_Ehdr)) {
    LogError("Invalid ELF (File too small)");
    return;
  }

  const Elf32_Ehdr *Header = (const Elf32_Ehdr *)File;

  if (memcmp(Header->e_ident, ELFMAG, SELFMAG) != 0) {
    LogError("Invalid ELF (Bad magic)");
    return;
  }

  if (Header->e_ident[EI_CLASS] != ELFCLASS32 ||
      Header->e_ident[EI_DATA] != ELFDATA2LSB || Header->e_type != ET_EXEC ||
      Header->e_machine != EM_ARM || Header->e_version != EV_CURRENT ||
      Header->e_ident[EI_VERSION] != EV_CURRENT) {
    LogError("Invalid ELF (Unsupported format)");
    return;
  }

  if (Header->e_ehsize != sizeof(Elf32_Ehdr) ||
      Header->e_phentsize != sizeof(Elf32_Phdr)) {
    LogError("Invalid ELF (Invalid header size)");
    return;
  }

  if (Header->e_phnum == 0 || Header->e_phoff > FileSize ||
      Header->e_phnum > (FileSize - Header->e_phoff) / sizeof(Elf32_Phdr)) {
    LogError("Invalid ELF (Invalid program header table)");
    return;
  }

  const Elf32_Phdr *Phdr = (const Elf32_Phdr *)(File + Header->e_phoff);

  uint64_t MinAddress = UINT64_MAX;
  uint64_t MaxAddress = 0;
  bool EntryValid = false;

  uint32_t EntryAddress = Header->e_entry & ~1u;
  cs_mode Mode = (Header->e_entry & 1) ? CS_MODE_THUMB : CS_MODE_ARM;

  for (int Idx = 0; Idx < Header->e_phnum; Idx++) {
    const Elf32_Phdr *Ph = &Phdr[Idx];

    if (Ph->p_type != PT_LOAD || Ph->p_memsz == 0)
      continue;

    if (Ph->p_filesz > Ph->p_memsz || Ph->p_offset > FileSize ||
        Ph->p_filesz > FileSize - Ph->p_offset) {
      LogError("Invalid ELF (Invalid load segment)");
      return;
    }

    uint64_t SegmentEnd = (uint64_t)Ph->p_vaddr + Ph->p_memsz;

    if (SegmentEnd > UINT32_MAX + UINT64_C(1)) {
      LogError("Invalid ELF (Segment address overflow)");
      return;
    }

    uint64_t Address = Ph->p_vaddr & ~UINT64_C(0xfff);
    uint64_t End = (SegmentEnd + 0xfff) & ~UINT64_C(0xfff);

    if (Address < MinAddress)
      MinAddress = Address;

    if (End > MaxAddress)
      MaxAddress = End;

    if ((Ph->p_flags & PF_X) && EntryAddress >= Ph->p_vaddr &&
        (uint64_t)EntryAddress < SegmentEnd) {
      EntryValid = true;
    }
  }

  if (MinAddress == UINT64_MAX || MaxAddress <= MinAddress ||
      MaxAddress > UINT32_MAX + UINT64_C(1)) {
    LogError("Invalid ELF (No valid loadable segments)");
    return;
  }

  if (!EntryValid) {
    LogError("Invalid ELF (Entry point is not executable)");
    return;
  }

  if (DecompilerInitialize(Mode) != YapuOk)
    return;

  uint8_t ZeroBuffer[4096] = {0};

  for (int Idx = 0; Idx < Header->e_phnum; Idx++) {
    const Elf32_Phdr *Ph = &Phdr[Idx];

    if (Ph->p_type != PT_LOAD || Ph->p_memsz == 0)
      continue;

    /*CpuMemoryWriteBytes(Process->Context, Ph->p_vaddr,
                        (const uint8_t *)File + Ph->p_offset, Ph->p_filesz);*/

    uint64_t BssAddress = (uint64_t)Ph->p_vaddr + Ph->p_filesz;
    (void)BssAddress;
    size_t BssSize = Ph->p_memsz - Ph->p_filesz;

    while (BssSize > 0) {
      size_t Chunk =
          BssSize < sizeof(ZeroBuffer) ? BssSize : sizeof(ZeroBuffer);

      /*CpuMemoryWriteBytes(Process->Context, BssAddress, ZeroBuffer, Chunk);*/

      BssAddress += Chunk;
      BssSize -= Chunk;
    }

    if (!(Ph->p_flags & PF_X) || Ph->p_filesz == 0)
      continue;

    uint32_t CodeAddress = Ph->p_vaddr;
    size_t CodeSize = Ph->p_filesz;

    LogInfo("Executable segment: 0x%08X - 0x%08X", CodeAddress,
            CodeAddress + (uint32_t)CodeSize);

    size_t Offset = 0;

    if (EntryAddress >= CodeAddress &&
        (uint64_t)EntryAddress < (uint64_t)CodeAddress + CodeSize) {
      Offset = EntryAddress - CodeAddress;
    }

    while (Offset < CodeSize) {
      size_t InstructionSize = 0;

      int Status = DecompileInstruction(
          (const uint8_t *)File + Ph->p_offset + Offset, CodeSize - Offset,
          CodeAddress + Offset, &InstructionSize);

      if (Status == YapuError || InstructionSize == 0 ||
          InstructionSize > CodeSize - Offset) {
        LogFatal("Failed to decompile instruction");
        DecompilerShutdown();
        return;
      }

      Offset += InstructionSize;
    }
  }

  LogInfo("Entry: 0x%08X", Header->e_entry & ~1u);

  DecompilerShutdown();

  /*Process->HeapStart = MaxAddress;
  Process->ProgramBreak = MaxAddress;*/
}
