#include <aoclib.h>
#include <stdint.h>
#include <stdio.h>

static bool parse_int(const char **input, void *vval) {
  int *val = vval;
  if (**input == '\0') {
    return false;
  }
  *val = aoc_parse_int(input);
  aoc_skip_space(input);
  return true;
}

#define SHIFT(i) (4 * (i))

static uint64_t encode(const int *banks, int len) {
  ASSERT(len == 16, "bad len");

  uint64_t val = 0;
  for (int i = 0; i < 16; i++) {
    int n = banks[i];
    ASSERT(n >= 0 && n < 16, "bad bank");

    val |= (uint64_t)n << SHIFT(i);
  }

  return val;
}

#define MASK(i) ((((uint64_t)1 << 4) - 1) << (SHIFT(i)))

static uint64_t redistribute(uint64_t banks) {
  // find largest value
  unsigned best = 0;
  unsigned best_i = 0;
  for (unsigned i = 0; i < 16; i++) {
    uint64_t val = (banks & MASK(i)) >> SHIFT(i);
    if (val > best) {
      best = val;
      best_i = i;
    }
  }

  // zero largest value
  banks &= ~MASK(best_i);

  // redistribute largest value
  while (best > 0) {
    best_i = (best_i + 1) % 16;

#ifdef DEBUG
    unsigned val = (banks & MASK(best_i)) >> SHIFT(best_i);
    ASSERT(val < 15, "precondition failed");
#endif

    banks += (uint64_t)1 << SHIFT(best_i);
    best--;
  }

  return banks;
}

#undef SHIFT
#undef MASK

static void solution(const char *input, char *const output, bool again) {
  int len;
  int *banks_parsed = aoc_parse_sequence(&input, &len, sizeof(*banks_parsed), 16, parse_int);

  uint64_t banks = encode(banks_parsed, len);

  struct aoc_hashset set;
  aoc_hashset_init(&set, 10);
  aoc_hashset_insert(&set, banks);

  int res = 0;
  for (;;) {
    banks = redistribute(banks);
    res++;
    if (!aoc_hashset_insert(&set, banks)) {
      if (again) {
        aoc_hashset_reset(&set);
        aoc_hashset_insert(&set, banks);
        res = 0;
        again = false;
      } else {
        break;
      }
    }
  }


  snprintf(output, OUTPUT_BUFFER_SIZE, "%d", res);
  free(banks_parsed);
  aoc_hashset_free(&set);
}

static void solution1(const char *input, char *const output) { solution(input, output, false); }

static void solution2(const char *input, char *const output) { solution(input, output, true); }

int main(int argc, char *argv[]) { return aoc_run(argc, argv, solution1, solution2); }
