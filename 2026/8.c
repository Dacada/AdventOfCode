#include <aoclib.h>
#include <stdio.h>
#include <string.h>

struct parameters {
  char *seed;
  int seed_len;
  long pw_start;
  int pw_len;
};

static struct parameters parse_input(const char **input) {
  struct parameters p;

  aoc_expect_text(input, "Seed: ", 6);
  const char *start = *input;
  int len = 0;
  while (**input != '\n') {
    *input += 1;
    len += 1;
  }
  p.seed = aoc_malloc(len);
  p.seed_len = len;
  memcpy(p.seed, start, len);
  aoc_skip_space(input);

  aoc_expect_text(input, "Password start: ", 16);
  p.pw_start = aoc_parse_long(input);
  aoc_skip_space(input);

  aoc_expect_text(input, "Password length: ", 17);
  p.pw_len = aoc_parse_int(input);
  aoc_skip_space(input);

  ASSERT(**input == '\0', "junk at end of input");

  return p;
}

static int get_step(long at, int seed_len) {
  if (at < seed_len) {
    return 0;
  }

  return aoc_inverse_triangular_number(at - seed_len + 1, true);
}

static char offset(long at, const char *seed, int seed_len) {
  int step = get_step(at, seed_len);
  if (step == 0) {
    return seed[at];
  }

  int local_offset = at - aoc_triangular_number(step - 1) - seed_len;
  int reverse_local_offset = step - 1 - local_offset;
  int source_start = step - 1;
  int source_offset = source_start + reverse_local_offset;

  return offset(source_offset, seed, seed_len);
}

static void solution(struct parameters p, char *pw) {
  for (int n = 0; n < p.pw_len; n++) {
    pw[n] = offset(p.pw_start-1 + n, p.seed, p.seed_len);
  }
}

static void solution1(const char *input, char *const output) {
  struct parameters p = parse_input(&input);

  char pw[p.pw_len];
  solution(p, pw);

  snprintf(output, OUTPUT_BUFFER_SIZE, "%.*s", p.pw_len, pw);

  free(p.seed);
}

static void solution2(const char *input, char *const output) {
  struct parameters p = parse_input(&input);
  p.pw_start += 100000000000000LL;

  char pw[p.pw_len];
  solution(p, pw);

  snprintf(output, OUTPUT_BUFFER_SIZE, "%.*s", p.pw_len, pw);

  free(p.seed);
}

int main(int argc, char *argv[]) { return aoc_run(argc, argv, solution1, solution2); }
