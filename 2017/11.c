#include <aoclib.h>
#include <stdio.h>

enum direction {
  DIR_N,
  DIR_NE,
  DIR_NW,
  DIR_S,
  DIR_SE,
  DIR_SW,
};

static bool parse_dir(const char **input, void *val) {
  enum direction *dir = val;
  if (**input == '\0') {
    return false;
  }

  switch (**input) {
  case 'n':
    *dir = DIR_N;
    break;
  case 's':
    *dir = DIR_S;
    break;
  default:
    FAIL("bad input");
  }

  *input += 1;
  switch (**input) {
  case 'e':
    *dir += 1;
    *input += 1;
    break;
  case 'w':
    *dir += 2;
    *input += 1;
    break;
  }

  if (**input == ',') {
    *input += 1;
  }
  aoc_skip_space(input);

  return true;
}

struct point {
  int q;
  int s;
  int r;
};

static struct point advance(struct point p, enum direction d) {
  switch (d) {
  case DIR_N:
    p.s++;
    p.r--;
    break;
  case DIR_S:
    p.s--;
    p.r++;
    break;

  case DIR_NE:
    p.q++;
    p.r--;
    break;
  case DIR_SW:
    p.q--;
    p.r++;
    break;

  case DIR_SE:
    p.q++;
    p.s--;
    break;
  case DIR_NW:
    p.q--;
    p.s++;
    break;
  }

  return p;
}

static int distance(struct point p, struct point q) {
  return (AOC_ABS(p.q - q.q) + AOC_ABS(p.s - q.s) + AOC_ABS(p.r - q.r)) / 2;
}

static void solution1(const char *input, char *const output) {
  int len;
  enum direction *dirs = aoc_parse_sequence(&input, &len, sizeof(*dirs), 128, parse_dir);

  struct point start = {0, 0, 0};
  struct point current = start;
  for (int i = 0; i < len; i++) {
    current = advance(current, dirs[i]);
  }

  int res = distance(start, current);

  snprintf(output, OUTPUT_BUFFER_SIZE, "%d", res);
  free(dirs);
}

static void solution2(const char *input, char *const output) {
  int len;
  enum direction *dirs = aoc_parse_sequence(&input, &len, sizeof(*dirs), 128, parse_dir);

  struct point start = {0, 0, 0};
  struct point current = start;
  int max = 0;
  for (int i = 0; i < len; i++) {
    current = advance(current, dirs[i]);
    int d = distance(start, current);
    if (d > max) {
      max = d;
    }
  }

  snprintf(output, OUTPUT_BUFFER_SIZE, "%d", max);
  free(dirs);
}

int main(int argc, char *argv[]) { return aoc_run(argc, argv, solution1, solution2); }
