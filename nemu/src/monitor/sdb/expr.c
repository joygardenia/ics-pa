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

#include "debug.h"
#include <assert.h>
#include <isa.h>
// question remaining :
// 1
// 1.token.str[32]缓冲区32位越界尚未完全处理
// 2.库函数atoi(),没有自己编写
// 3.check_parenthese()没有判断括号内部是否出现不合理性，暂时不知道如何添加：用panic()解决
//
/* We use the POSIX regex functions to process regular expressions.
 * Type 'man regex' for more information about POSIX regex functions.
 */
#include <regex.h>

void copy_str(char *src, char *dst, int len);
bool check_parentheses(int p, int q);
uint32_t eval(int p, int q);
int mainop(int p, int q);

enum {
  TK_NOTYPE = 256,
  TK_EQ = 257,
  TK_NUM = 258
  // NUM = 48
  /* TODO: Add more token types */

};

static struct rule {
  const char *regex;
  int token_type;
} rules[] = {

    /* TODO: Add more rules.
     * Pay attention to the precedence level of different rules.
     */
    {"[0-9]+", TK_NUM}, {" +", TK_NOTYPE}, // spaces
    {"\\(", '('},       {"\\)", ')'},      {"\\*", '*'},
    {"\\/", '/'},       {"\\+", '+'}, // plus
    {"\\-", '-'},                     //
    {"==", TK_EQ}                     // equal
};

#define NR_REGEX ARRLEN(rules)

static regex_t re[NR_REGEX] = {};

/*<expr> ::= <number>    # 一个数是表达式
  | "(" <expr> ")"     # 在表达式两边加个括号也是表达式
  | <expr> "+" <expr>  # 两个表达式相加也是表达式
  | <expr> "-" <expr>  # 接下来你全懂了
  | <expr> "*" <expr>
  | <expr> "/" <expr>
*/

/* Rules are used for many times.
 * Therefore we compile them only once before any usage.
 */
void init_regex() {
  int i;
  char error_msg[128];
  int ret;

  for (i = 0; i < NR_REGEX; i++) {
    ret = regcomp(&re[i], rules[i].regex, REG_EXTENDED);
    if (ret != 0) {
      regerror(ret, &re[i], error_msg, 128);
      panic("regex compilation failed: %s\n%s", error_msg, rules[i].regex);
    }
  }
}

typedef struct token {
  int type;
  char str[32];
} Token;

static Token tokens[32] __attribute__((used)) = {};
static int nr_token __attribute__((used)) = 0;

static bool make_token(char *e) {
  int position = 0;
  int i;
  regmatch_t pmatch;

  nr_token = 0;
  // Token tokens[N];
  while (e[position] != '\0') {
    /* Try all rules one by one. */
    for (i = 0; i < NR_REGEX; i++) {
      if (regexec(&re[i], e + position, 1, &pmatch, 0) == 0 &&
          pmatch.rm_so == 0) {
        char *substr_start = e + position;
        int substr_len = pmatch.rm_eo;

        Log("match rules[%d] = \"%s\" at position %d with len %d: %.*s", i,
            rules[i].regex, position, substr_len, substr_len, substr_start);

        assert(substr_len <= 32);

        position += substr_len;

        /* TODO: Now a new token is recognized with rules[i]. Add codes
         * to record the token in the array `tokens'. For certain types
         * of tokens, some extra actions should be performed.
         */

        switch (rules[i].token_type) {
          ///        case '0':
          ///          tokens[nr_token].type = '0';
          ///          break;
        case TK_NOTYPE:
          continue;
        case TK_NUM:
          tokens[nr_token].type = TK_NUM;
          strncpy(tokens[nr_token].str, substr_start, substr_len);
          tokens[nr_token].str[substr_len] = '\0';
          break;
        case '(':
          tokens[nr_token].type = '(';
          break;
        case ')':
          tokens[nr_token].type = ')';
          break;
        case '*':
          tokens[nr_token].type = '*';
          break;
        case '/':
          tokens[nr_token].type = '/';
          break;
        case '+':
          tokens[nr_token].type = '+';
          break;
        case '-':
          tokens[nr_token].type = '-';
          break;
        default:
          TODO(); // assert
          // printf("%d\n", position);
        }
        copy_str(substr_start, tokens[nr_token].str, substr_len);
        nr_token++;
        break;
      }
    }

    if (i == NR_REGEX) {
      printf("no match at position %d\n%s\n%*.s^\n", position, e, position, "");
      return false;
    }
  }
  nr_token--;
  return true;
}

void copy_str(char *src, char *dst, int len) {

  memcpy(dst, src, len);
  dst[len] = '\0';
}

word_t expr(char *e, bool *success) {
  if (!make_token(e)) {
    *success = false;
    return 0;
  }

  /* TODO: Insert codes to evaluate the expression. */
  word_t result = eval(0, nr_token);
  /// TODO();

  return result;
}

uint32_t eval(int p, int q) {
  if (p > q) {
    /* Bad expression */
    Log("p=%d\nq=%d", p, q);
    panic("eval problem!");
  } else if (p == q) {
    /* Single token.
     * For now this token should be a number.
     * Return the value of the number.
     */

    Log("eval_number");
    return atoi(tokens[p].str);
  }

  else if (check_parentheses(p, q) == true) {
    /* The expression is surrounded by a matched pair of parentheses.
     * If that is the case, just throw away the parentheses.
     */
    Log("check_parentheses");
    return eval(p + 1, q - 1);
  } else {
    int op = mainop(p, q); // the position of 主运算符 in the token expression;
    uint32_t val1 = eval(p, op - 1);
    uint32_t val2 = eval(op + 1, q);

    Log("划分为左右两部分运算");

    int op_type = tokens[op].type;
    switch (op_type) {
    case '+':
      return val1 + val2;
    case '-':
      return val1 - val2;
    case '*':
      return val1 * val2;
    case '/':
      return val1 / val2;
    default:
      assert(0);
    }
  }
}
bool check_parentheses(int p, int q) {
  if (tokens[p].str[0] != '(' || tokens[q].str[0] != ')')
    return false;
  int i;
  int cat = 0;
  for (i = p + 1; i < q; i++) {
    if (tokens[i].str[0] == '(')
      cat++;
    else if (tokens[i].str[0] == ')') {
      cat--;
      if (cat < 0)
        return false;
    }
  }
  if (cat > 0)
    panic("Inappropriate expression about parentheses!");
  return true;
}

int get_priority(Token tk);

int mainop(int p, int q) {
  int pos = p;
  int level = 0;
  int prio = 100;
  int recet_prio;
  for (int i = p; i <= q; i++) {
    if (tokens[i].type == '(') // 在括号外部
      level++;
    else if (tokens[i].type == ')')
      level--;

    if (level == 0) {
      recet_prio = get_priority(tokens[i]); // 测试优先级//要求是运算符
      if (recet_prio <= prio) {
        prio = recet_prio;
        pos = i;
      }
    }
  }
  return pos;
}
int get_priority(Token tk) {
  if (tk.type == '+' || tk.type == '-')
    return 1;
  if (tk.type == '*' || tk.type == '/')
    return 2;
  return 200; // 不是运算符
}
