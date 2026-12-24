#include <aoclib.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "knothash.h"

static bool *make_grid(const char *seed) {
  bool *grid = aoc_malloc(128 * 128 * sizeof(*grid));

  int len;
  for (len = 0;; len++) {
    if (seed[len] == '\0' || seed[len] == '\n') {
      break;
    }
  }
  char *row = aoc_malloc(sizeof(char) * (len + 5));
  memcpy(row, seed, len);
  row[len] = '-';

  for (int j = 0; j < 128; j++) {
    sprintf(row + len + 1,  "%d", j);

    uint8_t digest[16];
    struct knothash_state hash;
    knothash_prepare(&hash, row);
    knothash_run(&hash);
    knothash_finalize(&hash, digest);

    for (int i = 0; i < 128; i++) {
      bool bit = (digest[i / 8] & (1 << (7 - (i % 8)))) != 0;
      grid[AOC_2D_IDX(i, j, 128)] = bit;
    }

    knothash_free(&hash);
  }

  free(row);
  return grid;
}

static void solution1(const char *input, char *const output) {
  bool *grid = make_grid(input);

  int res = 0;
  for (int j = 0; j < 128; j++) {
    for (int i = 0; i < 128; i++) {
      if (grid[AOC_2D_IDX(i, j, 128)]) {
        res++;
      }
    }
  }

  snprintf(output, OUTPUT_BUFFER_SIZE, "%d", res);
  free(grid);
}

static void paint(const bool *grid, int *colors, struct aoc_point p, int color) {
  struct aoc_dynarr stack;
  aoc_dynarr_init(&stack, sizeof(struct aoc_point), 128);

  struct aoc_point *ptr = aoc_dynarr_grow(&stack, 1);
  *ptr = p;

  while (stack.len > 0) {
    ptr = aoc_dynarr_shrink(&stack, 1);
    p = *ptr;

    colors[AOC_2D_IDX(p.x, p.y, 128)] = color;

    for (int dir = 0; dir < 4; dir++) {
      struct aoc_point q = aoc_point_move(p, dir);
      if (!aoc_point_in_limits(q, 128, 128)) {
        continue;
      }
      if (!grid[AOC_2D_IDX(q.x, q.y, 128)]) {
        continue;
      }
      if (colors[AOC_2D_IDX(q.x, q.y, 128)] != -1) {
        continue;
      }
      ptr = aoc_dynarr_grow(&stack, 1);
      *ptr = q;
    }
  }

  aoc_dynarr_free(&stack);
}

static int colorize(const bool *grid, int *colors) {
  for (int j = 0; j < 128; j++) {
    for (int i = 0; i < 128; i++) {
      colors[AOC_2D_IDX(i, j, 128)] = -1;
    }
  }

  int color = 0;
  for (int j = 0; j < 128; j++) {
    for (int i = 0; i < 128; i++) {
      if (!grid[AOC_2D_IDX(i, j, 128)]) {
        continue;
      }
      if (colors[AOC_2D_IDX(i, j, 128)] != -1) {
        continue;
      }
      paint(grid, colors, (struct aoc_point){i, j}, color);
      color++;
    }
  }

  return color;
}

static void solution2(const char *input, char *const output) {
  bool *grid = make_grid(input);

  int *colors = aoc_malloc(128 * 128 * sizeof(*colors));
  int res = colorize(grid, colors);

  snprintf(output, OUTPUT_BUFFER_SIZE, "%d", res);
  free(grid);
  free(colors);
}

int main(int argc, char *argv[]) { return aoc_run(argc, argv, solution1, solution2); }
