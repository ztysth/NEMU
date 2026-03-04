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

#ifndef __RISCV_REG_H__
#define __RISCV_REG_H__

#include <common.h>
#include <isa.h>

static inline int check_reg_idx(int idx) {
  IFDEF(CONFIG_RT_CHECK, assert(idx >= 0 && idx < MUXDEF(CONFIG_RVE, 16, 32)));
  return idx;
}

#define gpr(idx) (cpu.gpr[check_reg_idx(idx)])

static inline const char* reg_name(int idx) {
  extern const char* regs[];
  return regs[check_reg_idx(idx)];
}

#define csr_r(imm) csr_read(imm)
#define csr_w(imm, val) csr_write(imm, val)

static inline word_t csr_read(word_t imm){
  switch(imm & 0xfff){
    case 0x300: return cpu.csr.mstatus;
    case 0x305: return cpu.csr.mtvec;
    case 0x341: return cpu.csr.mepc;
    case 0x342: return cpu.csr.mcause;
    case 0xf11: return cpu.csr.mvendorid;
    case 0xf12: return cpu.csr.marchid;
    default: panic("CSR read not implemented for imm = 0x%x", imm);
  }
}

static inline void csr_write(word_t imm, word_t val){
  switch(imm & 0xfff){
    case 0x300: cpu.csr.mstatus = val; break;
    case 0x305: cpu.csr.mtvec = val; break;
    case 0x341: cpu.csr.mepc = val; break;
    case 0x342: cpu.csr.mcause = val; break;
    case 0xf11: break;
    default: panic("CSR write not implemented for imm = 0x%x", imm);
  }
}

#endif
