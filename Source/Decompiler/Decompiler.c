#include "Yapu.h"
#include <capstone/arm.h>
#include <capstone/capstone.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <sys/types.h>

int Indent = 0;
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
  bool IsCase = strncmp(Format, "case ", 5) == 0;

  const char *Search = Format;
  int NewIndent = Indent;

  while (*Search) {
    if (*Search == '{') {
      NewIndent++;
    } else if (*Search == '}') {
      NewIndent--;
    }
    Search++;
  }

  if (Indent > NewIndent) {
    Indent = NewIndent;
  }

  int PrintIndent = Indent - (IsCase ? 1 : 0);

  if (PrintIndent < 0) {
    PrintIndent = 0;
  }

  const char *NewFormat = Malloc(strlen(Format) + 1 + (PrintIndent * 2));
  memset((char *)NewFormat, ' ', PrintIndent * 2);
  memcpy((char *)NewFormat + (PrintIndent * 2), Format, strlen(Format) + 1);

  va_list Args;
  va_start(Args, Format);
  vfprintf(TargetFile, NewFormat, Args);
  fprintf(TargetFile, "\n");
  va_end(Args);

  free((void *)NewFormat);
  Indent = NewIndent;

  return YapuOk;
}

static char *GetName(cs_arm_op *Operand);
static char *GetBaseName(cs_arm_op *Operand) {
  char BaseName[64];

  if (Operand->mem.base == ARM_REG_PC) {
    snprintf(BaseName, sizeof(BaseName), "(r15 + %u)", ThumbMode ? 4u : 8u);
  } else {
    cs_arm_op Base = {.type = ARM_OP_REG, .reg = Operand->mem.base};
    char *RegisterName = GetName(&Base);

    memcpy(BaseName, RegisterName, strlen(RegisterName) + 1);

    free(RegisterName);
  }

  return strdup(BaseName);
}

