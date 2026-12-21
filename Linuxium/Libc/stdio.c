#include <Drivers/Uart.h>
#include <stdio.h>

int putchar(int Character) {
  UartWriteCharacter(Character);
  return 0;
}

int puts(const char *String) {
  while (*String != 0) {
    UartWriteCharacter(*String);
    String++;
  }
}

int printf(const char *Format, ...) {}
