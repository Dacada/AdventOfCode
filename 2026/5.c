#include <aoclib.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum button_type {
  APPEND,
  MULTIPLY,
  DIVIDE,
  REPLACE,
  OCTAL,
  BACKSPACE,
};

struct button {
  enum button_type type;
};

struct button_append {
  struct button base;
  int num;
};

__attribute__((pure))
static int apply_append(int n, struct button_append *b) {
  n *= 10;
  n += b->num;
  return n;
}

struct button_multiply {
  struct button base;
  int num;
};

__attribute__((pure))
static int apply_multiply(int n, struct button_multiply *b) {
  return n * b->num;
}

struct button_divide {
  struct button base;
  int num;
};


__attribute__((pure))
static int apply_divide(int n, struct button_divide *b) {
  return n / b->num;
}

struct button_replace {
  struct button base;
  int from;
  int to;
};

__attribute__((pure))
static int apply_replace(int n, struct button_replace *b) {
  if (n == 0 && b->from == 0) {
    return b->to;
  }

  for (int p = 1; p <= n; p *= 10) {
    int d = (n / p) % 10;
    if (d == b->from) {
      n = n / (p * 10) * (p * 10) + b->to * p + n % p;
    }
  }
  return n;
}

struct button_octal {
  struct button base;
};

__attribute__((const))
static int apply_octal(int n, struct button_octal *b) {
  (void)b;
  int m = 0;
  int p = 1;
  while (n > 0) {
    m += (n % 8) * p;
    p *= 10;
    n /= 8;
  }
  return m;
}

struct button_backspace {
  struct button base;
};

__attribute__((const))
static int apply_backspace(int n, struct button_backspace *b) {
  (void)b;
  return n / 10;
}


__attribute__((pure))
static int apply_button(int n, struct button *button) {
  int res;
  switch (button->type) {
  case APPEND:
    res = apply_append(n, (struct button_append *)button);
    break;
  case MULTIPLY:
    res = apply_multiply(n, (struct button_multiply *)button);
    break;
  case DIVIDE:
    res = apply_divide(n, (struct button_divide *)button);
    break;
  case REPLACE:
    res = apply_replace(n, (struct button_replace *)button);
    break;
  case OCTAL:
    res = apply_octal(n, (struct button_octal *)button);
    break;
  case BACKSPACE:
    res = apply_backspace(n, (struct button_backspace *)button);
    break;
  default:
    FAIL("impossible");
  }

  if (res >= 10000) {
    return n;
  }

  return res;
}

#ifdef DEBUG
static void print_button(struct button *button) {
  switch (button->type) {
  case APPEND: fprintf(stderr, "[%d]", ((struct button_append*)button)->num); break;
  case MULTIPLY: fprintf(stderr, "[*%d]", ((struct button_multiply*)button)->num); break;
  case DIVIDE: fprintf(stderr, "[/%d]", ((struct button_divide*)button)->num); break;
  case REPLACE: fprintf(stderr, "[%d->%d]", ((struct button_replace*)button)->from, ((struct button_replace*)button)->to); break;
  case OCTAL: fprintf(stderr, "[oct]"); break;
  case BACKSPACE: fprintf(stderr, "[bksp]"); break;
  }
}
#endif

static bool parse_button(const char **input, void *generic_ret) {
  struct button **ret = generic_ret;

  if (**input == '\0') {
    return false;
  }

  aoc_expect_char(input, '[');

  struct button base;
  int operand1 = -1;
  int operand2 = -1;
  if (**input == '*') {
    base.type = MULTIPLY;
    *input += 1;
    operand1 = aoc_parse_int(input);
    aoc_expect_char(input, ']');
  } else if (**input == '/') {
    base.type = DIVIDE;
    *input += 1;
    operand1 = aoc_parse_int(input);
    aoc_expect_char(input, ']');
  } else if (**input == 'o') {
    base.type = OCTAL;
    aoc_expect_text(input, "oct]", 4);
  } else if (**input == 'b') {
    base.type = BACKSPACE;
    aoc_expect_text(input, "bksp]", 5);
  } else {
    operand1 = aoc_parse_int(input);
    if (**input == '-') {
      base.type = REPLACE;
      aoc_expect_text(input, "->", 2);
      operand2 = aoc_parse_int(input);
      aoc_expect_char(input, ']');
      ASSERT(operand1 < 10 && operand2 < 10, "invalid replace");
    } else {
      base.type = APPEND;
      aoc_expect_char(input, ']');
      ASSERT(operand1 < 10, "invalid append");
    }
  }
  aoc_skip_space(input);

  switch (base.type) {
  case APPEND: {
    struct button_append *b = aoc_malloc(sizeof(*b));
    b->base = base;
    b->num = operand1;
    *ret = &b->base;
  }
    break;
  case MULTIPLY: {
    struct button_multiply *b = aoc_malloc(sizeof(*b));
    b->base = base;
    b->num = operand1;
    *ret = &b->base;
  }
    break;
  case DIVIDE: {
    struct button_divide *b = aoc_malloc(sizeof(*b));
    b->base = base;
    b->num = operand1;
    *ret = &b->base;
  }
    break;
  case REPLACE: {
    struct button_replace *b = aoc_malloc(sizeof(*b));
    b->base = base;
    b->from = operand1;
    b->to = operand2;
    *ret = &b->base;
  }
    break;
  case OCTAL: {
    struct button_octal *b = aoc_malloc(sizeof(*b));
    b->base = base;
    *ret = &b->base;
  }
    break;
  case BACKSPACE: {
    struct button_backspace *b = aoc_malloc(sizeof(*b));
    b->base = base;
    *ret = &b->base;
  }
    break;
  }

  return true;
}

