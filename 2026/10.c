#include <aoclib.h>
#include <limits.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct region {
  char *grid;
  int width;
  int height;

  struct aoc_point *robots;
  int nrobots;

  struct aoc_point *shelters;
  int nshelters;
};

static bool parse_region(const char **input, void *gen_res) {
  struct region *res = gen_res;
  if (**input == '\0') {
    return false;
  }

  res->grid = aoc_parse_grid_chars(input, &res->height, &res->width);

  struct aoc_dynarr robots, shelters;
  aoc_dynarr_init(&robots, sizeof(struct aoc_point), 4);
  aoc_dynarr_init(&shelters, sizeof(struct aoc_point), 4);
  for (int j = 0; j < res->height; j++) {
    for (int i = 0; i < res->width; i++) {
      char c = res->grid[AOC_2D_IDX(i, j, res->width)];
      if (c == '@') {
        struct aoc_point *robot = aoc_dynarr_grow(&robots, 1);
        robot->x = i;
        robot->y = j;
      }
      if (c == 'S') {
        struct aoc_point *shelter = aoc_dynarr_grow(&shelters, 1);
        shelter->x = i;
        shelter->y = j;
      }
    }
  }

  res->robots = robots.data;
  res->nrobots = robots.len;

  res->shelters = shelters.data;
  res->nshelters = shelters.len;

  aoc_skip_space(input);
  return true;
}

static void bfs(struct aoc_point start, char wall_marker, const char *grid, int height, int width, int *distances) {
  struct aoc_queue queue;
  struct aoc_queue *q = &queue;
  aoc_queue_init(q, sizeof(struct aoc_point), 10);

  *(struct aoc_point *)aoc_queue_push(q) = start;

  distances[AOC_2D_IDX(start.x, start.y, width)] = 0;

  while (!aoc_queue_empty(q)) {
    struct aoc_point curr = *(struct aoc_point *)aoc_queue_pop(q);
    int next_steps = distances[AOC_2D_IDX(curr.x, curr.y, width)] + 1;

    for (int dir = 0; dir < 4; dir++) {
      struct aoc_point p = aoc_point_move(curr, dir);
      if (!aoc_point_in_limits(p, width, height)) {
        continue;
      }

      int idx = AOC_2D_IDX(p.x, p.y, width);

      if (grid[idx] == wall_marker) {
        continue;
      }

      if (distances[idx] != -1) {
        continue;
      }
      distances[idx] = next_steps;

      *(struct aoc_point *)aoc_queue_push(q) = p;
    }
  }

  aoc_queue_free(q);
}

static uint64_t encode_state(const struct aoc_point *points, int len, int local_width, int local_bits) {
  uint64_t state = 0;
  for (int i = 0; i < len; i++) {
    uint64_t n = AOC_2D_IDX(points[i].x, points[i].y, local_width);
    ASSERT(n < (1UL << local_bits), "bad bits %lu %d", n, local_bits);
    state <<= local_bits;
    state |= n;
  }
  return state;
}

static void decode_state(uint64_t state, struct aoc_point *points, int len, int local_width, int local_bits) {
  for (int i = len-1; i >= 0; i--) {
    uint64_t n = state & ((1UL << local_bits) - 1);
    points[i] = AOC_IDX_TO_2D(n, local_width);
    state >>= local_bits;
  }
}

static struct aoc_point make_global(struct aoc_point p, int which, int local_width) {
  p.x += 1 + which * (local_width + 1);
  p.y += 1;
  return p;
}

static struct aoc_point make_local(struct aoc_point p, int which, int local_width) {
  p.x -= 1 + which * (local_width + 1);
  p.y -= 1;
  return p;
}

static int heuristic(uint64_t state, int count, const int *distances, int local_width, int local_bits, int width) {
  struct aoc_point points[count];
  decode_state(state, points, count, local_width, local_bits);

  int h = 0;

  for (int i = 0; i < count; i++) {
    struct aoc_point p = make_global(points[i], i, local_width);

    int d = distances[AOC_2D_IDX(p.x, p.y, width)];
    ASSERT(d >= 0, "invalid robot position");

    if (d > h) {
      h = d;
    }
  }

  return h;
}

