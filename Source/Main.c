#include "Yapu.h"
#include <stdio.h>
#include <string.h>

FILE *TargetFile;

int AppendLine(const char *Format, ...);

int main(int Argc, char *Argv[]) {
  char *FilePath = NULL;

  for (int Idx = 1; Idx < Argc; Idx++) {
    char *Argument = Argv[Idx];

    if (strcmp(Argument, "-File") == 0 || strcmp(Argument, "-FilePath") == 0) {
      if (Idx + 1 >= Argc) {
        LogFatal("Missing executable path argument");
        return 1;
      }

      Idx++;
      FilePath = Argv[Idx];
    }
  }

  if (FilePath == NULL) {
    LogFatal("No executable file");
    return 1;
  }

  size_t FileSize;
  const char *ExecutableFile = Fopen(FilePath, "rb", &FileSize);

  TargetFile = fopen("a.out.c", "w");

  AppendLine("#include \"Runtime.h\"");

  // can you implement ConextType and GetContext

  AppendLine("int FetchDecodeExecuteStore(ContextType *Context) {");
  AppendLine("switch (r15) {");

  DecompileElfFile(ExecutableFile, FileSize);

  AppendLine("default:");
  AppendLine("return 1;");
  AppendLine("}");
  AppendLine("}");

  free(ExecutableFile);

  return 0;
}
