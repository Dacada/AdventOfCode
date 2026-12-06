#include <aoclib.h>
#include <stdio.h>
#include <limits.h>

#define MAX_VERTICES 2048

struct vertex {
  bool exists;
  int adjacency[4];

  bool processed;
  struct aoc_point coords;
};

static struct vertex vertices[MAX_VERTICES];

static void ensure_exists(int vertex_idx) {
  struct vertex *v = &vertices[vertex_idx];

  if (!v->exists) {
    v->exists = true;
    for (int i = 0; i < 4; i++) {
      v->adjacency[i] = -1;
    }
  }
}

static void add_adjacency(int vertex_idx, int neighbor) {
  ensure_exists(vertex_idx);
  struct vertex *v = &vertices[vertex_idx];

  int i;
  for (i = 0; i < 4; i++) {
    if (v->adjacency[i] == -1) {
      break;
    }
  }
  ASSERT(v->adjacency[i] == -1, "too many neighbors");

  v->adjacency[i] = neighbor;
}

static void parse_adjacency(const char **input, int vertex_idx) {
  for (;;) {
    int neighbor = aoc_parse_int(input);
    add_adjacency(vertex_idx, neighbor);
    add_adjacency(neighbor, vertex_idx);

    if (**input == ',') {
      *input += 1;
    } else {
      break;
    }
  }

  aoc_skip_space(input);
}

static void parse_line(const char **input) {
  int vertex_idx = aoc_parse_int(input);
  aoc_expect_char(input, '-');
  parse_adjacency(input, vertex_idx);
}

static void parse_input(const char **input) {
  while (**input != '\0') {
    parse_line(input);
  }
}

static int count_neighbors(int v) {
  for (int i = 0; i < 4; i++) {
    if (vertices[v].adjacency[i] == -1) {
      return i;
    }
  }
  return 4;
}

static int by_coord[MAX_VERTICES][MAX_VERTICES];

static void set_coord(int v, struct aoc_point coords) {
  vertices[v].coords = coords;
  vertices[v].processed = true;
  by_coord[coords.y][coords.x] = v;
}

static void remove_neighbor(int v, int n) {
  int *a = vertices[v].adjacency;

  for (int i = 0; i < 4; i++) {
    if (a[i] == n) {
      for (int j = i; j < 3; j++) {
        a[j] = a[j + 1];
      }
      a[3] = -1;
      return;
    }
  }
}

static void disconnect(int v) {
  for (int i = 0; i < 4; i++) {
    int *n = &vertices[v].adjacency[i];
    if (*n == -1) {
      break;
    }
    remove_neighbor(*n, v);
    *n = -1;
  }
}

static void do_the_peeling(int corner, int east_neighbor, int xy) {
  static int seen[MAX_VERTICES];
  static int seen_len;

  seen_len = 0;

  int initial_corner = corner;
  set_coord(corner, (struct aoc_point){xy, xy});
  seen[seen_len++] = corner;

  int prev = corner;
  int curr = east_neighbor;
  struct aoc_point dir = {.x = 1, .y = 0};
  for (;;) {
    if (vertices[curr].processed) {
      ASSERT(curr == initial_corner, "unexpected loop");
      break;
    }

    struct aoc_point coord = vertices[prev].coords;
    coord.x += dir.x;
    coord.y += dir.y;

    DBG("%d,%d", coord.x, coord.y);
    set_coord(curr, coord);
    seen[seen_len++] = curr;

    int neighbor_count = count_neighbors(curr);

    if (neighbor_count == 2) {
      DBG("corner");
      if (dir.x == 1) {
        dir.x = 0;
        dir.y = 1;
      } else if (dir.y == 1) {
        dir.x = -1;
        dir.y = 0;
      } else if (dir.x == -1) {
        dir.x = 0;
        dir.y = -1;
      } else if (dir.y == -1) {
        FAIL("should have broken already");
      } else {
        FAIL("unexpected dir");
      }
    } else if (neighbor_count != 3) {
      FAIL("unexpected");
    }

    int neighbor_that_is_prev = -1;
    int neighbor_that_is_inner = -1;
    int neighbor_that_is_next = -1;
    for (int i = 0; i < 4; i++) {
      int n = vertices[curr].adjacency[i];
      if (n == -1) {
        break;
      }

      if (n == prev) {
        ASSERT(neighbor_that_is_prev == -1, "too many");
        neighbor_that_is_prev = n;
      } else if (count_neighbors(n) == 4) {
        ASSERT(neighbor_that_is_inner == -1, "too many");
        neighbor_that_is_inner = n;
      } else {
        ASSERT(neighbor_that_is_next == -1, "too many");
        neighbor_that_is_next = n;
      }
    }
    ASSERT(neighbor_that_is_prev != -1, "no prev");
    if (neighbor_that_is_inner == -1) {
      ASSERT(count_neighbors(curr) == 2, "no inner");
    }
    ASSERT(neighbor_that_is_next != -1, "no next");

    prev = curr;
    curr = neighbor_that_is_next;
  }

  for (int i = 0; i < seen_len; i++) {
    disconnect(seen[i]);
  }
}

