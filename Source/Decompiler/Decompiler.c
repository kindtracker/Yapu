#include "Yapu.h"
#include <capstone/arm.h>
#include <capstone/capstone.h>
#include <stdarg.h>
#include <stdbool.h>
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

bool ThumbMode = true;

int AppendLine(const char *Format, ...) {
  va_list Args;
  va_start(Args, Format);
  vfprintf(TargetFile, Format, Args);
  fprintf(TargetFile, "\n");
  va_end(Args);
  return YapuOk;
}

static const char *GetName(cs_arm_op *Operand) {
  static char Name[64];
  memset(Name, sizeof(Name), 0);

  if (IsRegister(Operand)) {
    switch (Operand->reg) {
    case ARM_REG_R0:
      return "r0";
    case ARM_REG_R1:
      return "r1";
    case ARM_REG_R2:
      return "r2";
    case ARM_REG_R3:
      return "r3";
    case ARM_REG_R4:
      return "r4";
    case ARM_REG_R5:
      return "r5";
    case ARM_REG_R6:
      return "r6";
    case ARM_REG_R7:
      return "r7";
    case ARM_REG_R8:
      return "r8";
    case ARM_REG_R9:
      return "r9";
    case ARM_REG_R10:
      return "r10";
    case ARM_REG_R11:
      return "r11";
    case ARM_REG_R12:
      return "r12";
    case ARM_REG_SP:
      return "r13";
    case ARM_REG_LR:
      return "r14";
    case ARM_REG_PC:
      return "r15";
    default:
      LogError("Unknown register: %d", Operand->reg);
      return "(Unknown register)";
    }
  } else if (IsImmediate(Operand)) {
    snprintf(Name, sizeof(Name), "0x%x", (unsigned int)Operand->imm);
    return Name;
  } else if (IsMemory(Operand)) {
    const char *BaseName =
        GetName(&(cs_arm_op){.type = ARM_OP_REG, .reg = Operand->mem.base});

    if (Operand->mem.disp > 0) {
      snprintf(Name, sizeof(Name), "%s + 0x%x", BaseName,
               (unsigned int)Operand->mem.disp);
    } else if (Operand->mem.disp < 0) {
      snprintf(Name, sizeof(Name), "%s - 0x%x", BaseName,
               (unsigned int)-Operand->mem.disp);
    } else {
      snprintf(Name, sizeof(Name), "%s", BaseName);
    }

    return Name;
  }

  return NULL;
}

static const char *GetCondition(cs_arm *Arm) {
  switch (Arm->cc) {
  case ARM_CC_EQ:
    return "cpsr.Z";
  case ARM_CC_NE:
    return "!cpsr.Z";
  case ARM_CC_HS:
    return "cpsr.C";
  case ARM_CC_LO:
    return "!cpsr.C";
  case ARM_CC_MI:
    return "cpsr.N";
  case ARM_CC_PL:
    return "!cpsr.N";
  case ARM_CC_VS:
    return "cpsr.V";
  case ARM_CC_VC:
    return "!cpsr.V";
  case ARM_CC_HI:
    return "(cpsr.C && !cpsr.Z)";
  case ARM_CC_LS:
    return "(!cpsr.C || cpsr.Z)";
  case ARM_CC_GE:
    return "(cpsr.N == cpsr.V)";
  case ARM_CC_LT:
    return "(cpsr.N != cpsr.V)";
  case ARM_CC_GT:
    return "(!cpsr.Z && cpsr.N == cpsr.V)";
  case ARM_CC_LE:
    return "(cpsr.Z || cpsr.N != cpsr.V)";
  case ARM_CC_AL:
  case ARM_CC_INVALID:
    return NULL;
  default:
    return NULL;
  }
}

