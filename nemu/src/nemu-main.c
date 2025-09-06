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

#include <common.h>
#include <stdio.h>
#include <stdlib.h>

void init_monitor(int, char *[]);
void am_init_monitor();
void engine_start();
int is_exit_status_bad();
word_t expr(char *e, bool *success);

int main(int argc, char *argv[]) {
  /* Initialize the monitor. */
#ifdef CONFIG_TARGET_AM
  am_init_monitor();
#else
  init_monitor(argc, argv);
#endif

  /* Start engine. */
  engine_start();

  return is_exit_status_bad();
}
/*char path[256];
const char *nemu_home = getenv("NEMU_HOME");
snprintf(path, sizeof(path), "%s/nemu/tools/gen-expr/build/input",
nemu_home);*/
/*FILE *fp = fopen(
    "/home/pear/Downloads/ics2024/nemu/tools/gen-expr/build/input", "r");
if (!fp) {
  perror("fopen");
  return 1;
}

char line[256];
while (fgets(line, sizeof(line), fp)) {

  bool success;
  char *expression;
  word_t expected;

  // 按格式：表达式 + 期望结果   //有空格时无法提取
  //
  ///if (sscanf(line, "%d %s", &expected, expression) != 2) {
  ///  fprintf(stderr, "格式错误: %s", line);
  ///  continue;
  ///}


  expected =
      strtol(line, &expression, 10); // 10进制
                                     // strtol(const char *restrict nptr, char
                                     // **restrict endptr, int base)
  Log("time to eval : %s\n", expression + 1);
  word_t result = expr(expression + 1, &success);
  if (result != expected)
    success = false;
  if (success) {
    printf("[PASS] %s = %d\n", expression, result);
  } else {
    printf("[FAIL] %s => %d (期望 %d)\n", expression, result, expected);
  }
}

fclose(fp);
return 0;*/
