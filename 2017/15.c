#include <aoclib.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static void parse_input(const char **input, uint64_t *a, uint64_t *b) {
  const char *sA = "Generator A starts with ";
  aoc_expect_text(input, sA, strlen(sA));
  *a = aoc_parse_int(input);

  aoc_expect_char(input, '\n');

  const char *sB = "Generator B starts with ";
  aoc_expect_text(input, sB, strlen(sB));
  *b = aoc_parse_int(input);
}

static void solution1(const char *input, char *const output) {
  uint64_t a, b;
  parse_input(&input, &a, &b);

  int res = 0;
  for (int i = 0; i < 40000000; i++) {
    a *= 16807;
    a %= 2147483647;
    ASSERT(a < UINT32_MAX, "impossible");

    b *= 48271;
    b %= 2147483647;
    ASSERT(b < UINT32_MAX, "impossible");

    if ((a & 0xFFFF) == (b & 0xFFFF)) {
      res += 1;
    }
  }

  snprintf(output, OUTPUT_BUFFER_SIZE, "%d", res);
}

static void solution2(const char *input, char *const output) {
  uint64_t a, b;
  parse_input(&input, &a, &b);

  int res = 0;
  for (int i = 0; i < 5000000; i++) {
    do {
      a *= 16807;
      a %= 2147483647;
      ASSERT(a < UINT32_MAX, "impossible");
    } while (a % 4 != 0);

    do {
      b *= 48271;
      b %= 2147483647;
      ASSERT(b < UINT32_MAX, "impossible");
    } while (b % 8 != 0);

    if ((a & 0xFFFF) == (b & 0xFFFF)) {
      res += 1;
    }
  }

  snprintf(output, OUTPUT_BUFFER_SIZE, "%d", res);
}

int main(int argc, char *argv[]) { return aoc_run(argc, argv, solution1, solution2); }
