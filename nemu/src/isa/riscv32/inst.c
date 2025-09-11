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
#include <cpu/cpu.h>
#include <cpu/decode.h>
#include <cpu/ifetch.h>

#define R(i) gpr(i)
#define Mr vaddr_read
#define Mw vaddr_write

enum {
  TYPE_I,
  TYPE_U,
  TYPE_S,
  TYPE_N, // none
  TYPE_J
};

#define src1R()                                                                \
  do {                                                                         \
    *src1 = R(rs1);                                                            \
  } while (0)
#define src2R()                                                                \
  do {                                                                         \
    *src2 = R(rs2);                                                            \
  } while (0)
#define immI()                                                                 \
  do {                                                                         \
    *imm = SEXT(BITS(i, 31, 20), 12);                                          \
  } while (0)
#define immU()                                                                 \
  do {                                                                         \
    *imm = SEXT(BITS(i, 31, 12), 20) << 12;                                    \
  } while (0)
#define immS()                                                                 \
  do {                                                                         \
    *imm = (SEXT(BITS(i, 31, 25), 7) << 5) | BITS(i, 11, 7);                   \
  } while (0)
/*#define immJ()    \
  do {          \
    *imm =
  (SEXT((BITS(i,31,31),1)<<20|BITS((i,30,21),10)<<1|BITS((i,20,20),1)<<11|BITS((i,19,12),8)<<12))<<12;
    *imm = (((SEXT(BITS(i,31,31),1)<<20|\
                    BITS(i,19,12))<<12|\
                BITS(i,20,20))<<11|\
            BITS(i,30,21))<<1; \
  }while (0)\
*/
// ai 的写法先拼接再符号扩展
// 出错应该是宏的拼写失误
#define immJ()                                                                 \
  do {                                                                         \
    *imm = (SEXT((BITS(i, 31, 31) << 20) | (BITS(i, 19, 12) << 12) |           \
                     (BITS(i, 20, 20) << 11) | (BITS(i, 30, 21) << 1),         \
                 21));                                                         \
  } while (0)

static void decode_operand(Decode *s, int *rd, word_t *src1, word_t *src2,
                           word_t *imm, int type) {
  uint32_t i = s->isa.inst;
  int rs1 = BITS(i, 19, 15);
  int rs2 = BITS(i, 24, 20);
  *rd = BITS(i, 11, 7);
  switch (type) {
  case TYPE_I:
    src1R();
    immI();
    break;
  case TYPE_U:
    immU();
    break;
  case TYPE_S:
    src1R();
    src2R();
    immS();
    break;
  case TYPE_N:
    break;
    // case TYPE_Y:
    //  src1R();
    //  immI();
  case TYPE_J:
    immJ();
    break;
  default:
    panic("unsupported type = %d", type);
  }
}

static int decode_exec(Decode *s) {
  s->dnpc = s->snpc;

#define INSTPAT_INST(s) ((s)->isa.inst)
#define INSTPAT_MATCH(s, name, type, ... /* execute body */)                   \
  {                                                                            \
    int rd = 0;                                                                \
    word_t src1 = 0, src2 = 0, imm = 0;                                        \
    decode_operand(s, &rd, &src1, &src2, &imm, concat(TYPE_, type));           \
    __VA_ARGS__;                                                               \
  }

  INSTPAT_START();
  INSTPAT("??????? ????? ????? ??? ????? 00101 11", auipc, U,
          R(rd) = s->pc + imm);
  INSTPAT("??????? ????? ????? 100 ????? 00000 11", lbu, I,
          R(rd) = Mr(src1 + imm, 1)); // 无符号字节加载
  INSTPAT("??????? ????? ????? 000 ????? 01000 11", sb, S,
          Mw(src1 + imm, 1, src2)); // M[R(rs1)]=R(rs2)//sb 的offset
                                    // 没有管那我后面也不加了  //imm==offset

  INSTPAT("0000000 00001 00000 000 00000 11100 11", ebreak, N,
          NEMUTRAP(s->pc, R(10))); // R(10) is $a0

  //_start"??????? ????? ????? 000 ????? 00100 11"
  // INSTPAT("??????? ????? ????0 10? ????? ????? 01", li, U, R(rd) = imm);
  INSTPAT("??????? ????? 00000 000 ????? 00100 11", li, I, R(rd) = imm);
  INSTPAT("??????? ????? ????? 000 ????? 00100 11", addi, I,
          R(rd) = src1 + imm); // x[rd] = x[rs1] + sext(immediate)
  INSTPAT("??????? ????? ????? ??? ????? 11011 11", jal, J,
          R(rd) = s->snpc; // R(9)=$s1//暂时还不知道R(9)是啥，马上看
          s->dnpc = s->pc + imm);
  // R(11) = s->pc + imm); // x[1] = pc+2; pc += sext(offset)//R(11)=$a1
  // main

  //_trm_init
  INSTPAT("??????? ????? ????? 010 ????? 01000 11", sw, S,
          Mw(src1 + imm, 4, src2));
  INSTPAT("0000000 00000 ????? 000 ????? 00100 11", mv, I, R(rd) = src1);
  INSTPAT("??????? ????? ????? ??? ????? ????? ??", j, I,
          s->pc += imm); // pc += sext(offset)
  // INSTPAT("0000000 00000 00001 010 00000 11001 11", ret, I, s->pc = R(rd));
  INSTPAT("0000000 00000 00001 000 00000 11001 11", ret, I,
          s->dnpc = src1 + imm);
  // INSTPAT("??????? ????? ????? ??? ????? ????? ??", ret, N,
  //        s->pc = R(1)); // pc = x[1] //从子过程返回。实际被扩展为 jalr x0,
  //        0(x1)。//

  INSTPAT("??????? ????? ????? ??? ????? ????? ??", inv, N, INV(s->pc));

  INSTPAT_END();

  R(0) = 0; // reset $zero to 0

  return 0;
}

int isa_exec_once(Decode *s) {
  s->isa.inst = inst_fetch(&s->snpc, 4); // 取指令 vaddr---paddr--memory
  return decode_exec(s);
}
