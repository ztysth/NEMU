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
#include <string.h>
#include <stdlib.h>
#include <memory/paddr.h>

/* We use the POSIX regex functions to process regular expressions.
 * Type 'man regex' for more information about POSIX regex functions.
 */
#include <regex.h>


word_t eval(int p, int q, bool *success);

enum {
  TK_NOTYPE = 256, TK_EQ, TK_LPAREN, TK_RPAREN, TK_NUM, TK_HNUM, TK_NEG, TK_REG, TK_DEREF, TK_NEQ, TK_AND

  /* TODO: Add more token types */

};

static struct rule {
  const char *regex;
  int token_type;
} rules[] = {

  /* TODO: Add more rules.
   * Pay attention to the precedence level of different rules.
   */

  {" +", TK_NOTYPE},    // spaces
  {"0[xX][0-9a-fA-F]+", TK_HNUM}, // hexadecimal integers
  {"[0-9]+", TK_NUM},   // decimal integers
  {"\\$[a-zA-Z0-9]+", TK_REG},  // register
  {"[a-zA-Z0-9]+", TK_REG},     // register
  {"\\+", '+'},         // plus
  {"-", '-'},           // minus
  {"\\*", '*'},         // multiply
  {"/", '/'},           // divide
  {"\\(", TK_LPAREN},   // left parenthesis
  {"\\)", TK_RPAREN},   // right parenthesis
  {"==", TK_EQ},        // equal
  {"!=", TK_NEQ},       // not equal
  {"&&", TK_AND},       // and
};

#define NR_REGEX ARRLEN(rules)

static regex_t re[NR_REGEX] = {};

/* Rules are used for many times.
 * Therefore we compile them only once before any usage.
 */
