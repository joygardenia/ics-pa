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

#include "common.h"
#include "debug.h"
#include "sdb.h"
#include <assert.h>
#include <stdio.h>

#define NR_WP 32

static WP wp_pool[NR_WP] = {};
static WP *head = NULL, *free_ = NULL,
          *renew = NULL; // head用于组织使用中的监视点结构

void init_wp_pool() {
  int i;
  for (i = 0; i < NR_WP; i++) {
    wp_pool[i].NO = i;
    wp_pool[i].next = (i == NR_WP - 1 ? NULL : &wp_pool[i + 1]);
  }
  // head = NULL;
  head = malloc(sizeof(WP));
  head->next = wp_pool;

  free_ = wp_pool;
  renew = &wp_pool[NR_WP - 1]; /// important -1 就是忘记了
}

/* TODO: Implement the functionality of watchpoint */
WP *new_wp(char *args) { // free_链表中返回一个空闲的监视点结构
  assert(free_ != NULL);
  // if (head == NULL)
  //   head = free_;
  //
  WP *new_one = free_;
  new_one->args = args;
  bool success;
  new_one->result = expr(args, &success);
  free_ = free_->next;
  return new_one;
}

void free_wp(int n) { // 将wp归还到free_链表中
  WP *p;
  for (p = head->next; p->NO != n; p = p->next)
    ;
  p->next = (p->next)->next; // 1

  renew->next = p; // 2
  renew = p;       // 2
  p->next = NULL;  // 3
  printf("free watchpoint NO.%d\n", n);
}

bool retrieve_all_wp() {
  bool remain = false;
  for (WP *p = head->next; p != free_; p = p->next) {
    bool success;
    word_t new_res = expr(p->args, &success);
    if (p->result != new_res) {
      remain = true;
      printf("%s : %u (原值：%u)\n", p->args, new_res, p->result);
      return remain;
    }
  }
  return remain;
}

void print_all_watchpoint() {
  WP *p;
  for (p = head->next; p != NULL; p = p->next)
    printf("NO.%d   args:%s   current_result : %u\n", p->NO, p->args,
           p->result);
}

/*void free_wp(char *args) { // 将wp归还到free_链表中
  renew->next = wp;
  renew = wp;
  WP *p;
  for (p = head; p->next != wp; p = p->next)
    ;
  p->next = wp->next;

  wp->next = NULL;
}*/
