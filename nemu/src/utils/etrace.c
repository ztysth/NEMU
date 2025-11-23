#include <utils.h>

void display_etrace(word_t NO, vaddr_t epc, vaddr_t mvec){
    printf("Interrupt/Exception Raised!\n");
    printf("  Cause: 0x%08x\n", NO);
    printf("  EPC  : 0x%08x\n", epc);
    printf("  MTVEC: 0x%08x\n", mvec);
}