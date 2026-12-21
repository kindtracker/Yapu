#include <Drivers/Uart.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

int putchar(int Character) {
  UartWriteCharacter(Character);
  return Character;
}

int puts(const char *String) {
  int Count = 0;

  while (*String) {
    putchar(*String++);
    Count++;
  }

  putchar('\n');
  return Count + 1;
}

static void PrintUnsigned(uint64_t Number, unsigned Base, bool Uppercase,
                          int Width, char Padding) {
  char Buffer[32];
  int Length = 0;

  const char *Digits = Uppercase ? "0123456789ABCDEF" : "0123456789abcdef";

  if (Number == 0) {
    Buffer[Length++] = '0';
  }

  while (Number > 0) {
    Buffer[Length++] = Digits[Number % Base];
    Number /= Base;
  }

  while (Length < Width) {
    putchar(Padding);
    Width--;
  }

  while (Length > 0) {
    putchar(Buffer[--Length]);
  }
}

int printf(const char *Format, ...) {
  va_list Arguments;
  va_start(Arguments, Format);

  int Count = 0;

  while (*Format) {
    if (*Format != '%') {
      putchar(*Format++);
      Count++;
      continue;
    }

    Format++;

    char Padding = ' ';
    int Width = 0;

    if (*Format == '0') {
      Padding = '0';
      Format++;
    }

    while (*Format >= '0' && *Format <= '9') {
      Width = Width * 10 + (*Format++ - '0');
    }

    switch (*Format) {
    case 'c': {
      putchar(va_arg(Arguments, int));
      Count++;
      break;
    }

    case 's': {
      const char *String = va_arg(Arguments, const char *);

      if (!String)
        String = "(null)";

      while (*String) {
        putchar(*String++);
        Count++;
      }

      break;
    }

    case 'd':
    case 'i': {
      int64_t Number = va_arg(Arguments, int);

      if (Number < 0) {
        putchar('-');
        Count++;
        Number = -Number;
        Width--;
      }

      PrintUnsigned(Number, 10, false, Width, Padding);
      break;
    }

    case 'u': {
      PrintUnsigned(va_arg(Arguments, unsigned int), 10, false, Width, Padding);
      break;
    }

    case 'x': {
      PrintUnsigned(va_arg(Arguments, unsigned int), 16, false, Width, Padding);
      break;
    }

    case 'X': {
      PrintUnsigned(va_arg(Arguments, unsigned int), 16, true, Width, Padding);
      break;
    }

    case 'o': {
      PrintUnsigned(va_arg(Arguments, unsigned int), 8, false, Width, Padding);
      break;
    }

    case 'p': {
      putchar('0');
      putchar('x');
      PrintUnsigned((uintptr_t)va_arg(Arguments, void *), 16, false, Width,
                    '0');
      break;
    }

    case '%': {
      putchar('%');
      Count++;
      break;
    }

    default: {
      putchar('%');
      putchar(*Format);
      Count += 2;
      break;
    }
    }

    if (*Format)
      Format++;
  }

  va_end(Arguments);
  return Count;
}
