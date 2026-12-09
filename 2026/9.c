#include <aoclib.h>
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>

enum trace {
  NS,
  EW,
  SE,
  SW,
  NE,
  NW,
};

struct state {
  bool valid_traces[6];
};

static void init_states(struct state *states, const char *board, int height, int width) {
  for (int j = 0; j < height; j++) {
    for (int i = 0; i < width; i++) {
      int idx = AOC_2D_IDX(i, j, width);
      for (int k = 0; k < 6; k++) {
        states[idx].valid_traces[k] = false;
      }

      switch (board[idx]) {
      case '#':
        break;
      case '.':
        for (int k = 0; k < 6; k++) {
          states[idx].valid_traces[k] = true;
        }
        break;
      case '|':
        states[idx].valid_traces[NS] = true;
        break;
      case '-':
        states[idx].valid_traces[EW] = true;
        break;
      case 'F':
        states[idx].valid_traces[SE] = true;
        break;
      case '7':
        states[idx].valid_traces[SW] = true;
        break;
      case 'L':
        states[idx].valid_traces[NE] = true;
        break;
      case 'J':
        states[idx].valid_traces[NW] = true;
        break;
      default:
        FAIL("bad board");
      }
    }
  }
}

static int state_count(struct state state) {
  int count = 0;
  for (enum trace t = 0; t < 6; t++) {
    if (state.valid_traces[t]) {
      count += 1;
    }
  }
  return count;
}

static enum trace state_to_trace(const struct state state) {
  ASSERT(state_count(state) == 1, "bad state");

  for (enum trace t = 0; t < 6; t++) {
    if (state.valid_traces[t]) {
      return t;
    }
  }

  FAIL("impossible");
}

static long calc_print_time(const struct state *states, int width, int height) {
  long total = 0;

  for (int j = 0; j < height; j++) {
    for (int i = 0; i < width; i++) {
      struct state state = states[AOC_2D_IDX(i, j, width)];
      if (state_count(state) != 1) {
        continue;
      }
      enum trace tile = state_to_trace(state);

      int base_value;
      switch (tile) {
      case NS:
        base_value = 2;
        break;
      case EW:
        base_value = 3;
        break;
      case SE:
        base_value = 5;
        break;
      case SW:
        base_value = 7;
        break;
      case NE:
        base_value = 11;
        break;
      case NW:
        base_value = 13;
        break;
      default:
        FAIL("bad tile %c", tile);
      }

      int position_factor = 1 + j + i * 1000;

      total += base_value * position_factor;
    }
  }

  return total;
}

__attribute__((const))
static bool trace_points_dir(enum trace trace, enum aoc_direction dir) {
  switch (dir) {
  case AOC_DIRECTION_NORTH:
    return trace == NS || trace == NE || trace == NW;
  case AOC_DIRECTION_SOUTH:
    return trace == NS || trace == SE || trace == SW;
  case AOC_DIRECTION_EAST:
    return trace == EW || trace == NE || trace == SE;
  case AOC_DIRECTION_WEST:
    return trace == EW || trace == NW || trace == SW;
  default:
    FAIL("bad dir %d", dir);
  }
}

static bool state_might_point_dir(struct state state, enum aoc_direction dir) {
  for (int t = 0; t < 6; t++) {
    if (!state.valid_traces[t]) {
      continue;
    }
    if (trace_points_dir(t, dir)) {
      return true;
    }
  }
  return false;
}

static bool state_might_not_point_dir(struct state state, enum aoc_direction dir) {
  bool any_valid = false;

  for (int t = 0; t < 6; t++) {
    if (!state.valid_traces[t]) {
      continue;
    }

    any_valid = true;
    if (!trace_points_dir(t, dir)) {
      return true;
    }
  }

  return !any_valid;
}

static enum trace dirs_to_trace(enum aoc_direction dir1, enum aoc_direction dir2) {
  enum {
    N = 1u << AOC_DIRECTION_NORTH,
    E = 1u << AOC_DIRECTION_EAST,
    S = 1u << AOC_DIRECTION_SOUTH,
    W = 1u << AOC_DIRECTION_WEST,
  };

  switch ((1 << dir1) | (1 << dir2)) {
  case N | S: return NS;
  case E | W: return EW;
  case S | E: return SE;
  case S | W: return SW;
  case N | E: return NE;
  case N | W: return NW;
  }

  FAIL("bad bits!");
}

static void get_candidates(const struct state neighbors[4], bool candidates[6]) {
  for (int i = 0; i < 6; i++) {
    candidates[i] = false;
  }

  for (int dir1 = 0; dir1 < 4; dir1++) {
    enum aoc_direction opp1 = aoc_invert_dir(dir1);
    if (!state_might_point_dir(neighbors[dir1], opp1)) {
      continue;
    }

    for (int dir2 = dir1 + 1; dir2 < 4; dir2++) {
      enum aoc_direction opp2 = aoc_invert_dir(dir2);
      if (!state_might_point_dir(neighbors[dir2], opp2)) {
        continue;
      }

      bool good = true;
      for (int other_dir = 0; other_dir < 4; other_dir++) {
        if (other_dir == dir1 || other_dir == dir2) {
          continue;
        }
        enum aoc_direction opp_other_dir = aoc_invert_dir(other_dir);

        if (!state_might_not_point_dir(neighbors[other_dir], opp_other_dir)) {
          good = false;
          break;
        }
      }
      if (!good) {
        continue;
      }

      candidates[dirs_to_trace(dir1, dir2)] = true;
    }
  }
}

