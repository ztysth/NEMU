/***************************************************************************************
* Copyright (c) 2014-2024 Zihao Yu, Nanjing University
*
* NEMU is licensed under Mulan PSL v2.
* You can use this software according to the terms and conditions of the Mulan PSL v2.
* You may obtain a copy of Mulan PSL v2 at:
*          http://license.coscl.org.cn/MulanPSL2
*
* THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND,
* EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT,
* MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
*
* See the Mulan PSL v2 for more details.
***************************************************************************************/

#include <isa.h>
#include "local-include/reg.h"

const char *regs[] = {
  "$0", "ra", "sp", "gp", "tp", "t0", "t1", "t2",
  "s0", "s1", "a0", "a1", "a2", "a3", "a4", "a5"
  , "a6", "a7", "s2", "s3", "s4", "s5", "s6", "s7",
  "s8", "s9", "s10", "s11", "t3", "t4", "t5", "t6"
};

void isa_reg_display() {
  for (int i = 0; i < ARRLEN(cpu.gpr); i ++) {
    printf("%s\t0x%08x\n", regs[i], cpu.gpr[i]);
  }
  printf("pc\t0x%08x\n", cpu.pc);
  printf("mstatus\t0x%08x\n", cpu.csr.mstatus);
  printf("mcause\t0x%08x\n", cpu.csr.mcause);
  printf("mepc\t0x%08x\n", cpu.csr.mepc);
  printf("mtvec\t0x%08x\n", cpu.csr.mtvec);
  printf("mvendorid\t0x%08x\n", cpu.csr.mvendorid);
  printf("marchid\t0x%08x\n", cpu.csr.marchid);
}

word_t isa_reg_str2val(const char *s, bool *success) {
  *success = true;
  if (s == NULL) {
    *success = false;
    return 0;
  }
  if (strcmp(s, "pc") == 0) {
    return cpu.pc;
  }
  for (int i = 0; i < ARRLEN(cpu.gpr); i++) {
    if (strcmp(s, regs[i]) == 0) {
      return cpu.gpr[i];
    }
  }
  *success = false;
  return 0;
}
