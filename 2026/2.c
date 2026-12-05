#include <aoclib.h>
#include <stddef.h>
#include <stdio.h>

#define MOD 6

__attribute__((pure)) static int parse_color_inner(char c) {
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

static bool parse_color(const char **input, void *generic_ret) {
  int *ret = generic_ret;

  if (**input == '\0') {
    return false;
  }

  *ret = parse_color_inner(**input);
  *input += 1;
  aoc_skip_space(input);

  return true;
}

__attribute__((pure)) static int mod_difference(int a, int b) {
  return aoc_modulo_int(a-b, MOD);
}

__attribute__((pure)) static int distance(int from, int to) {
  if (from == to) {
    return MOD;
  } else {
    return mod_difference(to, from);
  }
}

static void solution1(const char *input, char *const output) {
  int len;
  int *values = aoc_parse_sequence(&input, &len, sizeof(*values), 256, parse_color);

  int total = 0;

  int curr = 0;
  for (int i = 0; i < len; i++) {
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
  int len;
  int *values = aoc_parse_sequence(&input, &len, sizeof(*values), 256, parse_color);

  unsigned inventory[MOD];
  for (int i = 0; i < MOD; i++) {
    inventory[i] = 0;
  }

  for (int i = 0; i < len; i++) {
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
