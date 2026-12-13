#include "Yapu.h"
#include <capstone/capstone.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>

csh Handle;

#define Operand(Arm, Index) (&(Arm)->operands[Index])
#define DestinationOperand(Arm) Operand(Arm, 0)
#define SourceOperand(Arm, Index) Operand(Arm, Index)
#define RegisterName(Operand) cs_reg_name(Handle, (Operand)->reg)

#define IsRegister(Operand) ((Operand)->type == ARM_OP_REG)
#define IsImmediate(Operand) ((Operand)->type == ARM_OP_IMM)
#define IsMemory(Operand) ((Operand)->type == ARM_OP_MEM)
#define IsRegisterOrImmediate(Operand)                                         \
  (IsRegister(Operand) || IsImmediate(Operand))

static int AppendLine(const char *Format, ...) {
  va_list Args;
  va_start(Args, Format);
  vprintf(Format, Args);
  printf("\n");
  va_end(Args);
  return YapuOk;
}

int DecompilerInitialize(cs_mode Mode) {
  if (cs_open(CS_ARCH_ARM, Mode | CS_MODE_LITTLE_ENDIAN, &Handle) !=
      CS_ERR_OK) {
    LogError("Failed to initialize Capstone");
    return YapuError;
  }

  if (cs_option(Handle, CS_OPT_DETAIL, CS_OPT_ON) != CS_ERR_OK) {
    LogError("Failed to enable Capstone details");
    cs_close(&Handle);
    return YapuError;
  }

  return YapuOk;
}

void DecompilerShutdown(void) { cs_close(&Handle); }

int DecompileInstruction(const uint8_t *Code, size_t CodeSize, size_t Address,
                         size_t *InstructionSize) {
  cs_insn *Instruction = NULL;

  size_t Count = cs_disasm(Handle, Code, CodeSize, Address, 1, &Instruction);

  if (Count != 1) {
    LogError("Failed to disassemble instruction at 0x%08X", (uint32_t)Address);
    return YapuError;
  }

  LogInfo("0x%08X: %-10s %s", (uint32_t)Instruction->address,
          Instruction->mnemonic, Instruction->op_str);

  *InstructionSize = Instruction->size;

  cs_free(Instruction, Count);
  return YapuOk;
}