static char *GetName(cs_arm_op *Operand) {
  char Name[64];

  if (Operand == NULL) {
    return strdup("?");
  }

  if (IsRegister(Operand)) {
    char *RegisterName = NULL;

    switch (Operand->reg) {
    case ARM_REG_R0:
      RegisterName = "r0";
      break;
    case ARM_REG_R1:
      RegisterName = "r1";
      break;
    case ARM_REG_R2:
      RegisterName = "r2";
      break;
    case ARM_REG_R3:
      RegisterName = "r3";
      break;
    case ARM_REG_R4:
      RegisterName = "r4";
      break;
    case ARM_REG_R5:
      RegisterName = "r5";
      break;
    case ARM_REG_R6:
      RegisterName = "r6";
      break;
    case ARM_REG_R7:
      RegisterName = "r7";
      break;
    case ARM_REG_R8:
      RegisterName = "r8";
      break;
    case ARM_REG_R9:
      RegisterName = "r9";
      break;
    case ARM_REG_R10:
      RegisterName = "r10";
      break;
    case ARM_REG_R11:
      RegisterName = "r11";
      break;
    case ARM_REG_R12:
      RegisterName = "r12";
      break;
    case ARM_REG_SP:
      RegisterName = "r13";
      break;
    case ARM_REG_LR:
      RegisterName = "r14";
      break;
    case ARM_REG_PC:
      RegisterName = "r15";
      break;
    case ARM_REG_CPSR:
      RegisterName = "cpsr";
      break;
    case ARM_REG_SPSR:
      RegisterName = "spsr";
      break;
    case ARM_REG_APSR:
      RegisterName = "apsr";
      break;
    default:
      LogFatal("Unknown register: %d", Operand->reg);
      return strdup("r?");
    }

    switch (Operand->shift.type) {
    case ARM_SFT_INVALID:
      return strdup(RegisterName);
    case ARM_SFT_ASR:
      snprintf(Name, sizeof(Name), "((int32_t)%s >> %u)", RegisterName,
               Operand->shift.value);
      break;
    case ARM_SFT_LSL:
      snprintf(Name, sizeof(Name), "(%s << %u)", RegisterName,
               Operand->shift.value);
      break;
    case ARM_SFT_LSR:
      snprintf(Name, sizeof(Name), "(%s >> %u)", RegisterName,
               Operand->shift.value);
      break;
    case ARM_SFT_ROR:
      snprintf(Name, sizeof(Name), "((%s >> %u) | (%s << (32 - %u)))",
               RegisterName, Operand->shift.value, RegisterName,
               Operand->shift.value);
      break;
    case ARM_SFT_RRX:
      snprintf(Name, sizeof(Name), "((cpsr.C << 31) | (%s >> 1))",
               RegisterName);
      break;
    default:
      return strdup(RegisterName);
    }

    return strdup(Name);
  }

  if (IsImmediate(Operand)) {
    snprintf(Name, sizeof(Name), "0x%x", (unsigned int)Operand->imm);
    return strdup(Name);
  }

  if (IsMemory(Operand)) {
    char *BaseName = GetBaseName(Operand);

    if (Operand->mem.disp > 0) {
      snprintf(Name, sizeof(Name), "%s + 0x%x", BaseName,
               (unsigned int)Operand->mem.disp);
    } else if (Operand->mem.disp < 0) {
      snprintf(Name, sizeof(Name), "%s - 0x%x", BaseName,
               (unsigned int)-Operand->mem.disp);
    } else {
      snprintf(Name, sizeof(Name), "%s", BaseName);
    }

    free(BaseName);

    return strdup(Name);
  }

  return strdup("?");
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

  bool TwoOperand = Arm->op_count == 2 && (Instruction->id == ARM_INS_ADD ||
                                           Instruction->id == ARM_INS_SUB);
  bool IsCompare =
      Instruction->id == ARM_INS_CMP || Instruction->id == ARM_INS_CMN ||
      Instruction->id == ARM_INS_TST || Instruction->id == ARM_INS_TEQ;

  cs_arm_op *Destination = IsCompare ? NULL : DestinationOperand(Arm);
  cs_arm_op *Left =
      TwoOperand ? Destination : SourceOperand(Arm, IsCompare ? 0 : 1);
  cs_arm_op *Right = SourceOperand(Arm, IsCompare ? 1 : (TwoOperand ? 1 : 2));
  cs_arm_op *ExtraRight = Arm->op_count > 3 ? SourceOperand(Arm, 3) : NULL;

  char *DestinationName = GetName(Destination);
  char *LeftName = GetName(Left);
  char *RightName = GetName(Right);
  char *ExtraRightName = GetName(ExtraRight);

  switch (Instruction->id) {
  case ARM_INS_MOV:
  case ARM_INS_MOVS:
    AppendLine("%s = %s;", DestinationName, LeftName);
    break;
  case ARM_INS_ADD:
    AppendLine("%s = %s + %s;", DestinationName, LeftName, RightName);
    break;
  case ARM_INS_SUB:
    AppendLine("%s = %s - %s;", DestinationName, LeftName, RightName);
    break;
  case ARM_INS_ADC:
    AppendLine("%s = %s + %s + cpsr.C;", DestinationName, LeftName, RightName);
    break;
  case ARM_INS_SBC:
    AppendLine("%s = %s - %s - (1 - cpsr.C);", DestinationName, LeftName,
               RightName);
    break;
  case ARM_INS_AND:
    AppendLine("%s = %s & %s;", DestinationName, LeftName, RightName);
    break;
  case ARM_INS_EOR:
    AppendLine("%s = %s ^ %s;", DestinationName, LeftName, RightName);
    break;
  case ARM_INS_ORR:
    AppendLine("%s = %s | %s;", DestinationName, LeftName, RightName);
    break;
  case ARM_INS_BIC:
    AppendLine("%s = %s & ~%s;", DestinationName, LeftName, RightName);
    break;
  case ARM_INS_MVN:
    AppendLine("%s = ~%s;", DestinationName, LeftName);
    break;
  case ARM_INS_RSB:
    AppendLine("%s = %s - %s;", DestinationName, RightName, LeftName);
    break;
  case ARM_INS_RSC:
    AppendLine("%s = %s - %s - (1 - cpsr.C);", DestinationName, RightName,
               LeftName);
    break;
  case ARM_INS_MUL:
    AppendLine("%s = %s * %s;", DestinationName, LeftName, RightName);
    break;
  case ARM_INS_MLA:
    AppendLine("%s = %s * %s + %s;", DestinationName, LeftName, RightName,
               ExtraRightName);
    break;
  case ARM_INS_MLS:
    AppendLine("%s = %s - (%s * %s);", DestinationName, ExtraRightName,
               LeftName, RightName);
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
    char *RdLo = GetName(SourceOperand(Arm, 0));
    char *RdHi = GetName(SourceOperand(Arm, 1));
    char *Rn = GetName(SourceOperand(Arm, 2));
    char *Rm = GetName(SourceOperand(Arm, 3));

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

    free(RdLo);
    free(RdHi);
    free(Rn);
    free(Rm);

    break;
  }
  case ARM_INS_LSL:
  case ARM_INS_LSR:
  case ARM_INS_ASR:
  case ARM_INS_ROR:
  case ARM_INS_RRX:
    if (strcmp(RightName, "?") == 0) {
      AppendLine("%s = %s;", DestinationName, LeftName);
      break;
    }

    switch (Instruction->id) {
    case ARM_INS_LSL:
      AppendLine("%s = %s << %s;", DestinationName, LeftName, RightName);
      break;
    case ARM_INS_LSR:
      AppendLine("%s = %s >> %s;", DestinationName, LeftName, RightName);
      break;
    case ARM_INS_ASR:
      AppendLine("%s = (int32_t)%s >> %s;", DestinationName, LeftName,
                 RightName);
      break;
    case ARM_INS_ROR:
      AppendLine("%s = (%s >> (%s & 31)) | (%s << ((32 - (%s & 31)) & 31));",
                 DestinationName, LeftName, RightName, LeftName, RightName);
      break;
    case ARM_INS_RRX:
      AppendLine("%s = (cpsr.C << 31) | (%s >> 1);", DestinationName, LeftName);
      break;
    }
    break;
  case ARM_INS_CMP:
    AppendLine("{");
    AppendLine("uint32_t Result = %s - %s;", LeftName, RightName);
    AppendLine("UpdateArithmeticFlags(Context, %s, %s, Result, true, 1);",
               LeftName, RightName);
    AppendLine("}");
    break;

  case ARM_INS_CMN:
    AppendLine("{");
    AppendLine("uint32_t Result = %s + %s;");
    AppendLine("UpdateArithmeticFlags(Context, %s, %s, Result, false, 1);",
               LeftName, RightName);
    AppendLine("}");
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
      switch (Instruction->id) {
      case ARM_INS_ADD:
      case ARM_INS_ADC:
      case ARM_INS_SUB:
      case ARM_INS_SBC:
      case ARM_INS_RSB:
      case ARM_INS_RSC:
        AppendLine("{");
        AppendLine("uint32_t CarryIn = cpsr.C;");
        AppendLine("uint32_t Result = %s;", DestinationName);

        switch (Instruction->id) {
        case ARM_INS_ADD:
          AppendLine(
              "UpdateArithmeticFlags(Context, %s, %s, Result, false, 1);",
              LeftName, RightName);
          break;
        case ARM_INS_ADC:
          AppendLine("UpdateArithmeticFlags(Context, %s, %s, Result, false, "
                     "CarryIn);",
                     LeftName, RightName);
          break;
        case ARM_INS_SUB:
          AppendLine("UpdateArithmeticFlags(Context, %s, %s, Result, true, 1);",
                     LeftName, RightName);
          break;
        case ARM_INS_SBC:
          AppendLine("UpdateArithmeticFlags(Context, %s, %s, Result, true, "
                     "CarryIn);",
                     LeftName, RightName);
          break;
        case ARM_INS_RSB:
          AppendLine("UpdateArithmeticFlags(Context, %s, %s, Result, true, 1);",
                     RightName, LeftName);
          break;
        case ARM_INS_RSC:
          AppendLine("UpdateArithmeticFlags(Context, %s, %s, Result, true, "
                     "CarryIn);",
                     RightName, LeftName);
          break;
        }

        AppendLine("}");
        break;
      case ARM_INS_MUL:
      case ARM_INS_MLA:
      case ARM_INS_MLS:
        AppendLine("UpdateFlags(Context, %s);", DestinationName);
        break;
      case ARM_INS_MOV:
      case ARM_INS_MOVS:
      case ARM_INS_AND:
      case ARM_INS_EOR:
      case ARM_INS_ORR:
      case ARM_INS_BIC:
      case ARM_INS_MVN:
      case ARM_INS_LSL:
      case ARM_INS_LSR:
      case ARM_INS_ASR:
      case ARM_INS_ROR:
      case ARM_INS_RRX:
        AppendLine("UpdateFlags(Context, %s);", DestinationName);
        break;
      default:
        break;
      }
    }
    break;
  }

  free(DestinationName);
  free(LeftName);
  free(RightName);
  free(ExtraRightName);

  return YapuOk;
}

