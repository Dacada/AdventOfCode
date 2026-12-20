#include <aoclib.h>
#include <stdio.h>

static bool parse_int(const char **input, void *vval) {
  int *val = vval;
  if (**input == '\0') {
    return false;
  }
  *val = aoc_parse_signed_int(input);
  aoc_skip_space(input);
  return true;
}

static inline bool simulate1(int *instrs, int len) {
  static int pc = 0;
  int jump = instrs[pc];
  instrs[pc]++;
  pc += jump;
  return pc < len;
}

static inline bool simulate2(int *instrs, int len) {
  static int pc = 0;
  int jump = instrs[pc];
  if (jump >= 3) {
    instrs[pc]--;
  } else {
    instrs[pc]++;
  }
  pc += jump;
  return pc < len;
}

#define SOLUTION(n)                                                                                                    \
  static void solution##n(const char *input, char *const output) {                                                     \
    int len;                                                                                                           \
    int *instrs = aoc_parse_sequence(&input, &len, sizeof(int), 128, parse_int);                                       \
                                                                                                                       \
    int count = 0;                                                                                                     \
    while (simulate##n(instrs, len)) {                                                                                 \
      count++;                                                                                                         \
    }                                                                                                                  \
                                                                                                                       \
    snprintf(output, OUTPUT_BUFFER_SIZE, "%d", count + 1);                                                             \
    free(instrs);                                                                                                      \
  }

SOLUTION(1)
SOLUTION(2)

int main(int argc, char *argv[]) { return aoc_run(argc, argv, solution1, solution2); }
