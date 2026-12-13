void _start(void) {
  const char Message[] = "Meow\n";

  asm volatile("mov r0, #1\n"
               "mov r1, %0\n"
               "mov r2, %1\n"
               "mov r7, #4\n"
               "svc #0\n"

               "mov r0, #0\n"
               "mov r7, #1\n"
               "svc #0\n"
               :
               : "r"(Message), "r"(sizeof(Message) - 1)
               : "r0", "r1", "r2", "r7", "memory", "cc");

  __builtin_unreachable();
}