static int DecompileBranching(cs_insn *Instruction) {
  cs_arm *Arm = &Instruction->detail->arm;

  cs_arm_op *Target = DestinationOperand(Arm);

  char *TargetName = GetName(Target);

  AppendLine("Jumped = true;");

  switch (Instruction->id) {
  case ARM_INS_BL:
  case ARM_INS_BLX:
    AppendLine("r14 = (r15 + 4) | (thumb ? 1u : 0u);");
    __attribute__((fallthrough));
  case ARM_INS_B:
  case ARM_INS_BX:
    if (Instruction->id == ARM_INS_BX) {
      AppendLine("thumb = (%s & 1u) != 0;", TargetName);
      AppendLine("r15 = %s & ~1u;", TargetName);
    } else {
      AppendLine("r15 = %s;", TargetName);
    }
    break;
  }

  free(TargetName);
  return YapuOk;
}

static int DecompileLoad(cs_insn *Instruction) {
  cs_arm *Arm = &Instruction->detail->arm;

  switch (Instruction->id) {
  case ARM_INS_POP: {
    int Count = Arm->op_count;

    AppendLine("{");
    AppendLine("uint32_t Address = r13;");

    for (int Idx = 0; Idx < Count; Idx++) {
      cs_arm_op *Register = SourceOperand(Arm, Idx);
      char *RegisterName = GetName(Register);

      if (Register->reg == ARM_REG_PC) {
        AppendLine("Jumped = true;");
        AppendLine(
            "uint32_t Target = MemoryRead32(Context, Address + (%u * 4));",
            Idx);
        AppendLine("thumb = (Target & 1u) != 0;");
        AppendLine("r15 = Target & ~1u;");
      } else {
        AppendLine("%s = MemoryRead32(Context, Address + (%u * 4));",
                   RegisterName, Idx);
      }

      free(RegisterName);
    }

    AppendLine("r13 = Address + (%u * 4);", Count);
    AppendLine("}");
    break;
  }
  case ARM_INS_LDM:
  case ARM_INS_LDMDA:
  case ARM_INS_LDMDB:
  case ARM_INS_LDMIB: {
    int Count = Arm->op_count - 1;

    cs_arm_op *Memory = SourceOperand(Arm, 0);
    char *MemoryName = GetName(Memory);

    AppendLine("{");
    AppendLine("uint32_t Address = %s;", MemoryName);

    switch (Instruction->id) {
    case ARM_INS_LDMIB:
      AppendLine("Address += 4;");
      break;
    case ARM_INS_LDMDA:
      AppendLine("Address -= (%u - 1) * 4;", Count);
      break;
    case ARM_INS_LDMDB:
      AppendLine("Address -= %u * 4;", Count);
      break;
    }

    for (int Idx = 1; Idx <= Count; Idx++) {
      cs_arm_op *Register = SourceOperand(Arm, Idx);
      char *RegisterName = GetName(Register);

      if (Register->reg == ARM_REG_PC) {
        AppendLine("Jumped = true;");
        AppendLine("uint32_t Target = MemoryRead32(Context, Address);");
        AppendLine("thumb = (Target & 1u) != 0;");
        AppendLine("r15 = Target & ~1u;");
      } else {
        AppendLine("%s = MemoryRead32(Context, Address);", RegisterName);
      }

      AppendLine("Address += 4;");

      free(RegisterName);
    }

    if (Arm->writeback) {
      switch (Instruction->id) {
      case ARM_INS_LDMDA:
      case ARM_INS_LDMDB:
        AppendLine("%s -= %d * 4;", MemoryName, Count);
        break;
      default:
        AppendLine("%s += %d * 4;", MemoryName, Count);
        break;
      }
    }

    AppendLine("}");

    free(MemoryName);
    break;
  }
  case ARM_INS_LDR:
  case ARM_INS_LDRB:
  case ARM_INS_LDRH:
  case ARM_INS_LDRD:
  case ARM_INS_LDRSB:
  case ARM_INS_LDRSH:
    cs_arm_op *Register = SourceOperand(Arm, 0);
    cs_arm_op *Register2 = Arm->op_count > 2 ? SourceOperand(Arm, 1) : NULL;
    cs_arm_op *Memory =
        Register2 ? SourceOperand(Arm, 2) : SourceOperand(Arm, 1);

    char *RegisterName = GetName(Register);
    char *Register2Name = Register2 ? GetName(Register) : NULL;
    char *MemoryName = GetName(Memory);

    AppendLine("{");
    AppendLine("uint32_t Address = %s;", MemoryName);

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
    case ARM_INS_LDRD:
      AppendLine("%s = MemoryRead32(Context, Address);", RegisterName);
      AppendLine("%s = MemoryRead32(Context, Address + 4);", Register2Name);
      break;
    case ARM_INS_LDRSB:
      AppendLine("%s = (int32_t)(int8_t)MemoryRead8(Context, Address);",
                 RegisterName);
      break;
    case ARM_INS_LDRSH:
      AppendLine("%s = (int32_t)(int16_t)MemoryRead16(Context, Address);",
                 RegisterName);
      break;
    }

    if (Arm->writeback) {
      char *BaseName = GetBaseName(Memory);
      AppendLine("%s = Address;", BaseName);

      free(BaseName);
    }

    AppendLine("}");

    free(RegisterName);
    if (Register2Name) {
      free(Register2Name);
    }

    free(MemoryName);
    break;
  }

  return YapuOk;
}

