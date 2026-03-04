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
#include <cpu/difftest.h>
#include "../local-include/reg.h"

bool isa_difftest_checkregs(CPU_state *ref, vaddr_t pc) {
  for(int i = 0;i < 32;i++) {
    if(cpu.gpr[i] != ref->gpr[i]) {
      return false;
    }
  }
  if(cpu.pc != ref->pc) {
    return false;
  }
  if(cpu.csr.mstatus != ref->csr.mstatus) {
    return false;
  }
  if(cpu.csr.mepc != ref->csr.mepc) {
    return false;
  }
  if(cpu.csr.mtvec != ref->csr.mtvec) {
    return false;
  }
  if(cpu.csr.mvendorid != ref->csr.mvendorid) {
    return false;
  }
  if(cpu.csr.marchid != ref->csr.marchid) {
    return false;
  }
  return true;
}

void isa_difftest_attach() {
}
