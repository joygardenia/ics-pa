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

#include "sdb.h"
#include "common.h"
#include <cpu/cpu.h>
#include <isa.h>
#include <readline/history.h>
#include <readline/readline.h>
#include <stdio.h>
#include <sys/types.h>
#include <time.h>

#include <memory/vaddr.h>

static int is_batch_mode = false;

void init_regex();
void init_wp_pool();

/* We use the `readline' library to provide more flexibility to read from stdin.
 */
static char *rl_gets() {
  static char *line_read = NULL;

  if (line_read) {
    free(line_read);
    line_read = NULL;
  }

  line_read = readline("(nemu) ");

  if (line_read && *line_read) {
    add_history(line_read);
  }

  return line_read;
}

static int cmd_c(char *args) {
  cpu_exec(-1);
  return 0;
}

static int cmd_q(char *args) { return -1; }

static int cmd_help(char *args);
static int cmd_info(char *args);
static int cmd_si(char *args);
static int cmd_p(char *args);
static int cmd_x(char *args);
static int cmd_w(char *args);
static int cmd_d(char *args);

static struct {
  const char *name;
  const char *description;
  int (*handler)(char *);
} cmd_table[] = {
    {"help", "Display information about all supported commands", cmd_help},
    {"c", "Continue the execution of the program", cmd_c},
    {"q", "Exit NEMU", cmd_q},
    {"si",
     "Let the program execute N instructions in a single step and then "
     "pause.When N is not given, the default is 1",
     cmd_si},
    {"info", "Print program status : info r ,info w", cmd_info},
    {"x",
     "Scan memory: find the value of expression EXPR, use the result as the "
     "starting memory address, and output N consecutive 4-byte values in "
     "hexadecimal format",
     cmd_x},
    {"p", "Expression evaluation", cmd_p},
    {"w",
     "Set a watchpoint: When the value of the expression EXPR changes, pause "
     "the program execution",
     cmd_w},
    {"d",
     "Delete monitoring point: Delete the monitoring point with sequence "
     "number N.",
     cmd_d}

    /* TODO: Add more commands */

};

#define NR_CMD ARRLEN(cmd_table)

static int cmd_help(char *args) {
  /* extract the first argument */
  char *arg = strtok(NULL, " ");
  int i;

  if (arg == NULL) {
    /* no argument given */
    for (i = 0; i < NR_CMD; i++) {
      printf("%s - %s\n", cmd_table[i].name, cmd_table[i].description);
    }
  } else {
    for (i = 0; i < NR_CMD; i++) {
      if (strcmp(arg, cmd_table[i].name) == 0) {
        printf("%s - %s\n", cmd_table[i].name, cmd_table[i].description);
        return 0;
      }
    }
    printf("Unknown command '%s'\n", arg);
  }
  return 0;
}

void sdb_set_batch_mode() { is_batch_mode = true; }

void sdb_mainloop() {
  if (is_batch_mode) {
    cmd_c(NULL);
    return;
  }

  for (char *str; (str = rl_gets()) != NULL;) {
    char *str_end = str + strlen(str);

    /* extract the first token as the command */
    char *cmd = strtok(str, " ");
    if (cmd == NULL) {
      continue;
    }

    /* treat the remaining string as the arguments,
     * which may need further parsing
     */
    char *args = cmd + strlen(cmd) + 1;
    if (args >= str_end) {
      args = NULL;
    }

#ifdef CONFIG_DEVICE
    extern void sdl_clear_event_queue();
    sdl_clear_event_queue();
#endif

    int i;
    for (i = 0; i < NR_CMD; i++) {
      if (strcmp(cmd, cmd_table[i].name) == 0) {
        *str_end = '\0';
        if (cmd_table[i].handler(args) < 0) {
          return;
        }
        break;
      }
    }

    if (i == NR_CMD) {
      printf("Unknown command '%s'\n", cmd);
    }
  }
}

void init_sdb() {
  /* Compile the regular expressions. */
  init_regex();

  /* Initialize the watchpoint pool. */
  init_wp_pool();
}

static int cmd_si(char *args) {
  int n = 1;
  if (args != NULL) {
    int ret = sscanf(args, "%d", &n);
    if (ret != 1)
      n = 1;
  }
  cpu_exec(n);
  return 0;
}

static int cmd_info(char *args) {
  char subcmd;
  sscanf(args, "%c", &subcmd);
  if (subcmd == 'r')
    isa_reg_display();
  else if (subcmd == 'w')
    print_all_watchpoint();
  else
    printf("No such program status");
  return 0;
}

static int cmd_x(char *args) {
  int n = 1;
  uint32_t addr_x;
  uint32_t mem_x;
  sscanf(args, "%d 0x%08x", &n, &addr_x);
  mem_x = vaddr_read(addr_x, n);
  printf("0x%08x\n", mem_x);
  return 0;
}

static int cmd_p(char *args) {
  bool success;
  word_t result = expr(args, &success);
  printf("%u\n", result);
  return 0;
}

static int cmd_w(char *args) {
  WP *wp_ptr = new_wp(args);
  printf("Create a new watchpoint with\nnumber : %d\nargs : %s\ncurrent_result "
         ": %u\n",
         wp_ptr->NO, wp_ptr->args, wp_ptr->result);
  return 0;
}

static int cmd_d(char *args) {
  int n;
  sscanf(args, "%d", &n);
  free_wp(n);
  return 0;
}
