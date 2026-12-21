#include <aoclib.h>
#include <stdint.h>
#include <stdio.h>

enum condition_type {
  COND_GT,
  COND_LT,
  COND_GE,
  COND_LE,
  COND_EQ,
  COND_NE,
};

static enum condition_type parse_cond_type(const char **input) {
  switch (**input) {
  case '=':
    *input += 1;
    aoc_expect_char(input, '=');
    return COND_EQ;
  case '!':
    *input += 1;
    aoc_expect_char(input, '=');
    return COND_NE;
  case '<':
    *input += 1;
    if (**input == '=') {
      *input += 1;
      return COND_LE;
    } else {
      return COND_LT;
    }
  case '>':
    *input += 1;
    if (**input == '=') {
      *input += 1;
      return COND_GE;
    } else {
      return COND_GT;
    }
  }

  FAIL("parse error");
}

enum operation_type {
  OP_INC,
  OP_DEC,
};

static enum operation_type parse_op_type(const char **input) {
  switch (**input) {
  case 'i':
    aoc_expect_text(input, "inc", 3);
    return OP_INC;
  case 'd':
    aoc_expect_text(input, "dec", 3);
    return OP_DEC;
  }

  FAIL("parse error");
}

struct condition {
  enum condition_type type;
  uint64_t register_id;
  int value;
};

struct operation {
  enum operation_type type;
  uint64_t register_id;
  int value;
};

struct instruction {
  struct operation op;
  struct condition cond;
};

static bool parse_instr(const char **input, void *val) {
  struct instruction *instr = val;
  if (**input == '\0') {
    return false;
  }

  instr->op.register_id = aoc_parse_bijective_base26(input, 'a');
  aoc_skip_space(input);
  instr->op.type = parse_op_type(input);
  aoc_skip_space(input);
  instr->op.value = aoc_parse_signed_int(input);
  aoc_skip_space(input);
  aoc_expect_text(input, "if", 2);
  aoc_skip_space(input);
  instr->cond.register_id = aoc_parse_bijective_base26(input, 'a');
  aoc_skip_space(input);
  instr->cond.type = parse_cond_type(input);
  aoc_skip_space(input);
  instr->cond.value = aoc_parse_signed_int(input);
  aoc_skip_space(input);

  return true;
}

struct reg {
  uint64_t id;
  int value;
};

static bool evaluate(const struct condition *cond, const struct reg *reg) {
  switch (cond->type) {
  case COND_EQ:
    return reg->value == cond->value;
  case COND_NE:
    return reg->value != cond->value;
  case COND_GE:
    return reg->value >= cond->value;
  case COND_GT:
    return reg->value > cond->value;
  case COND_LE:
    return reg->value <= cond->value;
  case COND_LT:
    return reg->value < cond->value;
  }

  FAIL("bad cond");
}

static void operate(const struct operation *op, struct reg *reg) {
  switch (op->type) {
  case OP_INC:
    reg->value += op->value;
    return;
  case OP_DEC:
    reg->value -= op->value;
    return;
  }

  FAIL("bad op");
}

static void run(struct instruction *instrs, int len, struct aoc_dynarr *regs, int *max) {
  for (int i = 0; i < len; i++) {
    struct reg cond_reg;
    if (!aoc_sorted_dynarr_try_get_const(regs, &instrs[i].cond.register_id, &cond_reg, aoc_cmp_u64)) {
      cond_reg.value = 0;
    }

    if (!evaluate(&instrs[i].cond, &cond_reg)) {
      continue;
    }

    void *tmp;
    bool found = aoc_sorted_dynarr_get_or_insert(regs, &instrs[i].op.register_id, &tmp, aoc_cmp_u64);
    struct reg *op_reg = tmp;
    if (!found) {
      op_reg->id = instrs[i].op.register_id;
      op_reg->value = 0;
    }

    operate(&instrs[i].op, op_reg);
    if (op_reg->value > *max) {
      *max = op_reg->value;
    }
  }
}

static void solution(const char *input, char *const output, int part) {
  int len;
  struct instruction *instrs = aoc_parse_sequence(&input, &len, sizeof(*instrs), 128, parse_instr);

  struct aoc_dynarr regs;
  aoc_dynarr_init(&regs, sizeof(struct reg), 128);

  int max;

  run(instrs, len, &regs, &max);

  if (part == 1) {
    max = 0;
    for (int i = 0; i < regs.len; i++) {
      int n = AOC_DYNARR_IDX(regs, i, struct reg).value;
      if (n > max) {
        max = n;
      }
    }
  }

  snprintf(output, OUTPUT_BUFFER_SIZE, "%d", max);

  free(instrs);
  aoc_dynarr_free(&regs);
}

static void solution1(const char *input, char *const output) { solution(input, output, 1); }
static void solution2(const char *input, char *const output) { solution(input, output, 2); }

int main(int argc, char *argv[]) { return aoc_run(argc, argv, solution1, solution2); }