static void get_neighbors(struct state *states, int x, int y, int height, int width, struct state neighbors[4]) {
  struct aoc_point orig = { .x=x, .y=y };
  for (int d = 0; d < 4; d++) {
    struct aoc_point p = aoc_point_move(orig, d);
    if (aoc_point_in_limits(p, width, height)) {
      neighbors[d] = states[AOC_2D_IDX(p.x, p.y, width)];
    } else {
      for (int i=0; i<6; i++) {
        neighbors[d].valid_traces[i] = false;
      }
    }
  }
}

static bool resolve_locally(struct state *states, const char *board, int height, int width) {
  bool changed;

  do {
    changed = false;

    for (int j = 0; j < height; j++) {
      for (int i = 0; i < width; i++) {
        int idx = AOC_2D_IDX(i, j, width);

        if (board[idx] == '#') {
          continue;
        }

        struct state current = states[idx];
        int current_count = state_count(current);

        if (current_count == 0) {
          return false;
        }

        struct state neighbors[4];
        get_neighbors(states, i, j, height, width, neighbors);

        struct state next;
        get_candidates(neighbors, next.valid_traces);

        for (int k = 0; k < 6; k++) {
          next.valid_traces[k] &= current.valid_traces[k];
        }

        int next_count = state_count(next);

        if (next_count == 0) {
          return false;
        }

        if (next_count < current_count) {
          states[idx] = next;
          changed = true;
        }
      }
    }
  } while (changed);

  return true;
}

static void solution1(const char *input, char *const output) {
  int height, width;
  char *board = aoc_parse_grid_chars(&input, &height, &width);

  struct state *states = aoc_malloc(height * width * sizeof(*states));
  init_states(states, board, height, width);

  bool outcome = resolve_locally(states, board, height, width);
  ASSERT(outcome, "bad board??");

  long res = calc_print_time(states, width, height);

#ifdef DEBUG
  int unknown = 0;
  for (int j = 0; j < height; j++) {
    for (int i = 0; i < width; i++) {
      if (state_count(states[AOC_2D_IDX(i, j, width)]) > 1) {
        unknown += 1;
      }
    }
  }
  DBG("ambiguous tiles remaining: %d", unknown);
#endif

  snprintf(output, OUTPUT_BUFFER_SIZE, "%ld", res);
  free(board);
  free(states);
}

static void trace_to_dirs(enum trace trace, enum aoc_direction dirs[2]) {
  switch (trace) {
  case NS:
    dirs[0] = AOC_DIRECTION_NORTH;
    dirs[1] = AOC_DIRECTION_SOUTH;
    break;
  case EW:
    dirs[0] = AOC_DIRECTION_EAST;
    dirs[1] = AOC_DIRECTION_WEST;
    break;
  case SE:
    dirs[0] = AOC_DIRECTION_SOUTH;
    dirs[1] = AOC_DIRECTION_EAST;
    break;
  case SW:
    dirs[0] = AOC_DIRECTION_SOUTH;
    dirs[1] = AOC_DIRECTION_WEST;
    break;
  case NE:
    dirs[0] = AOC_DIRECTION_NORTH;
    dirs[1] = AOC_DIRECTION_EAST;
    break;
  case NW:
    dirs[0] = AOC_DIRECTION_NORTH;
    dirs[1] = AOC_DIRECTION_WEST;
    break;
  default:
    FAIL("bad trace");
  }
}

#define QUEUE_SIZE 2048

struct queue {
  struct aoc_point elements[QUEUE_SIZE];
  int head;
  int tail;
};

static void queue_init(struct queue *q) {
  q->head = 0;
  q->tail = 0;
}

static bool queue_empty(const struct queue *q) {
  return q->head == q->tail;
}

static void queue_push(struct queue *q, struct aoc_point p) {
  q->elements[q->tail] = p;
  q->tail += 1;
  q->tail %= QUEUE_SIZE;
  ASSERT(!queue_empty(q), "queue full");
}

static struct aoc_point queue_pop(struct queue *q) {
  ASSERT(!queue_empty(q), "queue empty");
  struct aoc_point p = q->elements[q->head];
  q->head += 1;
  q->head %= QUEUE_SIZE;
  return p;
}