static int DecompileDataProcessing(cs_insn *Instruction) {
  cs_arm *Arm = &Instruction->detail->arm;

  cs_arm_op *Destination = DestinationOperand(Arm);

  bool TwoOperand = Arm->op_count == 2 && (Instruction->id == ARM_INS_ADD ||
                                           Instruction->id == ARM_INS_SUB);

  cs_arm_op *Left = TwoOperand ? Destination : SourceOperand(Arm, 1);
  cs_arm_op *Right = TwoOperand          ? SourceOperand(Arm, 1)
                     : Arm->op_count > 2 ? SourceOperand(Arm, 2)
                                         : NULL;

  cs_arm_op *ExtraRight = Arm->op_count > 3 ? SourceOperand(Arm, 3) : NULL;

  const char *DestionatName = GetName(Destination);
  const char *LeftName = Left != NULL ? GetName(Left) : NULL;
  const char *RightName = Right != NULL ? GetName(Right) : NULL;
  const char *ExtraRightName = ExtraRight != NULL ? GetName(ExtraRight) : NULL;

  switch (Instruction->id) {
  case ARM_INS_MOV:
    AppendLine("%s = %s;", DestionatName, LeftName);
    break;
  case ARM_INS_ADD:
    AppendLine("%s = %s + %s;", DestionatName, LeftName, RightName);
    break;
  case ARM_INS_SUB:
    AppendLine("%s = %s - %s;", DestionatName, LeftName, RightName);
    break;
  case ARM_INS_ADC:
    AppendLine("%s = %s + %s + cpsr.C;", DestionatName, LeftName, RightName);
    break;
  case ARM_INS_SBC:
    AppendLine("%s = %s - %s - (1 - cpsr.C);", DestionatName, LeftName,
               RightName);
    break;
  case ARM_INS_AND:
    AppendLine("%s = %s & %s;", DestionatName, LeftName, RightName);
    break;
  case ARM_INS_EOR:
    AppendLine("%s = %s ^ %s;", DestionatName, LeftName, RightName);
    break;
  case ARM_INS_ORR:
    AppendLine("%s = %s | %s;", DestionatName, LeftName, RightName);
    break;
  case ARM_INS_BIC:
    AppendLine("%s = %s & ~%s;", DestionatName, LeftName, RightName);
    break;
  case ARM_INS_MVN:
    AppendLine("%s = ~%s;", DestionatName, LeftName);
    break;
  case ARM_INS_RSB:
    AppendLine("%s = %s - %s;", DestionatName, RightName, LeftName);
    break;
  case ARM_INS_RSC:
    AppendLine("%s = %s - %s - (1 - cpsr.C);", DestionatName, RightName,
               LeftName);
    break;
  case ARM_INS_MUL:
    AppendLine("%s = %s * %s;", DestionatName, LeftName, RightName);
    break;
  case ARM_INS_MLA:
    AppendLine("%s = %s * %s + %s;", DestionatName, LeftName, RightName,
               ExtraRightName);
    break;
  case ARM_INS_MLS:
    AppendLine("%s = %s - (%s * %s);", DestionatName, ExtraRightName, LeftName,
               RightName);
    break;
  case ARM_INS_UMULL:
  case ARM_INS_SMULL: {
    const char *RdLo = GetName(SourceOperand(Arm, 0));
    const char *RdHi = GetName(SourceOperand(Arm, 1));
    const char *Rn = GetName(SourceOperand(Arm, 2));
    const char *Rm = GetName(SourceOperand(Arm, 3));

    AppendLine("{");

    if (Instruction->id == ARM_INS_UMULL) {
      AppendLine("uint64_t Result = (uint64_t)%s * (uint64_t)%s;", Rn, Rm);
      AppendLine("%s = (uint32_t)Result;", RdLo);
      AppendLine("%s = (uint32_t)(Result >> 32);", RdHi);
    } else {
      AppendLine("int64_t Result = (int64_t)(int32_t)%s * "
                 "(int64_t)(int32_t)%s;",
                 Rn, Rm);
      AppendLine("%s = (uint32_t)Result;", RdLo);
      AppendLine("%s = (uint32_t)((uint64_t)Result >> 32);", RdHi);
    }

    if (Arm->update_flags) {
      AppendLine("cpsr.N = (Result >> 63) & 1;");
      AppendLine("cpsr.Z = (Result == 0);");
    }

    AppendLine("}");

    break;
  }
  case ARM_INS_UMLAL:
  case ARM_INS_SMLAL: {
    const char *RdLo = GetName(SourceOperand(Arm, 0));
    const char *RdHi = GetName(SourceOperand(Arm, 1));
    const char *Rn = GetName(SourceOperand(Arm, 2));
    const char *Rm = GetName(SourceOperand(Arm, 3));

    AppendLine("{");

    if (Instruction->id == ARM_INS_UMLAL) {
      AppendLine("uint64_t Result = ((uint64_t)%s << 32) | %s;", RdHi, RdLo);
      AppendLine("Result += (uint64_t)%s * (uint64_t)%s;", Rn, Rm);
      AppendLine("%s = (uint32_t)Result;", RdLo);
      AppendLine("%s = (uint32_t)(Result >> 32);", RdHi);
    } else {
      AppendLine("int64_t Result = (int64_t)(((uint64_t)%s << 32) | %s);", RdHi,
                 RdLo);
      AppendLine("Result += (int64_t)(int32_t)%s * "
                 "(int64_t)(int32_t)%s;",
                 Rn, Rm);
      AppendLine("%s = (uint32_t)Result;", RdLo);
      AppendLine("%s = (uint32_t)((uint64_t)Result >> 32);", RdHi);
    }

    if (Arm->update_flags) {
      AppendLine("cpsr.N = (Result >> 63) & 1;");
      AppendLine("cpsr.Z = (Result == 0);");
    }

    AppendLine("}");

    break;
  }
  case ARM_INS_LSL:
    AppendLine("%s = %s << %s;", DestionatName, LeftName, RightName);
    break;
  case ARM_INS_LSR:
    AppendLine("%s = %s >> %s;", DestionatName, LeftName, RightName);
    break;
  case ARM_INS_ASR:
    AppendLine("%s = (int32_t)%s >> %s;", DestionatName, LeftName, RightName);
    break;
  case ARM_INS_ROR:
    AppendLine("%s = (%s >> (%s & 31)) | (%s << ((32 - (%s & 31)) & 31));",
               DestionatName, LeftName, RightName, LeftName, RightName);
    break;
  case ARM_INS_RRX:
    AppendLine("%s = (cpsr.C << 31) | (%s >> 1);", DestionatName, LeftName);
    break;
  case ARM_INS_CMP:
    AppendLine("UpdateFlags(Context, %s - %s);", LeftName, RightName);
    break;
  case ARM_INS_CMN:
    AppendLine("UpdateFlags(Context, %s + %s);", LeftName, RightName);
    break;
  case ARM_INS_TST:
    AppendLine("UpdateFlags(Context, %s & %s);", LeftName, RightName);
    break;
  case ARM_INS_TEQ:
    AppendLine("UpdateFlags(Context, %s ^ %s);", LeftName, RightName);
    break;
  }

  switch (Instruction->id) {
  case ARM_INS_CMP:
  case ARM_INS_CMN:
  case ARM_INS_TST:
  case ARM_INS_TEQ:
  case ARM_INS_UMULL:
  case ARM_INS_SMULL:
  case ARM_INS_UMLAL:
  case ARM_INS_SMLAL:
    break;
  default:
    if (Arm->update_flags) {
      AppendLine("UpdateFlags(Context, %s);", DestionatName);
    }
  }

  return YapuOk;
}

