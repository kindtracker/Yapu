#include "Yapu.h"
#include <capstone/capstone.h>
#include <elf.h>

int AppendLine(const char *Format, ...) {
  va_list Args;
  va_start(Args, Format);

  vprintf(Format, Args);
  printf("\n");

  va_end(Args);

  return YapuOk;
}

#define Operand(Arm, Index) (&(Arm)->operands[Index])
#define DestinationOperand(Arm) Operand(Arm, 0)
#define SourceOperand(Arm, Index) Operand(Arm, Index)
#define RegisterName(Operand) cs_reg_name(Handle, (Operand)->reg)

#define IsRegister(Operand) ((Operand)->type == ARM_OP_REG)
#define IsImmediate(Operand) ((Operand)->type == ARM_OP_IMM)
#define IsMemory(Operand) ((Operand)->type == ARM_OP_MEM)
#define IsRegisterOrImmediate(Operand)                                         \
  (IsRegister(Operand) || IsImmediate(Operand))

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

  if (Header->e_ident[EI_CLASS] != ELFCLASS32) {
    LogError("Invalid ELF (Not 32-bit)");
    return;
  }

  if (Header->e_ident[EI_DATA] != ELFDATA2LSB) {
    LogError("Invalid ELF (Not little-endian)");
    return;
  }

  if (Header->e_type != ET_EXEC) {
    LogError("Invalid ELF (Not executable)");
    return;
  }

  if (Header->e_machine != EM_ARM) {
    LogError("Invalid ELF (Not ARM)");
    return;
  }

  if (Header->e_version != EV_CURRENT ||
      Header->e_ident[EI_VERSION] != EV_CURRENT) {
    LogError("Invalid ELF (Unsupported version)");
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

  for (int Idx = 0; Idx < Header->e_phnum; Idx++) {
    const Elf32_Phdr *Ph = &Phdr[Idx];

    if (Ph->p_type != PT_LOAD || Ph->p_memsz == 0) {
      continue;
    }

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

    if (Address < MinAddress) {
      MinAddress = Address;
    }

    if (End > MaxAddress) {
      MaxAddress = End;
    }
  }

  if (MinAddress == UINT64_MAX || MaxAddress <= MinAddress ||
      MaxAddress > UINT32_MAX + UINT64_C(1)) {
    LogError("Invalid ELF (No valid loadable segments)");
    return;
  }

  /*if (CpuMemoryMap(Process->Context, MinAddress, MaxAddress,
                   CpuAllNoPPermission) != 0) {
    LogError("Failed to map ELF memory");
    return;
  }*/

  uint8_t ZeroBuffer[4096] = {0};

  for (int Idx = 0; Idx < Header->e_phnum; Idx++) {
    const Elf32_Phdr *Ph = &Phdr[Idx];

    if (Ph->p_type != PT_LOAD || Ph->p_memsz == 0) {
      continue;
    }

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

    uint32_t CodeAddress = Ph->p_vaddr;
    uint32_t CodeSize = Ph->p_filesz;

    LogInfo("Executable segment: 0x%08X - 0x%08X", CodeAddress,
            CodeAddress + CodeSize);

    for (uint32_t Offset = 0; Offset < CodeSize; Offset += 4) {
      uint32_t Instruction;

      memcpy(&Instruction, File + Ph->p_offset + Offset, sizeof(Instruction));

      LogInfo("0x%08X: 0x%08X", CodeAddress + Offset, Instruction);
    }
  }

  bool EntryValid = false;

  for (int Idx = 0; Idx < Header->e_phnum; Idx++) {
    const Elf32_Phdr *Ph = &Phdr[Idx];

    if (Ph->p_type == PT_LOAD && (Ph->p_flags & PF_X) &&
        Header->e_entry >= Ph->p_vaddr &&
        (uint64_t)Header->e_entry < (uint64_t)Ph->p_vaddr + Ph->p_memsz) {
      EntryValid = true;
      break;
    }
  }

  if (!EntryValid) {
    LogError("Invalid ELF (Entry point is not executable)");
    return;
  }

  LogInfo("Entry: 0x08x", Header->e_entry);

  /*Process->HeapStart = MaxAddress;
  Process->ProgramBreak = MaxAddress;*/
}
