#include <common.h>
#include <device/map.h>

#define FMT_IOADDR "0x%04" PRIx16

void display_io_read(ioaddr_t addr, int len, IOMap *map) {
  printf("io read the device %s at " FMT_IOADDR " len=%x\n", map->name, addr, len);
}

void display_io_write(ioaddr_t addr, int len, uint32_t data, IOMap *map) {
  printf("io write the device %s at " FMT_IOADDR " len=%x data=" FMT_WORD "\n",map->name, addr, len, data);
}