static int DecompileBranching(cs_insn *Instruction) {
  cs_arm *Arm = &Instruction->detail->arm;

  cs_arm_op *Target = DestinationOperand(Arm);

  const char *TargetName = GetName(Target);

  switch (Instruction->id) {
  case ARM_INS_BL:
  case ARM_INS_BLX:
    AppendLine("r14 = r15 - %d;", ThumbMode ? 2 : 4);
    __attribute__((fallthrough));
  case ARM_INS_B:
  case ARM_INS_BX:
    switch (Instruction->id) {
    case ARM_INS_BX:
    case ARM_INS_BLX:
      AppendLine("ThumbMode = (%s & 1u) != 0;", TargetName);
      break;
    }
    AppendLine("r15 = %s;", TargetName);
    break;
  }

  return YapuOk;
}

static int DecompileLoadStore(cs_insn *Instruction) {
  cs_arm *Arm = &Instruction->detail->arm;

  switch (Instruction->id) {
  case ARM_INS_PUSH: {
    unsigned int Count = Arm->op_count;

    AppendLine("{");
    AppendLine("uint32_t Address = r13 - (%u * 4);", Count);

    for (unsigned int i = 0; i < Count; i++) {
      const char *Register = GetName(SourceOperand(Arm, i));
      AppendLine("MemoryWrite32(Context, Address + (%u * 4), %s);", i,
                 Register);
    }

    AppendLine("r13 = Address;");
    AppendLine("}");
    break;
  }
  case ARM_INS_POP: {
    unsigned int Count = Arm->op_count;

    AppendLine("{ uint32_t Address = r13;");

    for (unsigned int i = 0; i < Count; i++) {
      const char *Register = GetName(SourceOperand(Arm, i));
      AppendLine("%s = MemoryRead32(Context, Address + (%u * 4));", Register,
                 i);
    }

    AppendLine("r13 = Address + (%u * 4);", Count);
    AppendLine("}");
    break;
  }
  case ARM_INS_LDR:
  case ARM_INS_LDRB:
  case ARM_INS_LDRH:
  case ARM_INS_LDRSB:
  case ARM_INS_LDRSH:
  case ARM_INS_STR:
  case ARM_INS_STRB:
  case ARM_INS_STRH: {
    cs_arm_op *Register = SourceOperand(Arm, 0);
    cs_arm_op *Memory = SourceOperand(Arm, 1);

    const char *RegisterName = GetName(Register);
    const char *BaseName =
        GetName(&(cs_arm_op){.type = ARM_OP_REG, .reg = Memory->mem.base});

    char Offset[64];
    char Address[128];
    char Writeback[128];

    if (Arm->post_index) {
      cs_arm_op *PostIndex = SourceOperand(Arm, 2);

      if (IsImmediate(PostIndex)) {
        snprintf(Offset, sizeof(Offset), "0x%x",
                 (unsigned int)(PostIndex->imm < 0 ? -PostIndex->imm
                                                   : PostIndex->imm));
      } else if (IsRegister(PostIndex)) {
        snprintf(Offset, sizeof(Offset), "%s", GetName(PostIndex));
      } else {
        LogError("Unsupported post-index operand");
        return YapuError;
      }

      snprintf(Address, sizeof(Address), "%s", BaseName);

      snprintf(Writeback, sizeof(Writeback), "%s %s %s", BaseName,
               PostIndex->subtracted ? "-" : "+", Offset);
    } else {
      if (Memory->mem.index != ARM_REG_INVALID) {
        snprintf(Offset, sizeof(Offset), "%s",
                 cs_reg_name(Handle, Memory->mem.index));
      } else {
        snprintf(Offset, sizeof(Offset), "0x%x",
                 (unsigned int)(Memory->mem.disp < 0 ? -Memory->mem.disp
                                                     : Memory->mem.disp));
      }

      if (Memory->mem.disp != 0 || Memory->mem.index != ARM_REG_INVALID) {
        snprintf(Address, sizeof(Address), "%s %s %s", BaseName,
                 Memory->subtracted || Memory->mem.disp < 0 ? "-" : "+",
                 Offset);
      } else {
        snprintf(Address, sizeof(Address), "%s", BaseName);
      }

      snprintf(Writeback, sizeof(Writeback), "%s", Address);
    }

    AppendLine("{");
    AppendLine("uint32_t Address = %s;", Address);

    switch (Instruction->id) {
    case ARM_INS_LDR:
      AppendLine("%s = MemoryRead32(Context, Address);", RegisterName);
      break;
    case ARM_INS_LDRB:
      AppendLine("%s = MemoryRead8(Context, Address);", RegisterName);
      break;
    case ARM_INS_LDRH:
      AppendLine("%s = MemoryRead16(Context, Address);", RegisterName);
      break;
    case ARM_INS_LDRSB:
      AppendLine("%s = (int32_t)(int8_t)MemoryRead8(Context, Address);",
                 RegisterName);
      break;
    case ARM_INS_LDRSH:
      AppendLine("%s = (int32_t)(int16_t)MemoryRead16(Context, Address);",
                 RegisterName);
      break;
    case ARM_INS_STR:
      AppendLine("MemoryWrite32(Context, Address, %s);", RegisterName);
      break;
    case ARM_INS_STRB:
      AppendLine("MemoryWrite8(Context, Address, %s);", RegisterName);
      break;
    case ARM_INS_STRH:
      AppendLine("MemoryWrite16(Context, Address, %s);", RegisterName);
      break;
    }

    if (Arm->writeback) {
      AppendLine("%s = %s;", BaseName, Writeback);
    }

    AppendLine("}");
    break;
  }
  }

  return YapuOk;
}

