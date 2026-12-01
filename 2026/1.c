#include <aoclib.h>
#include <stdio.h>
#include <limits.h>

#define SWAP(x, y)                                                                                                     \
  do {                                                                                                                 \
    int tmp = x;                                                                                                       \
    x = y;                                                                                                             \
    y = tmp;                                                                                                           \
  } while (0)

#define THINGS_SIZE 1024
static int things[THINGS_SIZE];

static void parse_things(const char **input) {
  for (int i = 0; i < THINGS_SIZE; i++) {
    things[i] = 0;
  }

  while (**input != '\0') {
    int n = aoc_parse_int(input);
    things[n] += 1;
    aoc_skip_space(input);
  }
}

static void solution1(const char *input, char *const output) {
  parse_things(&input);

  int best_idx[3] = {-1, -1, -1};
  int best_val[3] = {-1, -1, -1};
  for (int i = 0; i < THINGS_SIZE; i++) {
    int val = things[i];

    if (best_val[2] < val) {
      best_val[2] = val;
      best_idx[2] = i;

      int j = 2;
      while (j > 0 && best_val[j] > best_val[j - 1]) {
        SWAP(best_val[j], best_val[j - 1]);
        SWAP(best_idx[j], best_idx[j - 1]);
        j--;
      }
    }
  }

  int result = best_idx[0] * best_idx[1] * best_idx[2];

  snprintf(output, OUTPUT_BUFFER_SIZE, "%d", result);
}

static void solution2(const char *input, char *const output) {
  parse_things(&input);

  int best_idx[3] = {-1, -1, -1};
  int best_val[3] = {INT_MAX, INT_MAX, INT_MAX};
  for (int i = 0; i < THINGS_SIZE; i++) {
    int val = things[i];

    if (val == 0) {
      continue;
    }

    if (best_val[2] > val) {
      best_val[2] = val;
      best_idx[2] = i;

      int j = 2;
      while (j > 0 && best_val[j] < best_val[j - 1]) {
        SWAP(best_val[j], best_val[j - 1]);
        SWAP(best_idx[j], best_idx[j - 1]);
        j--;
      }
    }
  }

  int result = best_idx[0] * best_idx[1] * best_idx[2];

  snprintf(output, OUTPUT_BUFFER_SIZE, "%d", result);
}

int main(int argc, char *argv[]) { return aoc_run(argc, argv, solution1, solution2); }