struct recorded_number {
  bool init;
#ifdef DEBUG
  int parent;
  struct button *parent_button;
#endif
};

static struct recorded_number recorded_numbers[10000];

static void solution(const char *input, char *const output, int limit) {
  int len_buttons;
  struct button **buttons = aoc_parse_sequence(&input, &len_buttons, sizeof(struct button*), 16, parse_button);

  struct aoc_dynarr working_numbers;
  aoc_dynarr_init(&working_numbers, sizeof(int), 32);

  recorded_numbers[0].init = true;
#ifdef DEBUG
  recorded_numbers[0].parent = -1;
#endif
  int *zero = aoc_dynarr_grow(&working_numbers, 1);
  *zero = 0;

  if (limit == -1) {
    // arbitrary unreachable bound
    limit = 10000;
  }

  for (int i = 0; i < limit; i++) {
    int *working_numbers_copy = aoc_malloc(working_numbers.size * working_numbers.len);
    memcpy(working_numbers_copy, working_numbers.data, working_numbers.size * working_numbers.len);
    int len_working_numbers = working_numbers.len;

    aoc_dynarr_truncate(&working_numbers);

    bool changed = false;
    for (int j = 0; j < len_working_numbers; j++) {
      for (int k = 0; k < len_buttons; k++) {
        int n = working_numbers_copy[j];
        int val = apply_button(n, buttons[k]);

        if (recorded_numbers[val].init) {
          continue;
        }

        changed = true;

        recorded_numbers[val].init = true;
#ifdef DEBUG
        recorded_numbers[val].parent = n;
        recorded_numbers[val].parent_button = buttons[k];
#endif
        int *new = aoc_dynarr_grow(&working_numbers, 1);
        *new = val;
      }
    }

    free(working_numbers_copy);

    if (!changed) {
      break;
    }
  }

  aoc_dynarr_free(&working_numbers);

  int total = 0;
  for (int i = 0; i < 10000; i++) {
    if (!recorded_numbers[i].init) {
      continue;
    }

    total += i;

#ifdef DEBUG
    fprintf(stderr, "%d: ", i);
    if (recorded_numbers[i].parent == -1) {
      fprintf(stderr, "(no buttons pushed)\n");
      continue;
    }

    struct aoc_dynarr buttons_for_this_number;
    aoc_dynarr_init(&buttons_for_this_number, sizeof(struct button *), 16);

    int k = i;
    while (recorded_numbers[k].parent != -1) {
      struct button **b = aoc_dynarr_grow(&buttons_for_this_number, 1);
      *b = recorded_numbers[k].parent_button;
      k = recorded_numbers[k].parent;
    }

    for (int j = buttons_for_this_number.len - 1; j >= 0; j--) {
      print_button(AOC_DYNARR_IDX(buttons_for_this_number, j, struct button*));
    }

    fprintf(stderr, "\n");

    aoc_dynarr_free(&buttons_for_this_number);
#endif
  }

  snprintf(output, OUTPUT_BUFFER_SIZE, "%d", total);

  for (int i = 0; i < len_buttons; i++) {
    free(buttons[i]);
  }
  free(buttons);
}

static void solution1(const char *input, char *const output) {
  solution(input, output, 3);
}

static void solution2(const char *input, char *const output) {
  solution(input, output, -1);
}

int main(int argc, char *argv[]) { return aoc_run(argc, argv, solution1, solution2); }
