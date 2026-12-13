#include <aoclib.h>
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

struct room {
  char name;
  int rec_width;
  int rec_height;
  char *recursive;
  int mun_width;
  int mun_height;
  char *mundane;
};

static bool parse_room(const char **input, void *vres) {
  struct room *res = vres;
  if (**input == '\0') {
    return false;
  }

  aoc_expect_text(input, "Room \"", 6);
  res->name = **input;
  *input += 1;
  aoc_expect_text(input, "\":", 2);
  aoc_skip_space(input);

  res->recursive = aoc_parse_grid_chars(input, &res->rec_height, &res->rec_width);
  aoc_skip_space(input);

  res->mundane = aoc_parse_grid_chars(input, &res->mun_height, &res->mun_width);
  aoc_skip_space(input);

  return true;
}

#define LEN_ROOMS (26 + 26 + 10)

__attribute__((const))
static inline int name2idx(char c) {
  if (c >= 'A' && c <= 'Z') {
    return c - 'A';
  }

  if (c >= 'a' && c <= 'z') {
    return c - 'a' + 26;
  }

  if (c >= '0' && c <= '9') {
    return c - '0' + 26 * 2;
  }

  FAIL("bad input %c", c);
}

__attribute__((const))
static inline char idx2name(int n) {
  if (n < 26) {
    return 'A' + n;
  }

  if (n < 26 * 2) {
    return 'a' + n - 26;
  }

  if (n < 26 * 2 + 10) {
    return '0' + n - 26 * 2;
  }

  FAIL("bad input %d", n);
}

static int room_dimension(const struct room *rooms, int len) {
  int dimension = rooms[0].rec_width;
  for (int i = 0; i < len; i++) {
    ASSERT(rooms[i].rec_width == dimension, "bad input %d rec w %d", i, rooms[i].rec_width);
    ASSERT(rooms[i].rec_height == dimension, "bad input %d rec h %d", i, rooms[i].rec_height);
    ASSERT(rooms[i].mun_width == dimension, "bad input %d mun w %d", i, rooms[i].mun_width);
    ASSERT(rooms[i].mun_height == dimension, "bad input %d mun h %d", i, rooms[i].mun_height);
  }
  return dimension;
}

struct cell {
  long cost[4][4];
};

struct resolved_room {
  struct cell *cells;
};

/* static void print_room(const struct resolved_room *resolved, int dimension) { */
/*   static const char *const tiles[16] = {" ", "╵", "╶", "└", "╷", "│", "┌", "├", "╴", "┘", "─", "┴", "┐", "┤", "┬", "┼"}; */

/*   for (int j = 0; j < dimension; j++) { */
/*     for (int i = 0; i < dimension; i++) { */
/*       unsigned idx = 0; */
/*       for (int d = 0; d < 4; d++) { */
/*         bool any = false; */
/*         for (int dd = 0; dd < 4; dd++) { */
/*           if (resolved->cells[AOC_2D_IDX(i, j, dimension)].cost[d][dd] != -1) { */
/*             any = true; */
/*             break; */
/*           } */
/*         } */

/*         if (any) { */
/*           idx |= 1 << d; */
/*         } */
/*       } */

/*       fprintf(stderr, "%s", tiles[idx]); */
/*     } */
/*     fprintf(stderr, "\n"); */
/*   } */
/* } */

__attribute__((const))
static struct aoc_point get_dir_entrance_point(enum aoc_direction dir, int dimension) {
  struct aoc_point p;

  switch (dir) {
  case AOC_DIRECTION_WEST:
  case AOC_DIRECTION_NORTH:
    p.x = 0;
    p.y = 0;
    break;
  case AOC_DIRECTION_EAST:
  case AOC_DIRECTION_SOUTH:
    p.x = dimension - 1;
    p.y = dimension - 1;
    break;
  default:
    FAIL("bad dir");
  }

  switch (dir) {
  case AOC_DIRECTION_NORTH:
  case AOC_DIRECTION_SOUTH:
    p.x = dimension / 2;
    break;
  case AOC_DIRECTION_EAST:
  case AOC_DIRECTION_WEST:
    p.y = dimension / 2;
    break;
  default:
    FAIL("bad dir");
  }

  return p;
}

static void assert_resolved_rooms(const struct resolved_room *rooms, int dimension) {
  for (int k = 0; k < LEN_ROOMS; k++) {
    if (rooms[k].cells == NULL) {
      continue;
    }

    for (int d = 0; d < 4; d++) {
      struct aoc_point entrance = get_dir_entrance_point(d, dimension);

      for (int i = 0; i < dimension; i++) {
        struct aoc_point p = entrance;

        if (d == AOC_DIRECTION_NORTH ||
            d == AOC_DIRECTION_SOUTH) {
          p.x = i;
        } else {
          p.y = i;
        }

        const struct cell *cell = &rooms[k].cells[AOC_2D_IDX(p.x, p.y, dimension)];

        bool any = false;

        for (int dd = 0; dd < 4; dd++) {
          if (dd != d && cell->cost[d][dd] >= 0) {
            any = true;
          }
        }

        ASSERT(any == (i == dimension / 2), "bad perimeter: room %c, dir %d, pos %d", idx2name(k), d, i);
      }
    }
  }
}

