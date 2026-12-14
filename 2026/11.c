#include <aoclib.h>
#include <stdio.h>
#include <string.h>

//#define VERBOSE

enum instruction_type {
  INSTRUCTION_TYPE_ADD,
  INSTRUCTION_TYPE_SUBTRACT,
};

enum instruction_condition {
  CONDITION_NONE,
  CONDITION_ACC_LESSER_THAN,
  CONDITION_ACC_GREATER_THAN,
};

struct instruction {
  enum instruction_type type;
  long operand;
  enum instruction_condition cond;
  long comparison;
};

static bool parse_instruction(const char **input, void *gres) {
  struct instruction *res = gres;
  if (**input == '\0') {
    return false;
  }

  aoc_expect_text(input, "acc = ", 6);
  if (**input == 'a') {
    res->type = INSTRUCTION_TYPE_ADD;
    aoc_expect_text(input, "acc + ", 6);
    res->operand = aoc_parse_signed_long(input);
  } else {
    res->type = INSTRUCTION_TYPE_SUBTRACT;
    res->operand = aoc_parse_signed_long(input);
    aoc_expect_text(input, " - acc", 6);
  }
  while (**input == ' ') {
    *input += 1;
  }

  if (**input == '\n') {
    aoc_skip_space(input);
    res->cond = CONDITION_NONE;
    return true;
  }

  aoc_expect_text(input, "if acc ", 7);
  if (**input == '<') {
    res->cond = CONDITION_ACC_LESSER_THAN;
    *input += 1;
  } else {
    res->cond = CONDITION_ACC_GREATER_THAN;
    aoc_expect_char(input, '>');
  }
  aoc_skip_space(input);
  res->comparison = aoc_parse_signed_long(input);
  aoc_skip_space(input);
  return true;
}

__attribute__((const))
static long apply(long acc, struct instruction instr) {
  switch (instr.cond) {
  case CONDITION_NONE:
    break;
  case CONDITION_ACC_LESSER_THAN:
    if (acc >= instr.comparison) {
      return acc;
    }
    break;
  case CONDITION_ACC_GREATER_THAN:
    if (acc <= instr.comparison) {
      return acc;
    }
    break;
  default:
    FAIL("bad cond %d", instr.cond);
  }

  switch (instr.type) {
  case INSTRUCTION_TYPE_ADD:
    return acc + instr.operand;
  case INSTRUCTION_TYPE_SUBTRACT:
    return instr.operand - acc;
  default:
    FAIL("bad type %d", instr.type);
  }
}

static void solution1(const char *input, char *const output) {
  int len;
  struct instruction *instructions = aoc_parse_sequence(&input, &len, sizeof(*instructions), 128, parse_instruction);

  long acc = 2026;
  for (int i = 0; i < len; i++) {
    acc = apply(acc, instructions[i]);
  }

  snprintf(output, OUTPUT_BUFFER_SIZE, "%ld", acc);

  free(instructions);
}

struct range {
  // [from, to)
  long from;
  long to;
};

__attribute__((const))
static struct range reverse_apply(struct range acc, struct instruction instr) {
  switch (instr.type) {
  case INSTRUCTION_TYPE_ADD:
    // x + operand = acc -> x = acc - operand
    return (struct range){
        .from = acc.from - instr.operand,
        .to = acc.to - instr.operand,
    };
  case INSTRUCTION_TYPE_SUBTRACT:
    // operand - x = acc -> x = operand - acc
    return (struct range){
        .from = instr.operand - acc.to + 1,
        .to = instr.operand - acc.from + 1,
    };
  default:
    FAIL("bad type %d", instr.type);
  }
}

#define CLAMP(value, min, max) AOC_MAX(AOC_MIN(value, max), min)

static void condition(struct range acc, struct instruction instr, struct range *valid, struct range *invalid) {
  struct range *first;
  struct range *second;
  long split;
  switch (instr.cond) {
  case CONDITION_ACC_GREATER_THAN:
    split = CLAMP(instr.comparison + 1, acc.from, acc.to);
    first = invalid;
    second = valid;
    break;
  case CONDITION_ACC_LESSER_THAN:
    split = CLAMP(instr.comparison, acc.from, acc.to);
    first = valid;
    second = invalid;
    break;
  case CONDITION_NONE:
    FAIL("bad call");
  default:
    FAIL("bad cond %d", instr.cond);
  }

  first->from = acc.from;
  first->to = split;
  second->from = split;
  second->to = acc.to;
}

static int range_lower_bound_cmp(const void *key, const void *elem) {
  const struct range *acc = key;
  const struct range *candidate = elem;
  return (acc->from > candidate->to) - (acc->from < candidate->to);
}

static void add_to_set(struct aoc_dynarr *set, struct range acc) {
  if (acc.from == acc.to) {
    return;
  }

  size_t i = aoc_lower_bound(&acc, set->data, set->len, sizeof(struct range), range_lower_bound_cmp);

  size_t j = i;

  while (j < (size_t)set->len) {
    struct range candidate = AOC_DYNARR_IDX(*set, j, struct range);

    if (candidate.from > acc.to) {
      break;
    }

    acc.from = AOC_MIN(acc.from, candidate.from);
    acc.to = AOC_MAX(acc.to, candidate.to);

    j++;
  }

  size_t old_len = set->len;
  size_t new_len = old_len - (j - i) + 1;

  aoc_dynarr_ensure_capacity(set, new_len);

  if (j < old_len && j != i + 1) {
    struct range *ranges = set->data;
    memmove(ranges + i + 1, ranges + j, (old_len - j) * sizeof(*ranges));
  }

  set->len = new_len;
  AOC_DYNARR_IDX(*set, i, struct range) = acc;
}

