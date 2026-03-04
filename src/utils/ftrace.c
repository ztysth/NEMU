#include <utils.h>
#include <common.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#define EI_NIDENT 16

typedef uint32_t Elf32_Addr;
typedef uint16_t Elf32_Half;
typedef uint32_t Elf32_Off;
typedef int32_t  Elf32_Sword;
typedef uint32_t Elf32_Word;

typedef struct {
  unsigned char e_ident[EI_NIDENT];
  Elf32_Half    e_type;
  Elf32_Half    e_machine;
  Elf32_Word    e_version;
  Elf32_Addr    e_entry;
  Elf32_Off     e_phoff;
  Elf32_Off     e_shoff;
  Elf32_Word    e_flags;
  Elf32_Half    e_ehsize;
  Elf32_Half    e_phentsize;
  Elf32_Half    e_phnum;
  Elf32_Half    e_shentsize;
  Elf32_Half    e_shnum;
  Elf32_Half    e_shstrndx;
} Elf32_Ehdr;

typedef struct {
  Elf32_Word sh_name;
  Elf32_Word sh_type;
  Elf32_Word sh_flags;
  Elf32_Addr sh_addr;
  Elf32_Off  sh_offset;
  Elf32_Word sh_size;
  Elf32_Word sh_link;
  Elf32_Word sh_info;
  Elf32_Word sh_addralign;
  Elf32_Word sh_entsize;
} Elf32_Shdr;

// 符号表
typedef struct {
  Elf32_Word st_name;
  Elf32_Addr st_value;
  Elf32_Word st_size;
  unsigned char st_info;
  unsigned char st_other;
  Elf32_Half st_shndx;
} Elf32_Sym;

// 符号类型
#define STT_NOTYPE  0
#define STT_OBJECT  1
#define STT_FUNC    2
#define STT_SECTION 3
#define STT_FILE    4

#define ELF32_ST_TYPE(i) ((i) & 0xf)

// 段类型
#define SHT_NULL     0
#define SHT_PROGBITS 1
#define SHT_SYMTAB   2
#define SHT_STRTAB   3
#define SHT_NOBITS   8

#define ELFMAG0 0x7f
#define ELFMAG1 'E'
#define ELFMAG2 'L'
#define ELFMAG3 'F'

static char *elf_file = NULL;
static Elf32_Sym *symtab = NULL;
static char *strtab = NULL;
static int symtab_count = 0;
static int strtab_size = 0;

// Ftrace state
static int call_depth = 0;
static vaddr_t call_stack[64];  // Function call stack
static const char *current_func = "???";
static int func_depth_map[64];  // Function depth mapping

