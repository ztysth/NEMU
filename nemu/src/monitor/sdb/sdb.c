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

#include <isa.h>
#include <cpu/cpu.h>
#include <readline/readline.h>
#include <readline/history.h>
#include <utils.h>
#include <memory/paddr.h>
#include "sdb.h"

static int is_batch_mode = false;

void init_regex();
void init_wp_pool();

/* We use the `readline' library to provide more flexibility to read from stdin. */
static char* rl_gets() {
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


static int cmd_q(char *args) {
  nemu_state.state = NEMU_QUIT;
  return -1;
}

static int cmd_help(char *args);
static int cmd_si(char *args);
static int cmd_info(char *args);
static int cmd_x(char *args);
static int cmd_p(char *args);
static int cmd_w(char *args);
static int cmd_d(char *args);
extern void wp_display();

static struct {
  const char *name;
  const char *description;
  int (*handler) (char *);
} cmd_table [] = {
  { "help", "Display information about all supported commands", cmd_help },
  { "c", "Continue the execution of the program", cmd_c },
  { "q", "Exit NEMU", cmd_q },


  /* TODO: Add more commands */
  { "si", "Single step execution", cmd_si },
  { "info", "Show register state or watchpoint information", cmd_info },
  { "x", "Scan memory", cmd_x },
  { "p", "Evaluate expression", cmd_p },
  { "w", "Create watchpoint", cmd_w},
  { "d", "Delete watchpoint", cmd_d},

};

#define NR_CMD ARRLEN(cmd_table)

static int cmd_help(char *args) {
  /* extract the first argument */
  char *arg = strtok(NULL, " ");
  int i;

  if (arg == NULL) {
    /* no argument given */
    for (i = 0; i < NR_CMD; i ++) {
      printf("%s - %s\n", cmd_table[i].name, cmd_table[i].description);
    }
  }
  else {
    for (i = 0; i < NR_CMD; i ++) {
      if (strcmp(arg, cmd_table[i].name) == 0) {
        printf("%s - %s\n", cmd_table[i].name, cmd_table[i].description);
        return 0;
      }
    }
    printf("Unknown command '%s'\n", arg);
  }
  return 0;
}

static int cmd_si(char *args) {
  int steps = 1;
  
  if (args != NULL) {
    char *arg = strtok(args, " ");
    if (arg != NULL) {
      steps = 0;
      char *p = arg;
      while (*p >= '0' && *p <= '9') {
        steps = steps * 10 + (*p - '0');
        p++;
      }
      if (*p != '\0' || steps <= 0) {
        printf("Invalid step count: %s\n", arg);
        return 0;
      }
    }
  }
  
  cpu_exec(steps);
  return 0;
}

static int cmd_info(char *args) {
  if (args != NULL) {
    char *arg = strtok(args, " ");
    if (arg != NULL) {
      if (strcmp(arg, "r") == 0) {
        isa_reg_display();
        return 0;
      } else if (strcmp(arg, "w") == 0) {
        wp_display();
        return 0;
      } else {
        printf("Invalid argument: %s\n", arg);
        return 0;
      }
    }
  }else {
    printf("Usage: info r/w\n");
    return 0;
  }

  return 0;
}

static int cmd_x(char *args) {
  if (args == NULL) {
    printf("Usage: x N ADDRESS\n");
    return 0;
  }

  char *count_str = strtok(args, " ");
  char *addr_str = strtok(NULL, " ");
  
  if (count_str == NULL || addr_str == NULL) {
    printf("Usage: x N ADDRESS\n");
    return 0;
  }

  int count = 0;
  char *p = count_str;
  while (*p >= '0' && *p <= '9') {
    count = count * 10 + (*p - '0');
    p++;
  }
  if (*p != '\0' || count <= 0) {
    printf("Invalid count: %s\n", count_str);
    return 0;
  }

  uint32_t address = 0;
  p = addr_str;

  if (p[0] == '0' && (p[1] == 'x' || p[1] == 'X')) {
    p += 2;
  }

  while (*p != '\0') {
    char c = *p;
    uint32_t digit;
    
    if (c >= '0' && c <= '9') {
      digit = c - '0';
    } else if (c >= 'a' && c <= 'f') {
      digit = c - 'a' + 10;
    } else if (c >= 'A' && c <= 'F') {
      digit = c - 'A' + 10;
    } else {
      printf("Invalid address: %s\n", addr_str);
      return 0;
    }
    
    address = address * 16 + digit;
    p++;
  }

  for (int i = 0; i < count; i++) {
    uint32_t value;
    if (i % 4 == 0) {
      printf("\n0x%08x:", address + i * 4);
    }

    int ret = isa_mmu_check(address + i * 4, 4, 0);
    if (ret == 0) {
      value = paddr_read(address + i * 4, 4);
      printf(" %08x", value);
    } else {
      printf(" <invalid>");
    }
  }
  printf("\n");
  
  return 0;
}

static int cmd_p(char *args) {
  bool success;
  word_t result = expr(args, &success);
  if (success) {
    printf("%u\n", result);
  } else {
    printf("Invalid expression: %s\n", args);
  }
  return 0;
}

static int cmd_w(char *args) {
  if (args == NULL) {
    printf("Usage: w EXPR\n");
    return 0;
  }
  new_wp(args);
  return 0;
}

static int cmd_d(char *args) {
  if (args == NULL) {
    printf("Usage: d N\n");
    return 0;
  }
  char *endptr;
  long wp_num = strtol(args, &endptr, 10);
  if (*endptr != '\0' || wp_num < 0 || wp_num > 31) {
    printf("Invalid watchpoint number: %s\n", args);
    return 0;
  }
  free_wp((word_t)wp_num); 
  return 0;
}

void sdb_set_batch_mode() {
  is_batch_mode = true;
}

void sdb_mainloop() {
  if (is_batch_mode) {
    cmd_c(NULL);
    return;
  }

  for (char *str; (str = rl_gets()) != NULL; ) {
    char *str_end = str + strlen(str);

    /* extract the first token as the command */
    char *cmd = strtok(str, " ");
    if (cmd == NULL) { continue; }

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
    for (i = 0; i < NR_CMD; i ++) {
      if (strcmp(cmd, cmd_table[i].name) == 0) {
        if (cmd_table[i].handler(args) < 0) { return; }
        break;
      }
    }

    if (i == NR_CMD) { printf("Unknown command '%s'\n", cmd); }
  }
}

void init_sdb() {
  /* Compile the regular expressions. */
  init_regex();

  /* Initialize the watchpoint pool. */
  init_wp_pool();
}
