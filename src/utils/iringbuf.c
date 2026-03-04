#include <stdio.h>
#include <string.h>
#include <cpu/cpu.h>
#include <utils.h>

/* IRINGBUF implementation */
#ifdef CONFIG_IRINGBUF
typedef struct {
    vaddr_t pc;
    uint32_t inst;
    char disasm[64];
} iringbuf_entry_t;

static iringbuf_entry_t iringbuf[CONFIG_IRINGBUF_SIZE];
static int iringbuf_head = 0;
static int iringbuf_tail = 0;
static int iringbuf_count = 0;

void iringbuf_push(vaddr_t pc, uint32_t inst, const char *disasm) {
    iringbuf[iringbuf_head].pc = pc;
    iringbuf[iringbuf_head].inst = inst;
    strncpy(iringbuf[iringbuf_head].disasm, disasm, sizeof(iringbuf[0].disasm) - 1);
    iringbuf[iringbuf_head].disasm[sizeof(iringbuf[0].disasm) - 1] = '\0';
    
    iringbuf_head = (iringbuf_head + 1) % CONFIG_IRINGBUF_SIZE;
    if (iringbuf_count < CONFIG_IRINGBUF_SIZE) {
        iringbuf_count++;
    } else {
        iringbuf_tail = (iringbuf_tail + 1) % CONFIG_IRINGBUF_SIZE;
    }
}

void iringbuf_display(vaddr_t error_pc) {
    if (error_pc != 0) {
        for (int i = 0; i < iringbuf_count; i++) {
            int idx = (iringbuf_tail + i) % CONFIG_IRINGBUF_SIZE;
            if (iringbuf[idx].pc == error_pc && iringbuf[idx].inst == 0x00100073) {
                return;
            }
        }
    }
    
    printf("Recent instructions before error:\n");
    for (int i = 0; i < iringbuf_count; i++) {
        int idx = (iringbuf_tail + i) % CONFIG_IRINGBUF_SIZE;
        const char *marker = (iringbuf[idx].pc == error_pc) ? "--> " : "    ";
        printf("%s" FMT_WORD ": %-20s %08x\n", 
               marker, iringbuf[idx].pc, iringbuf[idx].disasm, iringbuf[idx].inst);
    }
}
#endif
