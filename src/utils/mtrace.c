#include <memory/paddr.h>

void display_read_mem(paddr_t addr, int len) {
  printf("read at " FMT_PADDR " len=%x\n", addr, len);
}

void display_write_mem(paddr_t addr, int len, uint32_t data) {
  printf("write at " FMT_PADDR " len=%x data=" FMT_WORD "\n", addr, len, data);
}