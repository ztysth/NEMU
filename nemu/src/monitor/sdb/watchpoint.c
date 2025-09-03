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

#include "sdb.h"

#define NR_WP 32

// typedef struct watchpoint {
//   int NO;
//   struct watchpoint *next;

//   /* TODO: Add more members if necessary */
//   char expr[100];
//   word_t val;
// } WP;

static WP wp_pool[NR_WP] = {};
static WP *head = NULL, *free_ = NULL;

void init_wp_pool() {
  int i;
  for (i = 0; i < NR_WP; i ++) {
    wp_pool[i].NO = i;
    wp_pool[i].next = (i == NR_WP - 1 ? NULL : &wp_pool[i + 1]);
  }

  head = NULL;
  free_ = wp_pool;
}

/* TODO: Implement the functionality of watchpoint */
void wp_display() {
  WP *temp = head;
  if (temp == NULL) {
    printf("No watchpoint.\n");
    return;
  }
  while (temp != NULL) {
    printf("Num:%u\n", temp->NO);
    printf("Expr: %s\n", temp->expr);
    printf("Value: %u\n", temp->val);
    printf("\n");
    temp = temp->next;
  }
}

WP* new_wp(char *args) {
  WP *new_node = free_;
  free_ = free_->next;
  
  strncpy(new_node->expr, args, sizeof(new_node->expr) - 1);
  new_node->expr[sizeof(new_node->expr) - 1] = '\0';
  
  bool success = false;
  new_node->val = expr(args, &success);
  if (!success) {
      printf("Invalid expression: %s\n", args);
      new_node->next = free_;
      free_ = new_node;
      return NULL;
  }
  
  new_node->next = head;
  head = new_node;
  
  printf("Set watchpoint %u on expression \"%s\"\n", new_node->NO, new_node->expr);
  return new_node;
}

void free_wp(word_t no) {
  WP *prev = NULL;
  WP *curr = head;

  while (curr != NULL) {
    if (curr->NO == no) {
      break;
    }
    prev = curr;
    curr = curr->next;
  }

  if (curr == NULL) {
    printf("Watchpoint %u not found.\n", no);
    return;
  }

  if (prev == NULL) {
    head = curr->next;
  } else {
    prev->next = curr->next;
  }

  curr->next = free_;
  free_ = curr;

  printf("Watchpoint %u has been freed.\n", no);
}

void scan_wp() {
  WP *wp = head;
  while (wp != NULL) {
    bool success;
    word_t new_val = expr(wp->expr, &success);
    if (!success) {
      nemu_state.state = NEMU_ABORT;
      printf("Error evaluating watchpoint expression \"%s\".\n", wp->expr);
      break;
    }
    if (new_val != wp->val) {
      nemu_state.state = NEMU_STOP;
      printf("Watchpoint %d triggered!\n", wp->NO);
      printf("Old value: 0x%x\n", wp->val);
      printf("New value: 0x%x\n", new_val);
      wp->val = new_val;
      break;
    }
    wp = wp->next;
  }
}
