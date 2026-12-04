#include <aoclib.h>
#include <stdio.h>

struct pattern {
  int len;
  char colors[8];
};

static struct pattern parse_barcode(const char **input) {
  struct pattern barcode;

  int i=0;
  while (**input != '\0' && **input != '\n') {
    char c = **input;

#ifdef DEBUG
    bool any = false;
    for (int j = 0; j < 7; j++) {
      if (c == "roygbv?"[j]) {
        any = true;
        break;
      }
    }
    ASSERT(any, "parse errror %c", c);
#endif

    barcode.colors[i++] = c;
    *input += 1;
  }
  barcode.len = i;

  aoc_skip_space(input);
  return barcode;
}

static struct pattern *parse_input(const char **input, int *len) {
  struct aoc_dynarr arr;
  aoc_dynarr_init(&arr, sizeof(struct pattern), 64);

  while (**input != '\0') {
    struct pattern *barcode = aoc_dynarr_grow(&arr, 1);
    *barcode = parse_barcode(input);
  }

  *len = arr.len;
  return arr.data;
}

#define MAX_CANDIDATE_LEN (1<<11)
static char candidate[MAX_CANDIDATE_LEN];

static int shortest_subpattern(char *pattern_colors, int pattern_len) {
  for (int candidate_len = 1; candidate_len < pattern_len; candidate_len++) {
    if (candidate_len >= MAX_CANDIDATE_LEN) {
      FAIL("result too long");
    }

    DBG("  - Attempt len=%d", candidate_len);

    for (int i = 0; i < candidate_len; i++) {
      candidate[i] = '?';
    }

    bool found = true;
    for (int i = 0; i < pattern_len; i++) {
      if (pattern_colors[i] == '?') {
        continue;
      } else if (candidate[i % candidate_len] == '?') {
        candidate[i % candidate_len] = pattern_colors[i];
        continue;
      } else if (candidate[i % candidate_len] == pattern_colors[i]) {
        continue;
      } else {
        found = false;
        DBG("    - Impossible [%.*s]", candidate_len, candidate);
        break;
      }
    }

    if (found) {
      DBG("    - Found [%.*s]", candidate_len, candidate);
      return candidate_len;
    }
  }
  return pattern_len;
}

static void solution1(const char *input, char *const output) {
  int len;
  struct pattern *barcodes = parse_input(&input, &len);

  int total = 0;
  for (int i = 0; i < len; i++) {
    struct pattern barcode = barcodes[i];
    DBG("> CHECKING: %.*s", barcode.len, barcode.colors);
    int val = shortest_subpattern(barcode.colors, barcode.len);
    DBG("  Result: %d", val);
    total += val;
  }

  snprintf(output, OUTPUT_BUFFER_SIZE, "%d", total);
  free(barcodes);
}

static char *parse_input_2(const char **input, int *len) {
  struct aoc_dynarr arr;
  aoc_dynarr_init(&arr, 1, 256);

  while (**input != '\0') {
    if (**input != '\n') {
      char *c = aoc_dynarr_grow(&arr, 1);
      *c = **input;

#ifdef DEBUG
    bool any = false;
    for (int j = 0; j < 7; j++) {
      if (*c == "roygbv?"[j]) {
        any = true;
        break;
      }
    }
    ASSERT(any, "parse errror %c", *c);
#endif
    }
    *input += 1;
  }

  *len = arr.len;
  return arr.data;
}

static void solution2(const char *input, char *const output) {
  int len;
  char *barcode = parse_input_2(&input, &len);
  int result = shortest_subpattern(barcode, len);
  snprintf(output, OUTPUT_BUFFER_SIZE, "%d", result);
  free(barcode);
}

int main(int argc, char *argv[]) { return aoc_run(argc, argv, solution1, solution2); }
