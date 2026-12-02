#include <aoclib.h>
#include <stddef.h>
#include <stdio.h>

#define MOD 6

__attribute__((pure)) static int parse_color(char c) {
  switch (c) {
  case 'r':
    return 0;
  case 'o':
    return 1;
  case 'y':
    return 2;
  case 'g':
    return 3;
  case 'b':
    return 4;
  case 'v':
    return 5;
  }

  FAIL("invalid color %c", c);
}

static int *parse_input(const char **input, size_t *len) {
  struct aoc_dynarr arr;
  aoc_dynarr_init(&arr, sizeof(int), 256);

  while (**input != '\0') {
    int *n = aoc_dynarr_grow(&arr, 1);
    *n = parse_color(**input);
    *input += 1;
    aoc_skip_space(input);
  }

  *len = arr.len;
  return arr.data;
}

__attribute__((pure)) static int mod_difference(int a, int b) {
  return ((a - b) % MOD + MOD) % MOD;
}

__attribute__((pure)) static int distance(int from, int to) {
  if (from == to) {
    return MOD;
  } else {
    return mod_difference(to, from);
  }
}

static void solution1(const char *input, char *const output) {
  size_t len;
  int *values = parse_input(&input, &len);

  int total = 0;

  int curr = 0;
  for (size_t i = 0; i < len; i++) {
    int n = values[i];
    total += distance(curr, n);
    curr = n;
  }

  snprintf(output, OUTPUT_BUFFER_SIZE, "%d", total);

  free(values);
}

static bool empty(const unsigned *inventory) {
  for (int i = 0; i < MOD; i++) {
    if (inventory[i] != 0) {
      return false;
    }
  }
  return true;
}

static void solution2(const char *input, char *const output) {
  size_t len;
  int *values = parse_input(&input, &len);

  unsigned inventory[MOD];
  for (int i = 0; i < MOD; i++) {
    inventory[i] = 0;
  }

  for (size_t i = 0; i < len; i++) {
    inventory[values[i]] += 1;
  }

  int total = 0;

  int curr = 0;
  while (!empty(inventory)) {
    int best = curr;
    while (inventory[best] == 0) {
      best = mod_difference(best, 1);
    }

    total += distance(curr, best);
    inventory[best] -= 1;

    curr = best;
  }

  snprintf(output, OUTPUT_BUFFER_SIZE, "%d", total);

  free(values);
}

int main(int argc, char *argv[]) { return aoc_run(argc, argv, solution1, solution2); }