static void assert_abstracted_rooms(struct room *rooms, int len, const struct cell *abstracted_rooms) {
  for (int k = 0; k < len; k++) {
    int idx = name2idx(rooms[k].name);
    struct cell cell = abstracted_rooms[idx];

    unsigned mask = 0;
    int edges = 0;

    for (int i = 0; i < 4; ++i) {
      for (int j = i + 1; j < 4; ++j) {
        if (cell.cost[i][j] >= 0) {
          mask |= (1u << i) | (1u << j);
          ++edges;
        }
      }
    }

    int n = __builtin_popcount(mask);
    ASSERT(2 * edges == n * (n - 1), "bad cell");
  }
}

struct dijkstra_node {
  struct aoc_point point;
  enum aoc_direction entry;
  long cost;
};

static int dijkstra_cmp(const void *a, const void *b) {
  const struct dijkstra_node *na = a;
  const struct dijkstra_node *nb = b;

  return (na->cost < nb->cost) - (na->cost > nb->cost);
}

__attribute__((const))
static enum aoc_direction dijkstra_edge(struct aoc_point p, int dimension) {
  int mid = dimension / 2;

  if (p.x == mid && p.y == 0) {
    return AOC_DIRECTION_NORTH;
  }
  if (p.x == dimension - 1 && p.y == mid) {
    return AOC_DIRECTION_EAST;
  }
  if (p.x == mid && p.y == dimension - 1) {
    return AOC_DIRECTION_SOUTH;
  }
  if (p.x == 0 && p.y == mid) {
    return AOC_DIRECTION_WEST;
  }

  FAIL("bad point");
}

static long dijkstra(struct aoc_point from, struct aoc_point to, const struct cell *costs, int dimension) {
  enum aoc_direction start = dijkstra_edge(from, dimension);
  enum aoc_direction end = dijkstra_edge(to, dimension);

  static const int dx[] = {0, 1, 0, -1};
  static const int dy[] = {-1, 0, 1, 0};

  int count = dimension * dimension * 4;
  long *dist = aoc_malloc(count * sizeof(long));

  for (int i = 0; i < count; i++) {
    dist[i] = -1;
  }

  struct aoc_heap heap;
  struct aoc_heap *h = &heap;
  aoc_heap_init(h, sizeof(struct dijkstra_node), 64, dijkstra_cmp);

  struct dijkstra_node node;
  node.point = from;
  node.entry = start;
  node.cost = 0;

  dist[4 * AOC_2D_IDX(from.x, from.y, dimension) + start] = 0;
  aoc_heap_push(h, &node);

  long best = -1;

  while (!aoc_heap_empty(h)) {
    aoc_heap_pop(h, &node);

    int x = node.point.x;
    int y = node.point.y;
    size_t idx = AOC_2D_IDX(x, y, dimension);

    if (node.cost != dist[4 * idx + node.entry]) {
      continue;
    }

    if (best != -1 && node.cost >= best) {
      break;
    }

    for (enum aoc_direction dir = 0; dir < 4; dir++) {
      if (dir == node.entry) {
        continue;
      }

      long cost = costs[idx].cost[node.entry][dir];

      if (cost < 0 || cost > LONG_MAX - node.cost) {
        continue;
      }

      long total = node.cost + cost;

      if (best != -1 && total >= best) {
        continue;
      }

      if (x == to.x && y == to.y && dir == end) {
        best = total;
        continue;
      }

      int nx = x + dx[dir];
      int ny = y + dy[dir];

      if (nx < 0 || nx >= dimension || ny < 0 || ny >= dimension) {
        continue;
      }

      enum aoc_direction entry = (dir + 2) % 4;
      size_t next_idx = 4 * (size_t)AOC_2D_IDX(nx, ny, dimension) + entry;

      if (dist[next_idx] != -1 && total >= dist[next_idx]) {
        continue;
      }

      dist[next_idx] = total;

      struct dijkstra_node next_node;
      next_node.point.x = nx;
      next_node.point.y = ny;
      next_node.entry = entry;
      next_node.cost = total;

      aoc_heap_push(h, &next_node);
    }
  }

  aoc_heap_free(h);
  free(dist);

  return best;
}

