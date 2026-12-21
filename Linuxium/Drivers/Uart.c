#include <Drivers/Mmio.h>

#define UartBase (MmioBase + 0x0000)
#define UartWr (UartBase)
#define UartStatus (UartBase + 0x4)

void UartWriteCharacter(int Character) {
  MmioWrite32(UartWriteRead, Character);
}

int UartReadCharacter(void);
