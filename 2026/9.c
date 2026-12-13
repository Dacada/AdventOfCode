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
  unsigned valid_traces;
};

static inline bool get_valid_trace(unsigned valid_traces, int i) { return (valid_traces & (1U << i)) != 0; }

static inline void set_valid_trace(unsigned *valid_traces, int i, bool val) {
  if (val) {
    *valid_traces |= 1U << i;
  } else {
    *valid_traces &= ~(1U << i);
  }
}

static inline void merge_valid_traces(unsigned *traces1, unsigned traces2) {
  *traces1 &= traces2;
}

static inline int count_valid_traces(unsigned valid_traces) {
  return __builtin_popcount(valid_traces);
}

__attribute__((pure))
static inline enum trace first_valid_trace(unsigned valid_traces) {
  if (valid_traces == 0) {
    FAIL("no valid traces");
  }

  return __builtin_ctz(valid_traces);
}

static inline void clear_valid_traces(unsigned *valid_traces) {
  *valid_traces = 0;
}

static inline void set_all_valid_traces(unsigned *valid_traces) {
  *valid_traces = 0x3F;
}

static inline void single_valid_trace(unsigned *valid_traces, enum trace t) {
  *valid_traces = 1U << t;
}

static void init_states(struct state *states, const char *board, int height, int width) {
  for (int j = 0; j < height; j++) {
    for (int i = 0; i < width; i++) {
      int idx = AOC_2D_IDX(i, j, width);
      clear_valid_traces(&states[idx].valid_traces);

      switch (board[idx]) {
      case '#':
        break;
      case '.':
        set_all_valid_traces(&states[idx].valid_traces);
        break;
      case '|':
        set_valid_trace(&states[idx].valid_traces, NS, true);
        break;
      case '-':
        set_valid_trace(&states[idx].valid_traces, EW, true);
        break;
      case 'F':
        set_valid_trace(&states[idx].valid_traces, SE, true);
        break;
      case '7':
        set_valid_trace(&states[idx].valid_traces, SW, true);
        break;
      case 'L':
        set_valid_trace(&states[idx].valid_traces, NE, true);
        break;
      case 'J':
        set_valid_trace(&states[idx].valid_traces, NW, true);
        break;
      default:
        FAIL("bad board");
      }
    }
  }
}

static int state_count(struct state state) {
  return count_valid_traces(state.valid_traces);
}

static enum trace state_to_trace(const struct state state) {
  ASSERT(state_count(state) == 1, "bad state");
  return first_valid_trace(state.valid_traces);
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

static const unsigned direction_masks[4] = {
    [AOC_DIRECTION_NORTH] = (1U << NS) | (1U << NE) | (1U << NW),
    [AOC_DIRECTION_SOUTH] = (1U << NS) | (1U << SE) | (1U << SW),
    [AOC_DIRECTION_EAST] = (1U << EW) | (1U << NE) | (1U << SE),
    [AOC_DIRECTION_WEST] = (1U << EW) | (1U << NW) | (1U << SW),
};

static inline bool state_might_point_dir(struct state state, enum aoc_direction dir) {
  return (state.valid_traces & direction_masks[dir]) != 0;
}

static inline bool state_might_not_point_dir(struct state state, enum aoc_direction dir) {
  return state.valid_traces == 0 || (state.valid_traces & ~direction_masks[dir]) != 0;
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

static void get_candidates(const struct state neighbors[4], unsigned *candidates) {
  clear_valid_traces(candidates);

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

      set_valid_trace(candidates, dirs_to_trace(dir1, dir2), true);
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
      clear_valid_traces(&neighbors[d].valid_traces);
    }
  }
}

static bool resolve_locally(struct aoc_queue *positions, struct state *states, const char *board, int height, int width) {
  while (!aoc_queue_empty(positions)) {
    struct aoc_point p = *(struct aoc_point *)aoc_queue_pop(positions);
    int idx = AOC_2D_IDX(p.x, p.y, width);

    if (board[idx] == '#') {
      continue;
    }

    struct state current = states[idx];
    if (current.valid_traces == 0) {
      return false;
    }

    struct state neighbors[4];
    get_neighbors(states, p.x, p.y, height, width, neighbors);

    struct state next;
    get_candidates(neighbors, &next.valid_traces);

    merge_valid_traces(&next.valid_traces, current.valid_traces);

    if (next.valid_traces == 0) {
      return false;
    }

    if (next.valid_traces != current.valid_traces) {
      states[idx] = next;
      for (int i = 0; i < 4; i++) {
        struct aoc_point q = aoc_point_move(p, i);
        if (aoc_point_in_limits(q, width, height)) {
          *(struct aoc_point *)aoc_queue_push(positions) = q;
        }
      }
    }
  }

  return true;
}

