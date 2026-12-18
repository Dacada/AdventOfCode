#include <aoclib.h>
#include <limits.h>
#include <stdio.h>

static void parse_cell(const char **input, void *vvalue, int x, int y, void *ctx) {
  (void)ctx;
  (void)x;
  (void)y;
  int *value = vvalue;
  *value = aoc_parse_int(input);
  aoc_skip_space_ex_newline(input);
}

static void solution1(const char *input, char *const output) {
  int height, width;
  int *sheet = aoc_parse_grid(&input, parse_cell, sizeof(int), &height, &width, NULL);

  int sum = 0;
  for (int j = 0; j < height; j++) {
    int max = INT_MIN;
    int min = INT_MAX;

    for (int i = 0; i < width; i++) {
      int n = sheet[AOC_2D_IDX(i, j, width)];
      if (n > max) {
        max = n;
      }
      if (n < min) {
        min = n;
      }
    }

    sum += max - min;
  }

  snprintf(output, OUTPUT_BUFFER_SIZE, "%d", sum);
  free(sheet);
}

static void solution2(const char *input, char *const output) {
  int height, width;
  int *sheet = aoc_parse_grid(&input, parse_cell, sizeof(int), &height, &width, NULL);

  int sum = 0;
  for (int j = 0; j < height; j++) {
    for (int i1 = 0; i1 < width; i1++) {
      for (int i2 = 0; i2 < width; i2++) {
        if (i1 == i2) {
          continue;
        }

        int n = sheet[AOC_2D_IDX(i1, j, width)];
        int m = sheet[AOC_2D_IDX(i2, j, width)];
        if (n % m == 0) { // % is a bitwise operation at the CPU level
          sum += n / m;
          goto next;
        }
      }
    }
  next:
    ;
  }

  snprintf(output, OUTPUT_BUFFER_SIZE, "%d", sum);
  free(sheet);
}

int main(int argc, char *argv[]) { return aoc_run(argc, argv, solution1, solution2); }
