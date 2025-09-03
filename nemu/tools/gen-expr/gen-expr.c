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

#include "/home/pear/Downloads/ics2024/nemu/include/debug.h"
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
// #include <string.h>

// 1.pos sizeof(pos)
// 如何保证表达式进行无符号运算?
//  this should be enough
static char buf[65536] = {};
static char code_buf[65536 + 128] = {}; // a little larger than `buf`
static char *code_format = "#include <stdio.h>\n"
                           "int main() { "
                           "  unsigned result = %s; "
                           "  printf(\"%%u\", result); "
                           "  return 0; "
                           "}";
static char *pos = buf;
static int left_space = sizeof(buf) - 1;
bool zero_div = true;

uint32_t choose(uint32_t n) { return rand() % n; }
void gen_num() {
  // uint32_t x = rand() % UINT32_MAX;
  uint32_t x;
  do {
    x = choose(65536);
  } while ((!zero_div) && (!x));
  zero_div = true;
  int n = snprintf(pos, left_space, "%u", x); // 生成长表达式, 同时不会使buf溢出
  left_space -= n;
  pos += n; // position
}
void gen(const char q) {
  snprintf(pos, left_space, "%c", q);
  left_space -= 1;
  pos += 1;
}
void gen_rand_op() {
  switch (choose(4)) {
  case 0:
    gen('+');
    break;
  case 1:
    gen('-');
    break;
  case 2:
    gen('*');
    break;
  default:
    gen('/');
    zero_div = false;
  }
}

static void gen_rand_expr(int depth) {

  if (depth <= 0)
    assert("recursion depth is run out!");
  else if (depth == 1) {
    gen_num();
    return;
  }

  depth--;
  if (!choose(10))
    gen(' ');
  switch (choose(3)) {
  case 0:
    gen_num();
    break;
  case 1:
    gen('(');
    gen_rand_expr(depth);
    gen(')');
    break;
  default:
    gen_rand_expr(depth);
    gen_rand_op();
    gen_rand_expr(depth);
    //  break;
    // default:
    //  gen(' '); // 随机插入空格
  }
  //*pos = '\0';
}

int main(int argc, char *argv[]) {
  uint32_t seed = time(0);
  srand(seed);
  int loop = 1;
  if (argc > 1) {
    sscanf(argv[1], "%d", &loop); // 之一个字符
  }
  int i;
  for (i = 0; i < loop; i++) {
    gen_rand_expr(3);

    sprintf(code_buf, code_format, buf);

    FILE *fp = fopen("/tmp/.code.c", "w");
    assert(fp != NULL);
    fputs(code_buf, fp);
    fclose(fp);

    int ret = system("gcc /tmp/.code.c -o /tmp/.expr");
    if (ret != 0)
      continue;

    fp = popen("/tmp/.expr", "r");
    assert(fp != NULL);

    int result;
    ret = fscanf(fp, "%d", &result);
    pclose(fp);

    printf("%u %s\n", result, buf);
    pos = buf;
  }
  return 0;
}
