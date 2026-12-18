#include <aoclib.h>
#include <stdio.h>

static bool parse_digit(const char **input, void *vdigit) {
  int *digit = vdigit;
  if (**input == '\0') {
    return false;
  }

  *digit = **input - '0';

  *input += 1;
  aoc_skip_space(input);

  return true;
}

static void solution1(const char *input, char *const output) {
  int len;
  int *digits = aoc_parse_sequence(&input, &len, sizeof(int), 128, parse_digit);

  int sum = 0;
  for (int i = 0; i < len-1; i++) {
    if (digits[i] == digits[i + 1]) {
      sum += digits[i];
    }
  }
  if (digits[len - 1] == digits[0]) {
    sum += digits[len - 1];
  }

  snprintf(output, OUTPUT_BUFFER_SIZE, "%d", sum);
  free(digits);
}

static void solution2(const char *input, char *const output) {
  int len;
  int *digits = aoc_parse_sequence(&input, &len, sizeof(int), 128, parse_digit);

  int sum = 0;
  for (int i = 0; i < len; i++) {
    if (digits[i] == digits[(i + len / 2) % len]) {
      sum += digits[i];
    }
  }

  snprintf(output, OUTPUT_BUFFER_SIZE, "%d", sum);
  free(digits);
}

int main(int argc, char *argv[]) { return aoc_run(argc, argv, solution1, solution2); }