static void solution1(const char *input, char *const output) {
  int height, width;
  char *board = aoc_parse_grid_chars(&input, &height, &width);

  struct state *states = aoc_malloc(height * width * sizeof(*states));
  init_states(states, board, height, width);

  struct aoc_queue positions;
  aoc_queue_init(&positions, sizeof(struct aoc_point), 16);
  for (int j = 0; j < height; j++) {
    for (int i = 0; i < width; i++) {
      struct aoc_point *p = aoc_queue_push(&positions);
      p->x = i;
      p->y = j;
    }
  }

  bool outcome = resolve_locally(&positions, states, board, height, width);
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
  aoc_queue_free(&positions);
  free(board);
  free(states);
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

  struct aoc_queue queue;
  struct aoc_queue *q = &queue;
  aoc_queue_init(q, sizeof(struct aoc_point), 11);
  *(struct aoc_point*)aoc_queue_push(q) = p;

  reachable[AOC_2D_IDX(p.x, p.y, width)] = true;

  int reachable_state_count = 1;
  while (!aoc_queue_empty(q)) {
    p = *(struct aoc_point *)aoc_queue_pop(q);
    int idx = AOC_2D_IDX(p.x, p.y, width);

    struct state state = states[idx];
    for (int d = 0; d < 4; d++) {
      if (!state_might_point_dir(state, d)) {
        continue;
      }

      struct aoc_point n = aoc_point_move(p, d);

      ASSERT(n.x >= 0 && n.x < width && n.y >= 0 && n.y < height, "trace points outside grid");

      int nidx = AOC_2D_IDX(n.x, n.y, width);

      ASSERT(state_count(states[nidx]) > 0, "trace points to blocked state");

      if (reachable[nidx]) {
        continue;
      }

      reachable[nidx] = true;
      reachable_state_count += 1;
      *(struct aoc_point *)aoc_queue_push(q) = n;
    }
  }

  aoc_queue_free(q);
  free(reachable);
  return unblocked_state_count == reachable_state_count;
}

struct iter_state {
  struct aoc_point changed;
  struct state *states;
};

static void stack_push(struct aoc_dynarr *stack, const struct state *states, struct aoc_point changed, int height, int width) {
  struct iter_state *state = aoc_dynarr_grow(stack, 1);
  size_t size = sizeof(*states) * height * width;
  state->states = aoc_malloc(size);
  state->changed = changed;
  memcpy(state->states, states, size);
}

static struct state *stack_pop(struct aoc_dynarr *stack, struct aoc_point *changed) {
  struct iter_state *state = aoc_dynarr_shrink(stack, 1);
  *changed = state->changed;
  return state->states;
}

static void stack_free_all(struct aoc_dynarr *stack) {
  for (int i = 0; i < stack->len; i++) {
    free(AOC_DYNARR_IDX(*stack, i, struct iter_state).states);
  }
  aoc_dynarr_free(stack);
}

static bool resolve_globally(struct state *orig_states, char *board, int height, int width) {
  struct aoc_queue queue;
  aoc_queue_init(&queue, sizeof(struct aoc_point), 11);

  struct aoc_dynarr stack;
  aoc_dynarr_init(&stack, sizeof(struct iter_state), 2048);
  stack_push(&stack, orig_states, (struct aoc_point){0, 0}, height, width);

#ifdef DEBUG
  int iterations = 0;
#endif
  while (stack.len > 0) {
#ifdef DEBUG
    DBG("Iteration %d: stack len %d", iterations, stack.len);
    iterations += 1;
#endif

    struct aoc_point changed;
    struct state *states = stack_pop(&stack, &changed);

    aoc_queue_reset(&queue);
    for (int i = 0; i < 4; i++) {
      struct aoc_point q = aoc_point_move(changed, i);
      if (aoc_point_in_limits(q, width, height)) {
        *(struct aoc_point *)aoc_queue_push(&queue) = q;
      }
    }
    *(struct aoc_point *)aoc_queue_push(&queue) = changed;

    // find the next fixed point
    if (!resolve_locally(&queue, states, board, height, width)) {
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
    struct aoc_point best_cell = {.x=-1, .y=-1};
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
      ASSERT(best_cell.x >= 0 && best_cell.y >= 0, "no best cell?");

      int idx = AOC_2D_IDX(best_cell.x, best_cell.y, width);
      struct state current = states[idx];

      unsigned remaining = current.valid_traces;

      while (remaining) {
        struct state next;
        next.valid_traces = remaining & -remaining;

        remaining &= remaining - 1;

        states[idx] = next;
        stack_push(&stack, states, best_cell, height, width);
      }

      free(states);
      continue;
    }

    memcpy(orig_states, states, sizeof(*states) * width * height);
    free(states);
    aoc_queue_free(&queue);
    stack_free_all(&stack);
    return true;
  }

  aoc_queue_free(&queue);
  stack_free_all(&stack);
  return false;
}

static void solution2(const char *input, char *const output) {
  int height, width;
  char *board = aoc_parse_grid_chars(&input, &height, &width);

  struct state *states = aoc_malloc(height * width * sizeof(*states));
  init_states(states, board, height, width);

  struct aoc_queue positions;
  aoc_queue_init(&positions, sizeof(struct aoc_point), 16);
  for (int j = 0; j < height; j++) {
    for (int i = 0; i < width; i++) {
      struct aoc_point *p = aoc_queue_push(&positions);
      p->x = i;
      p->y = j;
    }
  }

  bool outcome = resolve_locally(&positions, states, board, height, width);
  ASSERT(outcome, "bad board??");

  outcome = resolve_globally(states, board, height, width);
  ASSERT(outcome, "bad board?");

  long res = calc_print_time(states, width, height);

  snprintf(output, OUTPUT_BUFFER_SIZE, "%ld", res);
  aoc_queue_free(&positions);
  free(board);
  free(states);
}

int main(int argc, char *argv[]) { return aoc_run(argc, argv, solution1, solution2); }
