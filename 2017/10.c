#include <aoclib.h>
#include <stdint.h>
#include <stdio.h>
#include "knothash.h"

static bool parse_int(const char **input, void *val) {
  uint8_t *element = val;
  if (**input == '\0') {
    return false;
  }

  int n = aoc_parse_int(input);
  ASSERT(n <= UINT8_MAX && n >= 0, "bad input");
  *element = n;

  if (**input == ',') {
    *input += 1;
  }
  aoc_skip_space(input);
  return true;
}

static void solution1(const char *input, char *const output) {
  int len;
  uint8_t *sequence = aoc_parse_sequence(&input, &len, sizeof(*sequence), 16, parse_int);

  struct knothash_state hash;
  knothash_init(&hash, sequence, len);
  knothash_run_once(&hash);

  int res = hash.bytes[0] * hash.bytes[1];

  snprintf(output, OUTPUT_BUFFER_SIZE, "%d", res);
  free(sequence);
}

static void solution2(const char *input, char *const output) {
  struct knothash_state hash;
  knothash_prepare(&hash, input);
  knothash_run(&hash);

  uint8_t digest[16];
  knothash_finalize(&hash, digest);
  char hexstring[32];
  knothash_digest_to_hexstring(digest, hexstring);

  snprintf(output, OUTPUT_BUFFER_SIZE, "%.*s", 32, hexstring);
  knothash_free(&hash);
}

int main(int argc, char *argv[]) { return aoc_run(argc, argv, solution1, solution2); }
