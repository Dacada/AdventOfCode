#include <aoclib.h>
#include <stdio.h>

static void parse_tree(const char **input, void *parsed, int x, int y, void *args) {
  (void)x;
  (void)y;
  (void)args;

  bool *res = parsed;
  switch (**input) {
  case '.':
    *res = false;
    break;
  case '#':
    *res = true;
    break;
  default:
    FAIL("parse error");
  }

  *input += 1;
}

static void solution1(const char *input, char *const output) {
  int width, height;
  bool *trees = aoc_parse_grid(&input, parse_tree, sizeof(bool), &height, &width, NULL);

  int total = 0;
  for (int j = 0; j < height; j++) {
    for (int i = 0; i < width; i++) {
      bool has_nw = trees[AOC_2D_IDX(i, j, width)];
      if (!has_nw) {
        continue;
      }

      for (int k = 1; i + k < width && j + k < height; k++) {
        bool has_ne = trees[AOC_2D_IDX(i + k, j, width)];
        bool has_sw = trees[AOC_2D_IDX(i, j + k, width)];
        bool has_se = trees[AOC_2D_IDX(i + k, j + k, width)];

        if (has_ne && has_sw && has_se) {
          total += 1;
        }
      }
    }
  }

  snprintf(output, OUTPUT_BUFFER_SIZE, "%d", total);
  free(trees);
}

static bool exists(bool *trees, int width, int height, struct aoc_point p) {
  return p.x >= 0 && p.y >= 0 && p.x < width && p.y < height && trees[AOC_2D_IDX(p.x, p.y, width)];
}

/*
  For each candidate "first" vertex I should find a next vertex at an angle (x, y) with strictly positive x and positive or 0 y.
  If a candidate "second" vertex is found, then rotate the angle. It should go.
  (x, y)
  (-y, x)
  (-x, -y)
  (y, -x) -> Unneeded, we can assert this return us back to the first vertex.
*/
static void solution2(const char *input, char *const output) {
  int width, height;
  bool *trees = aoc_parse_grid(&input, parse_tree, sizeof(bool), &height, &width, NULL);

  int total = 0;
  for (int j = 0; j < height; j++) {
    for (int i = 0; i < width; i++) {
      bool has_nw = trees[AOC_2D_IDX(i, j, width)];
      if (!has_nw) {
        continue;
      }

      for (int ax = 1; i + ax < width; ax++) {
        for (int ay = 0; j + ay < height; ay++) {
          struct aoc_point current = {
              .x = i + ax,
              .y = j + ay,
          };

          bool has_ne = trees[AOC_2D_IDX(current.x, current.y, width)];
          if (!has_ne) {
            continue;
          }

          current.x -= ay;
          current.y += ax;
          bool has_sw = exists(trees, width, height, current);
          if (!has_sw) {
            continue;
          }

          current.x -= ax;
          current.y -= ay;
          bool has_se = exists(trees, width, height, current);
          if (!has_se) {
            continue;
          }

          total += 1;

          current.x += ay;
          current.y -= ax;
          ASSERT(current.x == i && current.y == j, "something went wrong with the rotation");
        }
      }
    }
  }

  snprintf(output, OUTPUT_BUFFER_SIZE, "%d", total);
  free(trees);
}

int main(int argc, char *argv[]) { return aoc_run(argc, argv, solution1, solution2); }