static int DecompileStore(cs_insn *Instruction) {
  cs_arm *Arm = &Instruction->detail->arm;

  switch (Instruction->id) {
  case ARM_INS_PUSH: {
    int Count = Arm->op_count;

    AppendLine("{");
    AppendLine("uint32_t Address = r13 - (%u * 4);", Count);

    for (int Idx = 0; Idx < Count; Idx++) {
      char *Register = GetName(SourceOperand(Arm, Idx));

      AppendLine("MemoryWrite32(Context, Address + (%u * 4), %s);", Idx,
                 Register);

      free(Register);
    }

    AppendLine("r13 = Address;");
    AppendLine("}");
    break;
  }
  case ARM_INS_STM:
  case ARM_INS_STMDA:
  case ARM_INS_STMDB:
  case ARM_INS_STMIB: {
    int Count = Arm->op_count - 1;

    cs_arm_op *Memory = SourceOperand(Arm, 0);
    char *MemoryName = GetName(Memory);

    AppendLine("{");
    AppendLine("uint32_t Address = %s;", MemoryName);

    switch (Instruction->id) {
    case ARM_INS_STMIB:
      AppendLine("Address += 4;");
      break;
    case ARM_INS_STMDA:
      AppendLine("Address -= (%u - 1) * 4;", Count);
      break;
    case ARM_INS_STMDB:
      AppendLine("Address -= %u * 4;", Count);
      break;
    }

    for (int Idx = 1; Idx <= Count; Idx++) {
      cs_arm_op *Register = SourceOperand(Arm, Idx);
      char *RegisterName = GetName(Register);

      AppendLine("MemoryWrite32(Context, Address, %s);", RegisterName);
      AppendLine("Address += 4;");

      free(RegisterName);
    }

    if (Arm->writeback) {
      switch (Instruction->id) {
      case ARM_INS_STMDA:
      case ARM_INS_STMDB:
        AppendLine("%s -= %d * 4;", MemoryName, Count);
        break;
      default:
        AppendLine("%s += %d * 4;", MemoryName, Count);
        break;
      }
    }

    AppendLine("}");

    free(MemoryName);
    break;
  }
  case ARM_INS_STR:
  case ARM_INS_STRB:
  case ARM_INS_STRH:
  case ARM_INS_STRD:
    cs_arm_op *Register = SourceOperand(Arm, 0);
    cs_arm_op *Register2 = Arm->op_count > 2 ? SourceOperand(Arm, 1) : NULL;
    cs_arm_op *Memory =
        Register2 ? SourceOperand(Arm, 2) : SourceOperand(Arm, 1);

    char *RegisterName = GetName(Register);
    char *Register2Name = Register2 ? GetName(Register2) : NULL;
    char *MemoryName = GetName(Memory);

    AppendLine("{");
    AppendLine("uint32_t Address = %s;", MemoryName);

    switch (Instruction->id) {
    case ARM_INS_STR:
      AppendLine("MemoryWrite32(Context, Address, %s);", RegisterName);
      break;
    case ARM_INS_STRB:
      AppendLine("MemoryWrite8(Context, Address, %s);", RegisterName);
      break;
    case ARM_INS_STRH:
      AppendLine("MemoryWrite16(Context, Address, %s);", RegisterName);
      break;
    case ARM_INS_STRD:
      AppendLine("MemoryWrite32(Context, Address, %s);", RegisterName);
      AppendLine("MemoryWrite32(Context, Address + 4, %s);", Register2Name);
      break;
    }

    if (Arm->writeback) {
      char *BaseName = GetBaseName(Memory);
      AppendLine("%s = Address;", BaseName);

      free(BaseName);
    }

    AppendLine("}");

    free(RegisterName);
    if (Register2Name) {
      free(Register2Name);
    }

    free(MemoryName);
    break;
  }

  return YapuOk;
}