static bool could_become_one_big_loop(struct state *states, int height, int width) {
  struct aoc_point p = {0};
  bool *reachable = aoc_malloc(height * width * sizeof(*reachable));

  int unblocked_state_count = 0;
  for (int j = 0; j < height; j++) {
    for (int i = 0; i < width; i++) {
      int idx = AOC_2D_IDX(i, j, width);
      reachable[idx] = false;
      if (state_count(states[idx]) > 0) {
        unblocked_state_count += 1;
        p.x = i;
        p.y = j;
      }
    }
  }

  ASSERT(unblocked_state_count > 0, "no unblocked states");

  struct queue q;
  queue_init(&q);
  queue_push(&q, p);
  reachable[AOC_2D_IDX(p.x, p.y, width)] = true;

  int reachable_state_count = 1;
  while (!queue_empty(&q)) {
    p = queue_pop(&q);
    int idx = AOC_2D_IDX(p.x, p.y, width);

    struct state state = states[idx];
    for (int t = 0; t < 6; t++) {
      if (!state.valid_traces[t]) {
        continue;
      }

      enum aoc_direction dirs[2];
      trace_to_dirs(t, dirs);

      for (int d = 0; d < 2; d++) {
        struct aoc_point n = aoc_point_move(p, dirs[d]);

        ASSERT(n.x >= 0 && n.x < width && n.y >= 0 && n.y < height, "trace points outside grid");

        int nidx = AOC_2D_IDX(n.x, n.y, width);

        ASSERT(state_count(states[nidx]) > 0, "trace points to blocked state");

        if (reachable[nidx]) {
          continue;
        }

        reachable[nidx] = true;
        reachable_state_count += 1;
        queue_push(&q, n);
      }
    }
  }

  free(reachable);
  return unblocked_state_count == reachable_state_count;
}

struct iter_state {
  struct state *states;
};

static void stack_push(struct aoc_dynarr *stack, const struct state *states, int height, int width) {
  struct iter_state *state = aoc_dynarr_grow(stack, 1);
  size_t size = sizeof(*states) * height * width;
  state->states = aoc_malloc(size);
  memcpy(state->states, states, size);
}

static struct state *stack_pop(struct aoc_dynarr *stack) {
  struct iter_state *state = aoc_dynarr_shrink(stack, 1);
  return state->states;
}

static void stack_free_all(struct aoc_dynarr *stack) {
  for (int i = 0; i < stack->len; i++) {
    free(AOC_DYNARR_IDX(*stack, i, struct iter_state).states);
  }
  aoc_dynarr_free(stack);
}

static bool resolve_globally(struct state *orig_states, char *board, int height, int width) {
  struct aoc_dynarr stack;
  aoc_dynarr_init(&stack, sizeof(struct iter_state), 2048);
  stack_push(&stack, orig_states, height, width);

#ifdef DEBUG
  int iterations = 0;
#endif
  while (stack.len > 0) {
#ifdef DEBUG
    DBG("Iteration %d: stack len %d", iterations, stack.len);
    iterations += 1;
#endif

    struct state *states = stack_pop(&stack);

    // find the next fixed point
    if (!resolve_locally(states, board, height, width)) {
      // unsatisfiable, discard this branch
      free(states);
      continue;
    }

    if (!could_become_one_big_loop(states, height, width)) {
      // will be unsatisfiable later, discard this branch
      free(states);
      continue;
    }

    bool has_underdeterminate_cells = false;
    struct aoc_point best_cell;
    int best_cell_count = INT_MAX;
    for (int j = 0; j < height; j++) {
      for (int i = 0; i < width; i++) {
        int idx = AOC_2D_IDX(i, j, width);
        struct state current = states[idx];
        int current_count = state_count(current);
        if (current_count <= 1) {
          continue;
        }

        has_underdeterminate_cells = true;

        if (current_count < best_cell_count) {
          best_cell.x = i;
          best_cell.y = j;
          best_cell_count = current_count;
        }
      }
    }

    if (has_underdeterminate_cells) {
      int idx = AOC_2D_IDX(best_cell.x, best_cell.y, width);
      struct state current = states[idx];

      for (int t = 0; t < 6; t++) {
        if (current.valid_traces[t]) {
          struct state next;
          for (int tt = 0; tt < 6; tt++) {
            next.valid_traces[tt] = t == tt;
          }

          states[idx] = next;
          stack_push(&stack, states, height, width);
        }
      }

      free(states);
      continue;
    }

    memcpy(orig_states, states, sizeof(*states) * width * height);
    free(states);
    stack_free_all(&stack);
    return true;
  }

  stack_free_all(&stack);
  return false;
}

static void solution2(const char *input, char *const output) {
  int height, width;
  char *board = aoc_parse_grid_chars(&input, &height, &width);

  struct state *states = aoc_malloc(height * width * sizeof(*states));
  init_states(states, board, height, width);

  bool outcome = resolve_globally(states, board, height, width);
  ASSERT(outcome, "bad board?");

  long res = calc_print_time(states, width, height);

  snprintf(output, OUTPUT_BUFFER_SIZE, "%ld", res);
  free(board);
  free(states);
}

int main(int argc, char *argv[]) { return aoc_run(argc, argv, solution1, solution2); }