static bool peel_edge(int corner, int east_neighbor, int xy, int *next_corner, int *next_east_neighbor) {
  int third = -1;
  *next_corner = -1;
  for (int i = 0; i < 4; i++) {
    int n = vertices[east_neighbor].adjacency[i];
    if (n == -1) {
      break;
    }

    int c = count_neighbors(n);
    if (n == corner) {
      continue;
    }
    if (c == 4) {
      ASSERT(*next_corner == -1, "too many next corners");
      *next_corner = n;
    }
    if (c == 3 || c == 2) {
      ASSERT(third == -1, "too many thirds");
      third = n;
    }
  }
  ASSERT(*next_corner != -1, "no next corner");
  ASSERT(third != -1, "no third");

  bool done_after_this = count_neighbors(third) == 2;

  *next_east_neighbor = -1;
  for (int i = 0; i < 4; i++) {
    int n = vertices[third].adjacency[i];
    if (n == -1) {
      break;
    }

    int c = count_neighbors(n);

    if (n == east_neighbor) {
      continue;
    }
    if (c == 3) {
      continue;
    }
    if (c == 4) {
      ASSERT(*next_east_neighbor == -1, "too many east neighbors");
      *next_east_neighbor = n;
    }
  }
  if (*next_east_neighbor == -1) {
    ASSERT(done_after_this, "if we can't find the next east neighbor it must be because third is a corner and we are on the last layer!");
  }

  do_the_peeling(corner, east_neighbor, xy);

  return done_after_this;
}

static void assign_all_coords(void) {
  for (int j = 0; j < MAX_VERTICES; j++) {
    for (int i = 0; i < MAX_VERTICES; i++) {
      by_coord[j][i] = -1;
    }
  }

  int corner = -1;
  for (int i = 0; i < MAX_VERTICES; i++) {
    if (!vertices[i].exists) {
      continue;
    }

    if (count_neighbors(i) == 2) {
      corner = i;
      break;
    }
  }
  ASSERT(corner != -1, "no corners");

  int east_neighbor = vertices[corner].adjacency[0];

  for (int i = 0;; i++) {
    int next_corner, next_east_neighbor;
    bool done = peel_edge(corner, east_neighbor, i, &next_corner, &next_east_neighbor);

    if (done) {
      set_coord(next_corner, (struct aoc_point){i+1, i+1});
      break;
    }

    corner = next_corner;
    east_neighbor = next_east_neighbor;
  }
}

static struct aoc_point find_last() {
  struct aoc_point last = {.x=0, .y=0};
  for (int i = 0; i < MAX_VERTICES; i++) {
    struct vertex v = vertices[i];
    if (v.coords.x > last.x) {
      last.x = v.coords.x;
    }
    if (v.coords.y > last.y) {
      last.y = v.coords.y;
    }
  }
  return last;
}

static void solution1(const char *input, char *const output) {
  parse_input(&input);

#ifdef DEBUG
  for (int i = 0; i < MAX_VERTICES; i++) {
    if (!vertices[i].exists) {
      continue;
    }

    fprintf(stderr, "%d: ", i);
    for (int j = 0; j < 4; j++) {
      if (vertices[i].adjacency[j] == -1) {
        break;
      }

      fprintf(stderr, "%d,", vertices[i].adjacency[j]);
    }
    fprintf(stderr, "\n");
  }
#endif

  assign_all_coords();

  struct aoc_point last = find_last();
  DBG("last=%d,%d", last.x, last.y);

  int middle = by_coord[last.y / 2][last.x / 2];

  snprintf(output, OUTPUT_BUFFER_SIZE, "%d", middle);
}

static struct aoc_point apply_transformation(struct aoc_point p, bool swap_axes, bool flip_x, bool flip_y,
                                             struct aoc_point last) {
  if (swap_axes) {
    int tmp = p.x;
    p.x = p.y;
    p.y = tmp;
  }

  if (flip_x) {
    p.x = last.x - p.x;
  }

  if (flip_y) {
    p.y = last.y - p.y;
  }

  return p;
}

static void solution2(const char *input, char *const output) {
  parse_input(&input);
  assign_all_coords();
  struct aoc_point last = find_last();

  struct aoc_point coords = {-1, -1};
  for (int swap_axes = 0; swap_axes <= 1; swap_axes++) {
    for (int flip_x = 0; flip_x <= 1; flip_x++) {
      for (int flip_y = 0; flip_y <= 1; flip_y++) {
        struct aoc_point na = apply_transformation(vertices[1].coords, swap_axes, flip_x, flip_y, last);
        int dx = 47 - na.x;
        int dy = 30 - na.y;

        struct aoc_point nb = apply_transformation(vertices[2].coords, swap_axes, flip_x, flip_y, last);
        nb.x += dx;
        nb.y += dy;
        if (nb.x != 29 || nb.y != 59) {
          continue;
        }

        struct aoc_point nc = apply_transformation(vertices[3].coords, swap_axes, flip_x, flip_y, last);
        nc.x += dx;
        nc.y += dy;
        if (nc.x != 56 || nc.y != 35) {
          continue;
        }

        coords = apply_transformation(vertices[2026].coords, swap_axes, flip_x, flip_y, last);
        coords.x += dx;
        coords.y += dy;
      }
    }
  }

  snprintf(output, OUTPUT_BUFFER_SIZE, "%d,%d", coords.x, coords.y);
}

int main(int argc, char *argv[]) { return aoc_run(argc, argv, solution1, solution2); }