static int DecompileSystem(cs_insn *Instruction) {
  cs_arm *Arm = &Instruction->detail->arm;

  cs_arm_op *Source = Operand(Arm, 0);

  char *ImmediateName = GetName(Source);

  switch (Instruction->id) {
  case ARM_INS_SVC:
    AppendLine("return Svc(Context, %s);", ImmediateName);
    break;
  }

  free(ImmediateName);

  return YapuOk;
}

static int DecompilePsr(cs_insn *Instruction) {
  cs_arm *Arm = &Instruction->detail->arm;

  switch (Instruction->id) {
  case ARM_INS_MRS: {
    cs_arm_op *Destination = DestinationOperand(Arm);
    cs_arm_op *Psr = SourceOperand(Arm, 1);

    char *DestinationName = GetName(Destination);
    char *PsrName = GetName(Psr);

    AppendLine("%s = *(uint32_t *)&%s;", DestinationName, PsrName);

    free(DestinationName);
    free(PsrName);
    break;
  }
  case ARM_INS_MSR: {
    cs_arm_op *Psr = DestinationOperand(Arm);
    cs_arm_op *Source = SourceOperand(Arm, 1);

    char *SourceName = GetName(Source);
    char *PsrName = GetName(Psr);

    AppendLine("*(uint32_t *)&%s = %s;", PsrName, SourceName);

    free(SourceName);
    free(PsrName);
    break;
  }
  }

  return YapuOk;
}