static int DecompileSystem(cs_insn *Instruction) {
  cs_arm *Arm = &Instruction->detail->arm;

  cs_arm_op *Source = Operand(Arm, 0);

  const char *ImmediateName = GetName(Source);

  switch (Instruction->id) {
  case ARM_INS_SVC:
    AppendLine("Svc(Context, %s);", ImmediateName);
    break;
  }

  return YapuOk;
}

int DecompilerInitialize(cs_mode Mode) {
  if (Mode == CS_MODE_THUMB) {
    ThumbMode = true;
  }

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

  LogInfo("0x%08X: %s %s", (uint32_t)Instruction->address,
          Instruction->mnemonic, Instruction->op_str);

  *InstructionSize = Instruction->size;

  int Status = YapuError;

  cs_arm *Arm = &Instruction->detail->arm;

  AppendLine("case 0x%x:", Instruction->address);

  AppendLine("// 0x%08X: %s %s", (uint32_t)Instruction->address,
             Instruction->mnemonic, Instruction->op_str);

  const char *ConditionName = GetCondition(Arm);

  if (ConditionName) {
    AppendLine("if (%s) {", ConditionName);
  }

  switch (Instruction->id) {
  case ARM_INS_B:
  case ARM_INS_BL:
  case ARM_INS_BX:
  case ARM_INS_BLX:
    Status = DecompileBranching(Instruction);
    break;
  case ARM_INS_MOV:
  case ARM_INS_MOVS:
  case ARM_INS_ADD:
  case ARM_INS_SUB:
  case ARM_INS_ADC:
  case ARM_INS_SBC:
  case ARM_INS_AND:
  case ARM_INS_EOR:
  case ARM_INS_ORR:
  case ARM_INS_BIC:
  case ARM_INS_MVN:
  case ARM_INS_RSB:
  case ARM_INS_RSC:
  case ARM_INS_MUL:
  case ARM_INS_MLA:
  case ARM_INS_MLS:
  case ARM_INS_UMULL:
  case ARM_INS_SMULL:
  case ARM_INS_UMLAL:
  case ARM_INS_SMLAL:
  case ARM_INS_LSL:
  case ARM_INS_LSR:
  case ARM_INS_ASR:
  case ARM_INS_ROR:
  case ARM_INS_RRX:
  case ARM_INS_CMP:
  case ARM_INS_CMN:
  case ARM_INS_TST:
  case ARM_INS_TEQ:
    Status = DecompileDataProcessing(Instruction);
    break;
  case ARM_INS_PUSH:
  case ARM_INS_POP:
  case ARM_INS_LDR:
  case ARM_INS_LDRB:
  case ARM_INS_LDRH:
  case ARM_INS_LDRSB:
  case ARM_INS_LDRSH:
  case ARM_INS_STR:
  case ARM_INS_STRB:
  case ARM_INS_STRH:
    Status = DecompileLoadStore(Instruction);
    break;
  case ARM_INS_SVC:
    Status = DecompileSystem(Instruction);
    break;
  default:
    LogError("Unsupported instruction");
    cs_free(Instruction, Count);
    return YapuError;
  }

  AppendLine("break;");

  if (ConditionName) {
    AppendLine("}");
  }

  cs_free(Instruction, Count);
  return Status;
}
