#include <aoclib.h>
#include <ctype.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

typedef int position_id;
#define instruction_id_base ('Z'-'A'+1)

static position_id parse_instruction_id(const char **input) {
  position_id id = 0;
  ASSERT(isupper(**input), "parse error, expected uppercase letter, got %c", **input);

  while (isupper(**input)) {
    int digit = **input - 'A' + 1;
    id *= instruction_id_base;
    id += digit;
    *input += 1;
  }

  return id;
}

/* static void print_instruction_id(position_id id) { */
/*   ASSERT(id != 0, "invalid instruction id"); */

/*   id--; */

/*   if (id >= instruction_id_base) */
/*     print_instruction_id(id / instruction_id_base); */

/*   char digit = 'A' + id % instruction_id_base; */
/*   fprintf(stderr, "%c", digit); */
/* } */

static int cmp_instr_id(const void *va, const void *vb) {
  const position_id *a = va;
  const position_id *b = vb;

  return *a - *b;
}

enum instruction_type {
  INSTRUCTION_SET,
  INSTRUCTION_TRANSLATE,
  INSTRUCTION_MIDPOINT,
};

struct instruction {
  position_id id;
  enum instruction_type type;
  position_id dependency1;
  position_id dependency2;
  int argument1;
  int argument2;
};

static bool parse_instruction(const char **input, void *generic_return) {
  if (**input == '\0') {
    return false;
  }

  struct instruction *instr = generic_return;
  instr->id = parse_instruction_id(input);
  aoc_expect_text(input, " is ", 4);

  if (**input == 'a') {
    instr->type = INSTRUCTION_SET;
    aoc_expect_text(input, "at ", 3);
    instr->argument1 = aoc_parse_int(input);
    aoc_expect_char(input, ',');
    instr->argument2 = aoc_parse_int(input);
  } else if (**input == 'b') {
    instr->type = INSTRUCTION_MIDPOINT;
    aoc_expect_text(input, "between ", 8);
    instr->dependency1 = parse_instruction_id(input);
    aoc_expect_text(input, " and ", 5);
    instr->dependency2 = parse_instruction_id(input);
  } else {
    instr->type = INSTRUCTION_TRANSLATE;
    instr->argument1 = aoc_parse_signed_int(input);
    aoc_expect_char(input, ',');
    instr->argument2 = aoc_parse_signed_int(input);
    aoc_expect_text(input, " from ", 6);
    instr->dependency1 = parse_instruction_id(input);
  }

  aoc_skip_space(input);
  return true;
}

/* static void print_instruction(struct instruction instr) { */
/*   print_instruction_id(instr.id); */
/*   fprintf(stderr, " is "); */
/*   switch (instr.type) { */
/*   case INSTRUCTION_SET: */
/*     fprintf(stderr, "at %d,%d", instr.argument1, instr.argument2); */
/*     break; */
/*   case INSTRUCTION_TRANSLATE: */
/*     fprintf(stderr, "%d,%d from ", instr.argument1, instr.argument2); */
/*     print_instruction_id(instr.dependency1); */
/*     break; */
/*   case INSTRUCTION_MIDPOINT: */
/*     fprintf(stderr, "between "); */
/*     print_instruction_id(instr.dependency1); */
/*     fprintf(stderr, " and "); */
/*     print_instruction_id(instr.dependency2); */
/*     break; */
/*   default: */
/*     FAIL("bad instr %d", instr.type); */
/*   } */
/*   fprintf(stderr, "\n"); */
/* } */

static position_id *get_positions(struct instruction *instructions, int instr_len, int *poss_len) {
  struct aoc_dynarr positions;
  aoc_dynarr_init(&positions, sizeof(position_id), 128);
  for (int i = 0; i < instr_len; i++) {
    struct instruction instr = instructions[i];
    position_id *p = aoc_dynarr_grow(&positions, 1);
    *p = instr.id;
    if (instr.type == INSTRUCTION_TRANSLATE || instr.type == INSTRUCTION_MIDPOINT) {
      p = aoc_dynarr_grow(&positions, 1);
      *p = instr.dependency1;
      if (instr.type == INSTRUCTION_MIDPOINT) {
        p = aoc_dynarr_grow(&positions, 1);
        *p = instr.dependency2;
      }
    }
  }
  qsort(positions.data, positions.len, positions.size, cmp_instr_id);

  position_id *poss = positions.data;
  int j = 0;
  for (int i = 0; i < positions.len; i++) {
    if (j == 0 || poss[i] != poss[j - 1]) {
      poss[j++] = poss[i];
    }
  }
  *poss_len = j;
  return poss;
}