void init_regex() {
  int i;
  char error_msg[128];
  int ret;

  for (i = 0; i < NR_REGEX; i ++) {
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

static Token tokens[1000] __attribute__((used)) = {};
static int nr_token __attribute__((used))  = 0;

static bool make_token(char *e) {
  int position = 0;
  int i;
  regmatch_t pmatch;

  nr_token = 0;

  while (e[position] != '\0') {
    for (i = 0; i < NR_REGEX; i ++) {
      if (regexec(&re[i], e + position, 1, &pmatch, 0) == 0 && pmatch.rm_so == 0) {
        char *substr_start = e + position;
        int substr_len = pmatch.rm_eo;

        Log("match rules[%d] = \"%s\" at position %d with len %d: %.*s",
            i, rules[i].regex, position, substr_len, substr_len, substr_start);

        position += substr_len;

        /* TODO: Now a new token is recognized with rules[i]. Add codes
         * to record the token in the array `tokens'. For certain types
         * of tokens, some extra actions should be performed.
         */

        switch (rules[i].token_type) {
          case TK_NOTYPE:
            break;
          case '+':
            tokens[nr_token].type = rules[i].token_type;
            tokens[nr_token].str[0] = '\0';
            nr_token++;
            break;
          case '-':
            if (nr_token == 0 || (tokens[nr_token-1].type != TK_NUM && tokens[nr_token-1].type != TK_HNUM && tokens[nr_token-1].type != TK_REG && tokens[nr_token-1].type != TK_RPAREN)) {
                tokens[nr_token].type = TK_NEG;
            } else {
                tokens[nr_token].type = rules[i].token_type;
            }
            tokens[nr_token].str[0] = '\0';
            nr_token++;
            break;
          case '*':
            tokens[nr_token].type = rules[i].token_type;
            tokens[nr_token].str[0] = '\0';
            nr_token++;
            break;
          case '/':
          case TK_LPAREN:
          case TK_RPAREN:
          case TK_EQ:
          case TK_NEQ:
          case TK_AND:
            tokens[nr_token].type = rules[i].token_type;
            tokens[nr_token].str[0] = '\0';
            nr_token++;
            break;
          case TK_NUM:
            tokens[nr_token].type = TK_NUM;
            if (substr_len >= sizeof(tokens[nr_token].str)) {
              printf("Number token too long at position %d\n", position);
              return false;
            }
            strncpy(tokens[nr_token].str, substr_start, substr_len);
            tokens[nr_token].str[substr_len] = '\0';
            nr_token++;
            break;
          case TK_HNUM:
          case TK_REG:
            tokens[nr_token].type = rules[i].token_type;
            if (substr_len >= sizeof(tokens[nr_token].str)) {
              printf("Token too long at position %d\n", position);
              return false;
            }
            strncpy(tokens[nr_token].str, substr_start, substr_len);
            tokens[nr_token].str[substr_len] = '\0';
            nr_token++;
            break;
          default:
            assert(0);
        }

        break;
      }
    }

    if (i == NR_REGEX) {
      printf("no match at position %d\n%s\n%*.s^\n", position, e, position, "");
      return false;
    }
  }

  return true;
}

word_t expr(char *e, bool *success) {
  if (!make_token(e)) {
    *success = false;
    return 0;
  }

  /* TODO: Insert codes to evaluate the expression. */
  for (int i = 0; i < nr_token; i ++) {
  if (tokens[i].type == '*' && (i == 0 || tokens[i - 1].type == '+' || tokens[i - 1].type == '-' || tokens[i - 1].type == '*' || tokens[i - 1].type == '/') ) {
    tokens[i].type = TK_DEREF;
    }
  }
  
  return eval(0, nr_token - 1, success);
}

static bool check_parentheses(int p, int q) {
  if (tokens[p].type != TK_LPAREN || tokens[q].type != TK_RPAREN) {
    return false;
  }
  
  int count = 0;
  for (int i = p; i <= q; i++) {
    if (tokens[i].type == TK_LPAREN) {
      count++;
    } else if (tokens[i].type == TK_RPAREN) {
      count--;
    } if (count == 0) return i==q;
  }
  return false;
}

int operator_rule(int op_type) {
  switch (op_type) {
    case TK_AND:
      return 0;
    case TK_EQ:
    case TK_NEQ:
      return 1;
    case '+':
    case '-':
      return 2;
    case '*':
    case '/':
      return 3;
    case TK_NEG:
    case TK_DEREF:
      return 4;
    default:
      printf("Unknown operator type: %d\n", op_type);
      assert(0);
  }
}

word_t eval(int p, int q, bool *success) {
  *success = true;
  if (p > q) {
    /* Bad expression */
    *success = false;
    return 0;
  }
  else if (p == q) {
    /* Single token.
     * For now this token should be a number.
     * Return the value of the number.
     */
    if (tokens[p].type == TK_NUM) {
      return atoi(tokens[p].str);
    } else if (tokens[p].type == TK_HNUM) {
      return strtol(tokens[p].str, NULL, 16);
    } else if (tokens[p].type == TK_REG) {
      if (tokens[p].str[0] == '$') {
          return isa_reg_str2val(tokens[p].str + 1, success);
      } else {
          return isa_reg_str2val(tokens[p].str, success);
      }
    } else {
      *success = false;
      return 0;
    }
  }
  else if (check_parentheses(p, q) == true) {
    /* The expression is surrounded by a matched pair of parentheses.
     * If that is the case, just throw away the parentheses.
     */
    return eval(p + 1, q - 1, success);
  }
  else {
    int op = -1;
    int op_type = 0;
    int level = -1;
    int p_count = 0;
    for(int i = p; i <= q; i++) {
      if (tokens[i].type == TK_LPAREN) {
        p_count++;
      } else if (tokens[i].type == TK_RPAREN) {
        p_count--;
      }
      
      if (p_count == 0) {
        if (tokens[i].type == '+' || tokens[i].type == '-' || 
            tokens[i].type == '*' || tokens[i].type == '/' ||
            tokens[i].type == TK_EQ || tokens[i].type == TK_NEQ ||
            tokens[i].type == TK_AND || tokens[i].type == TK_NEG ||
            tokens[i].type == TK_DEREF) {
              int curr_level = operator_rule(tokens[i].type);
              if (op == -1 || curr_level <= level) {
                  level = curr_level;
                  op = i;
                  op_type = tokens[i].type;
              }
        }
      }
    }
    
    if (op == -1) {
      *success = false;
      return 0;
    }
    
    if (op_type == TK_NEG) {
        word_t val = eval(op + 1, q, success);
        if (!*success) {
            return 0;
        }
        return -val;
    }

    if (op_type == TK_DEREF) {
        word_t addr = eval(op + 1, q, success);
        if (!*success) {
            return 0;
        }
        return paddr_read(addr, 4);
    }

    if (op_type == TK_AND) {
        word_t val1 = eval(p, op - 1, success);
        if (!*success) {
            return 0;
        }
        if (val1 == 0) {
            return 0;
        }
        word_t val2 = eval(op + 1, q, success);
        if (!*success) {
            return 0;
        }
        return val1 && val2;
    }
    
    word_t val1 = eval(p, op - 1, success);
    if (!*success) {
      return 0;
    }
    word_t val2 = eval(op + 1, q, success);
    if (!*success) {
      return 0;
    }

    switch (op_type) {
      case '+': return val1 + val2;
      case '-': return val1 - val2;
      case '*': return val1 * val2;
      case '/': 
        if (val2 == 0) {
          printf("Division by zero error\n");
          *success = false;
          return 0;
        }
        return (sword_t)val1 / (sword_t)val2;;
      case TK_EQ: return val1 == val2;
      case TK_NEQ: return val1 != val2;
      default: 
        assert(0);
    }
  }
}
