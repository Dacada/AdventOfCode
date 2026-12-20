#include <aoclib.h>
#include <stdio.h>

__attribute__((const)) static struct aoc_point offset_to_point(int x) {
  DBG("offset_to_point");
  if (x == 1) {
    DBG("  origin");
    return (struct aoc_point){ .x=0, .y=0 };
  }

  int l = (aoc_isqrt(x - 1) - 1) / 2 + 1;
  DBG("  l=%d", l);
  int first = 4 * l * l - 4 * l + 2; // inverse of previous expression
  DBG("  first=%d", first);
  int offset = x - first;
  DBG("  offset=%d", offset);
  struct aoc_point start = {.x = l, .y = l - 1};
  DBG("  start=%d,%d", start.x, start.y);
  int d = 2 * l;
  DBG("  d=%d", d);

  if (offset < d) {
    DBG("  q1");
    start.y -= offset;
    return start;
  } else {
    start.y -= d - 1;
    offset -= d - 1;
  }

  if (offset < d) {
    DBG("  q2");
    start.x -= offset;
    return start;
  } else {
    start.x -= d;
    offset -= d;
  }

  if (offset < d) {
    DBG("  q3");
    start.y += offset;
    return start;
  } else {
    start.y += d;
    offset -= d;
  }

  if (offset < d) {
    DBG("  q4");
    start.x += offset;
    return start;
  } else {
    start.x += d;
    offset -= d;
  }

  return start;
}

static void solution1(const char *input, char *const output) {
  int x = aoc_parse_int(&input);
  struct aoc_point p = offset_to_point(x);
  int d = aoc_manhattan_distance(p, (struct aoc_point){ .x=0, .y=0 });
  snprintf(output, OUTPUT_BUFFER_SIZE, "%d", d);
}

static int point_to_offset(struct aoc_point p) {
  DBG("point to offset");
  if (p.x == 0 && p.y == 0) {
    DBG("  origin");
    return 1;
  }

  int l = AOC_MAX(AOC_ABS(p.x), AOC_ABS(p.y));
  DBG("  l=%d", l);
  int d = 2 * l;
  DBG("  d=%d", d);
  struct aoc_point pp = {.x = p.x - l, .y = p.y - l + 1};
  DBG("  pp=%d,%d", pp.x, pp.y);

  int offset = 4 * l * l - 4 * l + 2; // from offset_to_point

  if (pp.x == 0 && pp.y <= 0) {
    DBG("  q1");
    return offset + AOC_ABS(pp.y);
  } else {
    offset += d;
  }

  if (pp.y == -d + 1) {
    DBG("  q2");
    return offset + AOC_ABS(pp.x) - 1;
  } else {
    offset += d;
  }

  if (pp.x == -d) {
    DBG("  q3");
    return offset + (pp.y + d) - 2;
  } else {
    offset += d;
  }

  if (pp.y == 1) {
    DBG("  q4");
    return offset + (pp.x + d) - 1;
  }

  FAIL("impossible");
}

static int offset_value(int x, struct aoc_dynarr *memo, bool calculate) {
  if (x == 1) {
    return 1;
  }

  if (x < memo->len) {
    return AOC_DYNARR_IDX(*memo, x, int);
  }

  if (!calculate) {
    return 0;
  }

  struct aoc_point p = offset_to_point(x);
  int res = 0;
  for (int cardinal = 0; cardinal < 2; cardinal++) {
    for (int dir = 0; dir < 4; dir++) {
      struct aoc_point pp = aoc_point_move(p, dir);
      if (cardinal == 0) {
        pp = aoc_point_move(pp, (dir + 1) % 4);
      }
      int neighbor = point_to_offset(pp);
      res += offset_value(neighbor, memo, false);
    }
  }

  aoc_dynarr_ensure_capacity(memo, x + 1);
  memo->len = x + 1;
  AOC_DYNARR_IDX(*memo, x, int) = res;

  return res;
}

static void solution2(const char *input, char *const output) {
  int x = aoc_parse_int(&input);

  /* for (int i = 2; i < 1000; i++) { */
  /*   DBG("i=%d", i); */
  /*   struct aoc_point p = offset_to_point(i); */
  /*   DBG("p=%d,%d", p.x, p.y); */
  /*   int n = point_to_offset(p); */
  /*   ASSERT(i == n, "bad %d", n); */
  /*   DBG("\n"); */
  /* } */

  struct aoc_dynarr memo;
  aoc_dynarr_init(&memo, sizeof(int), 128);

  int res;
  for (int i = 0;; i++) {
    res = offset_value(i, &memo, true);
    if (res > x) {
      break;
    }
  }

  snprintf(output, OUTPUT_BUFFER_SIZE, "%d", res);
  aoc_dynarr_free(&memo);
}

int main(int argc, char *argv[]) { return aoc_run(argc, argv, solution1, solution2); }
