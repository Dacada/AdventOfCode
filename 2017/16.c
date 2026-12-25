#include <aoclib.h>
#include <stdint.h>
#include <stdio.h>

enum move_type {
  MOVE_SPIN,
  MOVE_EXCHANGE,
  MOVE_PARTNER,
};

struct move {
  enum move_type type;
  int a;
  int b;
};

static bool parse_move(const char **input, void *val) {
  struct move *move = val;
  if (**input == '\0') {
    return false;
  }

  char c = **input;
  *input += 1;
  switch (c) {
  case 's':
    move->type = MOVE_SPIN;
    move->a = aoc_parse_int(input);
    break;
  case 'x':
    move->type = MOVE_EXCHANGE;
    move->a = aoc_parse_int(input);
    aoc_expect_char(input, '/');
    move->b = aoc_parse_int(input);
    break;
  case 'p':
    move->type = MOVE_PARTNER;
    move->a = **input - 'a';
    *input += 1;
    aoc_expect_char(input, '/');
    move->b = **input - 'a';
    *input += 1;
    break;
  default:
    FAIL("parse error");
  }

  if (**input == ',') {
    *input += 1;
  }
  aoc_skip_space(input);

  return true;
}

#define SHIFT(i) (4 * (i))
#define MASK(i) ((((uint64_t)1 << 4) - 1) << SHIFT(i))

static uint64_t from_string(const char state[16]) {
  uint64_t res = 0;
  for (int i = 0; i < 16; i++) {
    res |= (uint64_t)(state[i] - 'a') << SHIFT(i);
  }
  return res;
}

static void to_string(uint64_t state, char res[16]) {
  for (int i = 0; i < 16; i++) {
    res[i] = 'a' + ((state & MASK(i)) >> SHIFT(i));
  }
}

static inline uint64_t apply(struct move move, uint64_t state) {
  switch (move.type) {
  case MOVE_SPIN:
    ASSERT(move.a >= 1 && move.a <= 15, "bad spin %d", move.a);
    return (state << SHIFT(move.a)) | (state >> SHIFT(16 - move.a));
  case MOVE_EXCHANGE: {
    ASSERT(move.a >= 0 && move.a <= 15, "bad exchange %d", move.a);
    ASSERT(move.b >= 0 && move.b <= 15, "bad exchange %d", move.b);
    uint64_t diff = ((state >> SHIFT(move.a)) ^ (state >> SHIFT(move.b))) & 0xF;
    return state ^ ((diff << SHIFT(move.a)) | (diff << SHIFT(move.b)));
  }
  case MOVE_PARTNER: {
    ASSERT(move.a >= 0 && move.a <= 15, "bad exchange %d", move.a);
    ASSERT(move.b >= 0 && move.b <= 15, "bad exchange %d", move.b);

#define NIBBLES 0x1111111111111111ULL
#define MATCH(n)                                                                                                       \
  ({                                                                                                                   \
    uint64_t x = state ^ ((n) * NIBBLES);                                                                              \
    x |= x >> 2;                                                                                                       \
    x |= x >> 1;                                                                                                       \
    ~x &NIBBLES;                                                                                                       \
  })

    uint64_t a = move.a;
    uint64_t b = move.b;
    uint64_t mask = MATCH(a) | MATCH(b);
    return state ^ (mask * (a ^ b));

#undef MATCH
#undef NIBBLES
  }
  default:
    FAIL("bad move type %d", move.type);
  }
}

#undef MASK
#undef SHIFT

static uint64_t dance(uint64_t state, struct move *moves, int len) {
  for (int i = 0; i < len; i++) {
    state = apply(moves[i], state);
  }
  return state;
}

static void solution1(const char *input, char *const output) {
  int len;
  struct move *moves = aoc_parse_sequence(&input, &len, sizeof(*moves), 128, parse_move);

  uint64_t state = from_string("abcdefghijklmnop");
  state = dance(state, moves, len);

  char res[16];
  to_string(state, res);

  snprintf(output, OUTPUT_BUFFER_SIZE, "%.*s", 16, res);
  free(moves);
}

static void solution2(const char *input, char *const output) {
  int len;
  struct move *moves = aoc_parse_sequence(&input, &len, sizeof(*moves), 128, parse_move);

  uint64_t state = from_string("abcdefghijklmnop");
  uint64_t initial_state = state;

  int repeat;
  for (repeat=0;; repeat++) {
    state = dance(state, moves, len);
    if (state == initial_state) {
      break;
    }
  }
  repeat++; // account for the last dance since break doesn't increment repeat

  int reminder = 1000000000 % repeat;
  for (int i=0; i<reminder; i++) {
    state = dance(state, moves, len);
  }

  char res[16];
  to_string(state, res);

  snprintf(output, OUTPUT_BUFFER_SIZE, "%.*s", 16, res);
  free(moves);
}

int main(int argc, char *argv[]) { return aoc_run(argc, argv, solution1, solution2); }