struct a_star_node {
  int f;
  int g;
  uint64_t state;
};

static int a_star_cmp(const void *a, const void *b) {
  const struct a_star_node *na = a;
  const struct a_star_node *nb = b;

  if (na->f != nb->f) {
    return (na->f < nb->f) - (na->f > nb->f);
  }

  return (na->g > nb->g) - (na->g < nb->g);
}

static uint64_t move_state(uint64_t state, enum aoc_direction dir, int count, const int *distances, int local_width, int width, int height, int local_bits) {
  struct aoc_point points[count];
  decode_state(state, points, count, local_width, local_bits);

  for (int i = 0; i < count; i++) {
    struct aoc_point p = make_global(points[i], i, local_width);
    p = aoc_point_move(p, dir);

    if (!aoc_point_in_limits(p, width, height)) {
      continue;
    }

    int d = distances[AOC_2D_IDX(p.x, p.y, width)];
    if (d < 0) {
      continue;
    }

    points[i] = make_local(p, i, local_width);
  }

  return encode_state(points, count, local_width, local_bits);
}

struct visited_set {
  uint64_t *set;
  size_t capacity_exp;
  size_t count;
};

static inline uint64_t visited_set_hash(uint64_t x) {
    x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9UL;
    x = (x ^ (x >> 27)) * 0x94d049bb133111ebUL;
    return x ^ (x >> 31);
}

static void visited_set_init(struct visited_set *v, size_t capacity_exp) {
  v->count = 0;
  v->capacity_exp = capacity_exp;

  size_t size = sizeof(*v->set) * (1UL << v->capacity_exp);
  v->set = aoc_malloc(size);
  memset(v->set, 0xFF, size);
}

static uint64_t *visited_set_find(struct visited_set *v, uint64_t val);
static void visited_set_resize(struct visited_set *v) {
  size_t old_capacity_exp = v->capacity_exp;
  size_t old_capacity = 1UL << old_capacity_exp;
  uint64_t *old_set = v->set;

  visited_set_init(v, old_capacity_exp + 1);

  for (size_t i = 0; i < old_capacity; i++) {
    uint64_t val = old_set[i];
    if (val != UINT64_MAX) {
      *visited_set_find(v, val) = val;
      v->count++;
    }
  }

  free(old_set);
}

static void visited_set_free(struct visited_set *v) { free(v->set); }

__attribute__((pure))
static uint64_t *visited_set_find(struct visited_set *v, uint64_t val) {
  uint64_t idx = visited_set_hash(val);
  size_t mask = (1UL << v->capacity_exp) - 1;

  uint64_t *cell;
  do {
    idx &= mask;
    cell = &v->set[idx];
    idx++;
  } while (*cell != val && *cell != UINT64_MAX);

  return cell;
}

static bool visited_set_insert(struct visited_set *v, uint64_t val) {
  ASSERT(val != UINT64_MAX, "bad val");

  uint64_t *cell = visited_set_find(v, val);
  if (*cell != UINT64_MAX) {
    return false;
  }

  v->count++;
  *cell = val;

  size_t capacity = 1UL << v->capacity_exp;
  if (v->count >= capacity - (capacity >> 2)) {
    visited_set_resize(v);
  }

  return true;
}

__attribute__((pure))
static bool visited_set_contains(struct visited_set *v, uint64_t val) {
  ASSERT(val != UINT64_MAX, "bad val");

  return *visited_set_find(v, val) == val;
}

