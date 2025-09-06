/***************************************************************************************
 * Copyright (c) 2014-2024 Zihao Yu, Nanjing University
 *
 * NEMU is licensed under Mulan PSL v2.
 * You can use this software according to the terms and conditions of the Mulan
 *PSL v2. You may obtain a copy of Mulan PSL v2 at:
 *          http://license.coscl.org.cn/MulanPSL2
 *
 * THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY
 *KIND, EITHER EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO
 *NON-INFRINGEMENT, MERCHANTABILITY OR FIT FOR A PARTICULAR PURPOSE.
 *
 * See the Mulan PSL v2 for more details.
 ***************************************************************************************/

#include "local-include/reg.h"
#include <isa.h>
#include <stdbool.h>

const char *regs[] = {"$0", "ra", "sp",  "gp",  "tp", "t0", "t1", "t2",
                      "s0", "s1", "a0",  "a1",  "a2", "a3", "a4", "a5",
                      "a6", "a7", "s2",  "s3",  "s4", "s5", "s6", "s7",
                      "s8", "s9", "s10", "s11", "t3", "t4", "t5", "t6"};

void isa_reg_display() {
  int i;
  int num_regs;
  num_regs = sizeof(regs) / sizeof(regs[0]);
  for (i = 0; i < num_regs; i++) {
    printf("%-4s : 0x%08x    ", regs[i], gpr(i)); // 仅考虑unit32_t
    if (i % 4 == 0)
      printf("\n");
  }
  if (i % 4 == 0)
    printf("\n");
}

word_t isa_reg_str2val(const char *s, bool *success) {
  int i;
  int num_regs;
  num_regs = sizeof(regs) / sizeof(regs[0]);
  for (i = 0; i < num_regs; i++) {
    if (strcmp(s, regs[i]) == 0) {
      // printf("0x%08x\n", gpr(i)); // 仅考虑unit32_t
      *success = true;
      return gpr(i);
    }
  }
  *success = false;
  return 0;
}
