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

#include <common.h>

void init_monitor(int, char *[]);
void am_init_monitor();
void engine_start();
int is_exit_status_bad();
void test_expr();
extern word_t expr(char *e, bool *success);

int main(int argc, char *argv[]) {
  /* Initialize the monitor. */
#ifdef CONFIG_TARGET_AM
  am_init_monitor();
#else
  init_monitor(argc, argv);
#endif
  
  // test_expr();
  /* Start engine. */
  engine_start();

  return is_exit_status_bad();
}

// void test_expr() {
//   FILE *fp = fopen("/home/ztysth/ysyx/ysyx-workbench/nemu/tools/gen-expr/build/input", "r");
//   if (fp == NULL) perror("test_expr error");

//   char *e = NULL;
//   word_t correct_res;
//   size_t len = 0;
//   ssize_t read;
//   bool success = false;

//   while (true) {
//     if(fscanf(fp, "%u ", &correct_res) == -1) break;
//     read = getline(&e, &len, fp);
//     e[read-1] = '\0';
//     printf("Evaluating: %s\n", e);
//     word_t res = expr(e, &success);
    
//     assert(success);
//     if (res != correct_res) {
//       puts(e);
//       printf("expected: %u, got: %u\n", correct_res, res);
//       assert(0);
//     }
//   }

//   fclose(fp);
//   if (e) free(e);

//   Log("expr test pass");
// }