int DecompilerInitialize(cs_mode Mode) {
  if (Mode & CS_MODE_THUMB) {
    ThumbMode = true;
  } else {
    ThumbMode = false;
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

  uint32_t Opcode = 0;

  for (int Idx = 0; Idx < Instruction->size && Idx < 4; Idx++) {
    Opcode |= (uint32_t)Code[Idx] << (Idx * 8);
  }

  AppendLine("// 0x%08X: %s %s (0x%0.*X)", (uint32_t)Instruction->address,
             Instruction->mnemonic, Instruction->op_str, Instruction->size,
             Opcode);

  AppendLine("if (MemoryRead32(Context, 0x%08X) != 0x%0.*X) {",
             Instruction->address, Instruction->size, Opcode);
  AppendLine("return -2;");
  AppendLine("}");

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
  case ARM_INS_LDM:
  case ARM_INS_LDMDA:
  case ARM_INS_LDMDB:
  case ARM_INS_LDMIB:
  case ARM_INS_LDR:
  case ARM_INS_LDRB:
  case ARM_INS_LDRH:
  case ARM_INS_LDRD:
  case ARM_INS_LDRSB:
  case ARM_INS_LDRSH:
  case ARM_INS_POP:
    Status = DecompileLoad(Instruction);
    break;
  case ARM_INS_STM:
  case ARM_INS_STMDA:
  case ARM_INS_STMDB:
  case ARM_INS_STMIB:
  case ARM_INS_STR:
  case ARM_INS_STRB:
  case ARM_INS_STRH:
  case ARM_INS_STRD:
  case ARM_INS_PUSH:
    Status = DecompileStore(Instruction);
    break;
  case ARM_INS_MRS:
  case ARM_INS_MSR:
    Status = DecompilePsr(Instruction);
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