static int get_idx(const position_id *positions, int len, position_id pos) {
  int idx = aoc_lower_bound(&pos, positions, len,
                            sizeof(*positions), cmp_instr_id);
  ASSERT(idx < len && positions[idx] == pos, "not found");
  return idx;
}

static void solution(const char *input, char *const output, const char *thing) {
  int instr_len;
  struct instruction *instructions = aoc_parse_sequence(&input, &instr_len, sizeof(*instructions), 128, parse_instruction);

  int poss_len;
  position_id *positions = get_positions(instructions, instr_len, &poss_len);

  int m = instr_len;
  int n = poss_len;

  int64_t *A_x = aoc_malloc(m * (n+1) * sizeof(*A_x));
  int64_t *x_x = aoc_malloc(n * sizeof(*x_x));

  int64_t *A_y = aoc_malloc(m * (n+1) * sizeof(*A_y));
  int64_t *x_y = aoc_malloc(n * sizeof(*x_y));

  int64_t *V = aoc_malloc(n * n * sizeof(*V));

  bool *unique_x = aoc_malloc(n * sizeof(unique_x));
  bool *unique_y = aoc_malloc(n * sizeof(unique_y));

  memset(A_x, 0, m * (n + 1) * sizeof(*A_x));
  memset(A_y, 0, m * (n + 1) * sizeof(*A_y));

  for (int i = 0; i < instr_len; i++) {
    struct instruction instr = instructions[i];
    int idx_id = get_idx(positions, poss_len, instr.id);
    int A_idx_coeff = AOC_2D_IDX(idx_id, i, n+1);
    int A_idx_rhs = AOC_2D_IDX(n, i, n + 1);

    switch (instr.type) {
    case INSTRUCTION_SET: {
      A_x[A_idx_coeff] = 1;
      A_y[A_idx_coeff] = 1;
      A_x[A_idx_rhs] = 2 * instr.argument1;
      A_y[A_idx_rhs] = 2 * instr.argument2;
      break;
    }
    case INSTRUCTION_TRANSLATE: {
      int idx_dep1 = get_idx(positions, poss_len, instr.dependency1);
      int A_idx_dep1 = AOC_2D_IDX(idx_dep1, i, n + 1);
      A_x[A_idx_coeff] = 1;
      A_y[A_idx_coeff] = 1;
      A_x[A_idx_dep1] = -1;
      A_y[A_idx_dep1] = -1;
      A_x[A_idx_rhs] = 2 * instr.argument1;
      A_y[A_idx_rhs] = 2 * instr.argument2;
      break;
    }
    case INSTRUCTION_MIDPOINT: {
      int idx_dep1 = get_idx(positions, poss_len, instr.dependency1);
      int idx_dep2 = get_idx(positions, poss_len, instr.dependency2);
      int A_idx_dep1 = AOC_2D_IDX(idx_dep1, i, n + 1);
      int A_idx_dep2 = AOC_2D_IDX(idx_dep2, i, n + 1);
      A_x[A_idx_coeff] = 2;
      A_y[A_idx_coeff] = 2;
      A_x[A_idx_dep1] = -1;
      A_y[A_idx_dep1] = -1;
      A_x[A_idx_dep2] = -1;
      A_y[A_idx_dep2] = -1;
      break;
    }
    }
  }

  int res;
  res = aoc_linalg(m, n, A_x, x_x, V, unique_x);
  ASSERT(res >= 0, "not solved %d", res);
  res = aoc_linalg(m, n, A_y, x_y, V, unique_y);
  ASSERT(res >= 0, "not solved %d", res);

  position_id target = parse_instruction_id(&thing);
  int target_idx = get_idx(positions, poss_len, target);

  ASSERT(unique_x[target_idx], "not unique");
  ASSERT(unique_y[target_idx], "not unique");

  snprintf(output, OUTPUT_BUFFER_SIZE, "%ld,%ld", x_x[target_idx] / 2, x_y[target_idx] / 2);

  free(A_x);
  free(A_y);
  free(x_x);
  free(x_y);
  free(V);
  free(unique_x);
  free(unique_y);
  free(positions);
  free(instructions);
}

static void solution1(const char *input, char *const output) {
  solution(input, output, "SHOVEL");
}

static void solution2(const char *input, char *const output) {
  solution(input, output, "X");
}

int main(int argc, char *argv[]) { return aoc_run(argc, argv, solution1, solution2); }