static struct cell *abstract_rooms(struct room *rooms, int len, struct resolved_room *resolved_rooms, int dimension) {
  struct cell *abstracted_rooms = aoc_malloc(sizeof(*abstracted_rooms) * LEN_ROOMS);
  for (int k = 0; k < len; k++) {
    struct room room = rooms[k];
    struct resolved_room resolved_room = resolved_rooms[name2idx(room.name)];
    DBG("ABSTRACT %c", room.name);

    struct cell *cell = &abstracted_rooms[name2idx(room.name)];
    for (int f = 0; f < 4; f++) {
      struct aoc_point from = get_dir_entrance_point(f, dimension);
      for (int t = 0; t < 4; t++) {
        struct aoc_point to = get_dir_entrance_point(t, dimension);
        long res = dijkstra(from, to, resolved_room.cells, dimension);
        cell->cost[f][t] = res;
        cell->cost[t][f] = res;
      }
    }
  }

  assert_abstracted_rooms(rooms, len, abstracted_rooms);
  return abstracted_rooms;
}

static void free_resolved_rooms(struct resolved_room *resolved_rooms) {
  for (int i = 0; i < LEN_ROOMS; i++) {
    free(resolved_rooms[i].cells);
  }
  free(resolved_rooms);
}

static struct resolved_room *resolve_rooms(const struct room *rooms, int len, struct cell *abstracted_rooms,
                                           int dimension) {
  struct resolved_room *resolved_rooms = aoc_malloc(sizeof(*resolved_rooms) * LEN_ROOMS);
  for (int i = 0; i < LEN_ROOMS; i++) {
    resolved_rooms[i].cells = NULL;
  }

  for (int k = 0; k < len; k++) {
    struct room room = rooms[k];
    DBG("RESOLVE %c", room.name);

    struct resolved_room *resolved_room = &resolved_rooms[name2idx(room.name)];
    resolved_room->cells = aoc_malloc(sizeof(*resolved_room->cells) * dimension * dimension);

    for (int j = 0; j < dimension; j++) {
      for (int i = 0; i < dimension; i++) {
        int idx = AOC_2D_IDX(i, j, dimension);
        char c = room.recursive[idx];
        resolved_room->cells[idx] = abstracted_rooms[name2idx(c)];
      }
    }
  }

  assert_resolved_rooms(resolved_rooms, dimension);
  return resolved_rooms;
}

static void solution1(const char *input, char *const output) {
  int len;
  struct room *rooms = aoc_parse_sequence(&input, &len, sizeof(*rooms), 64, parse_room);

  int dimension = room_dimension(rooms, len);

  struct resolved_room *resolved_rooms = aoc_malloc(sizeof(*resolved_rooms) * LEN_ROOMS);
  for (int i = 0; i < LEN_ROOMS; i++) {
    resolved_rooms[i].cells = NULL;
  }

  for (int k = 0; k < len; k++) {
    struct room room = rooms[k];
    struct resolved_room *resolved_room = &resolved_rooms[name2idx(room.name)];
    DBG("FIRST RESOLVE %c", room.name);

    resolved_room->cells = aoc_malloc(sizeof(*resolved_room->cells) * dimension * dimension);
    for (int j = 0; j < dimension; j++) {
      for (int i = 0; i < dimension; i++) {
        int idx = AOC_2D_IDX(i, j, dimension);
        char c = room.mundane[idx];
        if (c == '.') {
          for (int d = 0; d < 4; d++) {
            for (int dd=0; dd<4; dd++) {
              resolved_room->cells[idx].cost[d][dd] = 1;
            }
          }
        } else if (c == '#') {
          for (int d=0; d<4; d++) {
            for (int dd=0; dd<4; dd++) {
              resolved_room->cells[idx].cost[d][dd] = -1;
            }
          }
        } else {
          FAIL("bad input");
        }
      }
    }
  }
  assert_resolved_rooms(resolved_rooms, dimension);

  struct cell *abstracted_rooms = NULL;
  for (int i = 0; i < 10; i++) {
    DBG("i=%d", i);
    free(abstracted_rooms);

    abstracted_rooms = abstract_rooms(rooms, len, resolved_rooms, dimension);
    struct resolved_room *new_resolved_rooms = resolve_rooms(rooms, len, abstracted_rooms, dimension);

    free_resolved_rooms(resolved_rooms);
    resolved_rooms = new_resolved_rooms;
  }

  long result = abstracted_rooms[name2idx('T')].cost[AOC_DIRECTION_WEST][AOC_DIRECTION_EAST] - 1;

  snprintf(output, OUTPUT_BUFFER_SIZE, "%ld", result);
  free_resolved_rooms(resolved_rooms);
  free(abstracted_rooms);
  for (int i = 0; i < len; i++) {
    free(rooms[i].mundane);
    free(rooms[i].recursive);
  }
  free(rooms);
}

static void solution2(const char *input, char *const output) {
  (void)input;
  snprintf(output, OUTPUT_BUFFER_SIZE, "CHRISTMAS MAGIC");
}

int main(int argc, char *argv[]) { return aoc_run(argc, argv, solution1, solution2); }
