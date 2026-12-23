#include <aoclib.h>
#include <stdio.h>

struct firewall {
  int depth;
  int range;
};

static bool parse_firewall(const char **input, void *val) {
  struct firewall *firewall = val;
  if (**input == '\0') {
    return false;
  }

  firewall->depth = aoc_parse_int(input);
  aoc_expect_text(input, ": ", 2);
  firewall->range = aoc_parse_int(input);
  aoc_skip_space(input);

  return true;
}

static int severity(struct firewall *firewalls, int len, int delay, bool *caught_out) {
  int res = 0;
  bool caught = false;

  for (int i = 0; i < len; i++) {
    int depth = firewalls[i].depth;
    int range = firewalls[i].range;

    ASSERT(range > 1, "impossible");
    range *= 2;
    range -= 2;
    depth += delay;

    if (depth % range == 0) {
      res += firewalls[i].depth * firewalls[i].range;
      caught = true;
    }
  }

  if (caught_out != NULL) {
    *caught_out = caught;
  }
  return res;
}

static void solution1(const char *input, char *const output) {
  int len;
  struct firewall *firewalls = aoc_parse_sequence(&input, &len, sizeof(*firewalls), 8, parse_firewall);

  int res = severity(firewalls, len, 0, NULL);

  snprintf(output, OUTPUT_BUFFER_SIZE, "%d", res);
  free(firewalls);
}

static void solution2(const char *input, char *const output) {
  int len;
  struct firewall *firewalls = aoc_parse_sequence(&input, &len, sizeof(*firewalls), 8, parse_firewall);

  int i;
  for (i = 0;; i++) {
    bool caught;
    severity(firewalls, len, i, &caught);
    if (!caught) {
      break;
    }
  }

  snprintf(output, OUTPUT_BUFFER_SIZE, "%d", i);
  free(firewalls);
}

int main(int argc, char *argv[]) { return aoc_run(argc, argv, solution1, solution2); }
