#include <aoclib.h>
#include <stdio.h>
#include <string.h>

struct node {
  int id;
  int len_neighs;
  int *neighs;
};

static bool parse_id(const char **input, void *val) {
  int *id = val;
  if (**input == '\n') {
    return false;
  }

  *id = aoc_parse_int(input);
  if (**input == ',') {
    *input += 1;
  }
  aoc_skip_space_ex_newline(input);
  return true;
}

static bool parse_node(const char **input, void *val) {
  struct node *node = val;
  if (**input == '\0') {
    return false;
  }

  node->id = aoc_parse_int(input);
  aoc_expect_text(input, " <-> ", 5);
  node->neighs = aoc_parse_sequence(input, &node->len_neighs, sizeof(*node->neighs), 8, parse_id);
  aoc_skip_space(input);
  return true;
}

static void colorize_inner(int *colors, const struct node *nodes, int id, int color) {
  struct aoc_dynarr stack;
  aoc_dynarr_init(&stack, sizeof(id), 128);

  int *ptr = aoc_dynarr_grow(&stack, 1);
  *ptr = id;

  while (stack.len > 0) {
    ptr = aoc_dynarr_shrink(&stack, 1);
    id = *ptr;

    if (colors[id] != -1) {
      continue;
    }
    colors[id] = color;

    for (int i = 0; i < nodes[id].len_neighs; i++) {
      ptr = aoc_dynarr_grow(&stack, 1);
      *ptr = nodes[id].neighs[i];
    }
  }

  aoc_dynarr_free(&stack);
}

static int *colorize(const struct node *nodes, int len) {
  int *colors = aoc_malloc(sizeof(*colors) * len);
  for (int i = 0; i < len; i++) {
    colors[i] = -1;
  }

  int color = 0;
  for (int i = 0; i < len; i++) {
    if (colors[i] == -1) {
      colorize_inner(colors, nodes, i, color);
      color++;
    }
  }

  return colors;
}

static void solution(const char *input, char *const output, int part) {
  int len;
  struct node *nodes = aoc_parse_sequence(&input, &len, sizeof(*nodes), 128, parse_node);

  int *colors = colorize(nodes, len);

  int res = 0;
  if (part == 1) {
    for (int i = 0; i < len; i++) {
      if (colors[i] == colors[0]) {
        res++;
      }
    }
  } else {
    for (int i = 0; i < len; i++) {
      if (colors[i] > res) {
        res = colors[i];
      }
    }
    res++;
  }

  snprintf(output, OUTPUT_BUFFER_SIZE, "%d", res);

  for (int i = 0; i < len; i++) {
    free(nodes[i].neighs);
  }
  free(nodes);
  free(colors);
}

static void solution1(const char *input, char *const output) { solution(input, output, 1); }

static void solution2(const char *input, char *const output) { solution(input, output, 2); }

int main(int argc, char *argv[]) { return aoc_run(argc, argv, solution1, solution2); }
