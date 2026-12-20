#include <stdint.h>

#define MmioBase (0xF0000000)
#define UartBase (MmioBase + 0x0000)
#define UartWr (UartBase)
#define UartStatus (UartBase + 0x4)
#define TimerBase (MmioBase + 0x1000)
#define SdMmcBase (MmioBase + 0x2000)

#define MmioRead8(Address) (*(volatile uint8_t *)(uintptr_t)(Address))
#define MmioRead16(Address) (*(volatile uint16_t *)(uintptr_t)(Address))
#define MmioRead32(Address) (*(volatile uint32_t *)(uintptr_t)(Address))

#define MmioWrite8(Address, Value)                                             \
  (*(volatile uint8_t *)(uintptr_t)(Address) = (uint8_t)(Value))
#define MmioWrite16(Address, Value)                                            \
  (*(volatile uint16_t *)(uintptr_t)(Address) = (uint16_t)(Value))
#define MmioWrite32(Address, Value)                                            \
  (*(volatile uint32_t *)(uintptr_t)(Address) = (uint32_t)(Value))

void Start(void) {
  MmioWrite32(UartBase, 'M');
  MmioWrite32(UartBase, 'e');
  MmioWrite32(UartBase, 'o');
  MmioWrite32(UartBase, 'w');
  MmioWrite32(UartBase, '\n');

  while (true) {
    int Character = MmioRead32(UartBase);
    MmioWrite32(UartBase, Character);
  }
}