static void deduce(struct aoc_dynarr *set, struct instruction instr, struct aoc_dynarr *scratch) {
#ifdef VERBOSE
  switch (instr.type) {
  case INSTRUCTION_TYPE_ADD:
    fprintf(stderr, "acc = acc + %ld", instr.operand);
    break;
  case INSTRUCTION_TYPE_SUBTRACT:
    fprintf(stderr, "acc = %ld - acc", instr.operand);
    break;
  default:
    FAIL("bad type %d", instr.type);
  }

  switch (instr.cond) {
  case CONDITION_NONE:
    fprintf(stderr, "\n");
    break;
  case CONDITION_ACC_LESSER_THAN:
    fprintf(stderr, " if acc < %ld\n", instr.comparison);
    break;
  case CONDITION_ACC_GREATER_THAN:
    fprintf(stderr, " if acc > %ld\n", instr.comparison);
    break;
  default:
    FAIL("bad cond %d", instr.cond);
  }
#endif

  if (instr.cond == CONDITION_NONE) {
    for (int i = 0; i < set->len; i++) {
      struct range *ptr = AOC_DYNARR_PTR(*set, i, struct range);
      *ptr = reverse_apply(*ptr, instr);
    }
#ifdef VERBOSE
    goto end;
#else
    return;
#endif
  }

  aoc_dynarr_truncate(scratch);
  for (int i = 0; i < set->len; i++) {
    struct range curr = AOC_DYNARR_IDX(*set, i, struct range);

#ifdef VERBOSE
    fprintf(stderr, "| skip %ld..%ld ? => %ld..%ld %c %ld ? => ", curr.from, curr.to, curr.from, curr.to, "?<>"[instr.cond], instr.operand);
#endif

    struct range meets_condition, fails_condition;
    condition(curr, instr, &meets_condition, &fails_condition);

#ifdef VERBOSE
    fprintf(stderr, "[skips (added to set) %ld..%ld] ", fails_condition.from, fails_condition.to);
#endif
    add_to_set(scratch, fails_condition);

#ifdef VERBOSE
    fprintf(stderr, "[does not skip (not added to set) %ld..%ld]\n", meets_condition.from, meets_condition.to);
#endif

#ifdef VERBOSE
    switch (instr.type) {
    case INSTRUCTION_TYPE_ADD:
      fprintf(stderr, "| acc + %ld = %ld..%ld => ", instr.operand, curr.from, curr.to);
      break;
    case INSTRUCTION_TYPE_SUBTRACT:
      fprintf(stderr, "| %ld - acc = %ld..%ld => ", instr.operand, curr.from, curr.to);
    }
#endif

    struct range derived = reverse_apply(curr, instr);

#ifdef VERBOSE
    fprintf(stderr, "acc = %ld..%ld => %ld..%ld %c %ld ? => ", derived.from, derived.to, derived.from, derived.to, "?<>"[instr.cond], instr.operand);
#endif

    struct range derived_meets_condition, derived_fails_condition;
    condition(derived, instr, &derived_meets_condition, &derived_fails_condition);

#ifdef VERBOSE
    fprintf(stderr, "[ok to not skip (add to set) %ld..%ld] ", derived_meets_condition.from, derived_meets_condition.to);
#endif
    add_to_set(scratch, derived_meets_condition);

#ifdef VERBOSE
    fprintf(stderr, "[impossible to not skip (not add to set) %ld..%ld]\n", derived_fails_condition.from, derived_fails_condition.to);
#endif
  }

  struct aoc_dynarr tmp = *set;
  *set = *scratch;
  *scratch = tmp;

#ifdef VERBOSE
end:
  fprintf(stderr, "candidate set: ");
  for (int i = 0; i < set->len; i++) {
    struct range r = AOC_DYNARR_IDX(*set, i, struct range);
    fprintf(stderr, "%ld..%ld, ", r.from, r.to);
  }
  fprintf(stderr, "\n");
#endif
}

static long range_set_size(const struct aoc_dynarr *set) {
  long total = 0;
  for (int i = 0; i < set->len; i++) {
    struct range r = AOC_DYNARR_IDX(*set, i, struct range);
    total += r.to - r.from;
  }
  return total;
}

static void solution2(const char *input, char *const output) {
  int len;
  struct instruction *instructions = aoc_parse_sequence(&input, &len, sizeof(*instructions), 128, parse_instruction);

  struct aoc_dynarr candidate_set;
  aoc_dynarr_init(&candidate_set, sizeof(struct range), 128);
  *(struct range *)aoc_dynarr_grow(&candidate_set, 1) = (struct range){.from = 2026, .to = 2027};

  struct aoc_dynarr scratch;
  aoc_dynarr_init(&scratch, sizeof(struct range), 128);

  for (int i = len - 1; i >= 0; i--) {
    DBG("%d/%d: %ld (%d ranges)", len - i - 1, len, range_set_size(&candidate_set), candidate_set.len);
    deduce(&candidate_set, instructions[i], &scratch);
  }

  snprintf(output, OUTPUT_BUFFER_SIZE, "%ld", range_set_size(&candidate_set));

  free(instructions);
  aoc_dynarr_free(&candidate_set);
  aoc_dynarr_free(&scratch);
}

int main(int argc, char *argv[]) { return aoc_run(argc, argv, solution1, solution2); }