// 读取ELF文件
static bool init_ftrace_from_elf(const char *filename) {
  if (filename == NULL) {
    return false;
  }

  FILE *fp = fopen(filename, "rb");
  if (fp == NULL) {
    Log("Failed to open ELF file: %s", filename);
    return false;
  }

  // 读取ELF头
  Elf32_Ehdr ehdr;
  if (fread(&ehdr, sizeof(ehdr), 1, fp) != 1) {
    Log("Failed to read ELF header");
    fclose(fp);
    return false;
  }

  // 确认魔数
  if (ehdr.e_ident[0] != ELFMAG0 || ehdr.e_ident[1] != ELFMAG1 ||
      ehdr.e_ident[2] != ELFMAG2 || ehdr.e_ident[3] != ELFMAG3) {
    Log("Invalid ELF file");
    fclose(fp);
    return false;
  }

  Elf32_Shdr *shdr = malloc(ehdr.e_shnum * sizeof(Elf32_Shdr));
  if (shdr == NULL) {
    Log("Failed to allocate memory for section headers");
    fclose(fp);
    return false;
  }

  fseek(fp, ehdr.e_shoff, SEEK_SET);
  if (fread(shdr, sizeof(Elf32_Shdr), ehdr.e_shnum, fp) != ehdr.e_shnum) {
    Log("Failed to read section headers");
    free(shdr);
    fclose(fp);
    return false;
  }

  // 定位符号表和字符表
  Elf32_Shdr *symtab_shdr = NULL;
  Elf32_Shdr *strtab_shdr = NULL;

  for (int i = 0; i < ehdr.e_shnum; i++) {
    if (shdr[i].sh_type == SHT_SYMTAB) {
      symtab_shdr = &shdr[i];
      if (shdr[i].sh_link < ehdr.e_shnum) {
        strtab_shdr = &shdr[shdr[i].sh_link];
      }
      break;
    }
  }

  if (symtab_shdr == NULL || strtab_shdr == NULL) {
    Log("Symbol table or string table not found in ELF file");
    free(shdr);
    fclose(fp);
    return false;
  }

  // 符号表内查找
  symtab_count = symtab_shdr->sh_size / sizeof(Elf32_Sym);
  symtab = malloc(symtab_shdr->sh_size);
  if (symtab == NULL) {
    Log("Failed to allocate memory for symbol table");
    free(shdr);
    fclose(fp);
    return false;
  }

  fseek(fp, symtab_shdr->sh_offset, SEEK_SET);
  if (fread(symtab, sizeof(Elf32_Sym), symtab_count, fp) != symtab_count) {
    Log("Failed to read symbol table");
    free(symtab);
    free(shdr);
    fclose(fp);
    return false;
  }

  // 字符表内查找
  strtab_size = strtab_shdr->sh_size;
  strtab = malloc(strtab_size);
  if (strtab == NULL) {
    Log("Failed to allocate memory for string table");
    free(symtab);
    free(shdr);
    fclose(fp);
    return false;
  }

  fseek(fp, strtab_shdr->sh_offset, SEEK_SET);
  if (fread(strtab, 1, strtab_size, fp) != strtab_size) {
    Log("Failed to read string table");
    free(symtab);
    free(strtab);
    free(shdr);
    fclose(fp);
    return false;
  }

  free(shdr);
  fclose(fp);
  
  elf_file = strdup(filename);
  Log("Ftrace initialized with ELF file: %s, %d symbols loaded", filename, symtab_count);
  return true;
}

const char *ftrace_func_name(vaddr_t addr) {
  if (symtab == NULL || strtab == NULL) {
    return "???";
  }

  for (int i = 0; i < symtab_count; i++) {
    Elf32_Sym *sym = &symtab[i];
    unsigned char type = ELF32_ST_TYPE(sym->st_info);

    if (type == STT_FUNC && sym->st_name != 0) {
      if (addr >= sym->st_value && addr < sym->st_value + sym->st_size) {
        if (sym->st_name < strtab_size) {
          return &strtab[sym->st_name];
        }
      }
    }
  }

  return "???";
}

static void print_indent(int depth) {
  for (int i = 0; i < depth; i++) {
    printf("  ");
  }
}

void ftrace_call(vaddr_t pc, vaddr_t target) {
  if (symtab == NULL || strtab == NULL) {
    return;
  }

  const char *caller_func = ftrace_func_name(pc);
  const char *callee_func = ftrace_func_name(target);

  current_func = caller_func;

  printf("0x%08x: ", pc);
  print_indent(call_depth);
  printf("call [%s@0x%08x]\n", callee_func, target);

  if (call_depth < 64) {
    call_stack[call_depth] = pc;
    func_depth_map[call_depth] = call_depth;
    call_depth++;
  }
}

void ftrace_ret(vaddr_t pc) {
  if (symtab == NULL || strtab == NULL) {
    return;
  }

  const char *func_name = ftrace_func_name(pc);
  if (call_depth > 0) {
    call_depth--;
  }
  printf("0x%08x: ", pc);
  print_indent(call_depth);
  printf("ret  [%s]\n", func_name);

  if (call_depth > 0) {
    current_func = ftrace_func_name(call_stack[call_depth - 1]);
  } else {
    current_func = "???";
  }
}

int ftrace_depth(void) {
  return call_depth;
}

void init_ftrace(const char *elf_filename) {
  if (elf_filename != NULL) {
    init_ftrace_from_elf(elf_filename);
  }
}

// 回收ftrace创建的资源
void cleanup_ftrace(void) {
  if (symtab != NULL) {
    free(symtab);
    symtab = NULL;
  }
  if (strtab != NULL) {
    free(strtab);
    strtab = NULL;
  }
  if (elf_file != NULL) {
    free(elf_file);
    elf_file = NULL;
  }
  symtab_count = 0;
  strtab_size = 0;
}