static int a_star(uint64_t start, uint64_t goal, int count, const int *distances, int local_width, int local_bits,
                  int width, int height) {
  ASSERT(start == 0, "unexpected");

  struct aoc_heap heap;
  struct aoc_heap *h = &heap;
  aoc_heap_init(h, sizeof(struct a_star_node), 1 << 15, a_star_cmp);

  struct visited_set visited;
  struct visited_set *v = &visited;
  visited_set_init(v, 15);

  struct a_star_node node;
  node.g = 0;
  node.f = heuristic(start, count, distances, local_width, local_bits, width);
  node.state = start;
  aoc_heap_push(h, &node);

  int iterations = 0;
  while (!aoc_heap_empty(h)) {
    aoc_heap_pop(h, &node);

    if (iterations % 10000 == 0) {
      DBG("Iterations: %d", iterations);
      DBG("  Open Size: %d", heap.arr.len);
      DBG("  Visited Size: %lu", visited.count);
      DBG("  g=%d h=%d f=%d", node.g, node.f - node.g, node.f);
    }
    iterations++;

    if (!visited_set_insert(v, node.state)) {
      continue;
    }

    if (node.state == goal) {
      aoc_heap_free(h);
      visited_set_free(v);
      return node.g;
    }

    for (int dir = 0; dir < 4; dir++) {
      uint64_t next = move_state(node.state, dir, count, distances, local_width, width, height, local_bits);

      if (visited_set_contains(v, next)) {
        continue;
      }

      int g = node.g + 1;
      int hh = heuristic(next, count, distances, local_width, local_bits, width);
      struct a_star_node next_node;
      next_node.f = g + hh;
      next_node.g = g;
      next_node.state = next;

      aoc_heap_push(h, &next_node);
    }
  }

  return -1;
}

static int process_region(struct region r, bool broadcast_mode) {
  int *distances = aoc_malloc(r.height * r.width * sizeof(*distances));

  for (int j = 0; j < r.height; j++) {
    for (int i = 0; i < r.width; i++) {
      distances[AOC_2D_IDX(i, j, r.width)] = -1;
    }
  }

  for (int i = 0; i < r.nshelters; i++) {
    bfs(r.shelters[i], '#', r.grid, r.height, r.width, distances);
  }

  int res;
  if (broadcast_mode) {
    int local_width = r.shelters[0].x; // -1 for local coords, +1 for size -> +0
    int local_height = r.shelters[0].y;
    for (int i = 1; i < r.nshelters; i++) {
      ASSERT(r.shelters[i].x - (local_width+1)*i == local_width, "bad input");
      ASSERT(r.shelters[i].y ==  local_height, "bad input");
    }

    int max_pos = local_height * local_width - 1;
    ASSERT(max_pos != 0, "bad dimensions");
    int local_bits = sizeof(unsigned int) * CHAR_BIT - __builtin_clz(max_pos);

    struct aoc_point local_robots[r.nrobots];
    struct aoc_point local_shelters[r.nshelters];
    ASSERT(r.nrobots == r.nshelters, "huh??");
    for (int i = 0; i < r.nrobots; i++) {
      local_robots[i] = make_local(r.robots[i], i, local_width);
      local_shelters[i] = make_local(r.shelters[i], i, local_width);
    }

    res = a_star(encode_state(local_robots, r.nrobots, local_width, local_bits),
                 encode_state(local_shelters, r.nshelters, local_width, local_bits), r.nrobots, distances, local_width,
                 local_bits, r.width, r.height);

    ASSERT(res != -1, "somehow i don't believe you");
  } else {
    res = 0;
    for (int i = 0; i < r.nrobots; i++) {
      struct aoc_point rob = r.robots[i];
      res += distances[AOC_2D_IDX(rob.x, rob.y, r.width)];
    }
  }

  free(distances);
  return res;
}

static void solution(const char *input, char *const output, bool broadcast_mode) {
  int len;
  struct region *regions = aoc_parse_sequence(&input, &len, sizeof(*regions), 4, parse_region);

  long res = 1;
  for (int i = 0; i < len; i++) {
    DBG("Doing Region %d", i);
    res *= process_region(regions[i], broadcast_mode);
  }

  snprintf(output, OUTPUT_BUFFER_SIZE, "%ld", res);

  for (int i = 0; i < len; i++) {
    free(regions[i].grid);
    free(regions[i].robots);
    free(regions[i].shelters);
  }
  free(regions);
}

static void solution1(const char *input, char *const output) {
  solution(input, output, false);
}

static void solution2(const char *input, char *const output) {
  solution(input, output, true);
}

int main(int argc, char *argv[]) { return aoc_run(argc, argv, solution1, solution2); }
