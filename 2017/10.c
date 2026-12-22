#include <aoclib.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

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

struct hash {
  uint8_t bytes[256];
  uint8_t position;
  uint8_t skip_size;

  size_t nlengths;
  uint8_t *lengths;
};

static void hash_init(struct hash *hash, uint8_t *lengths, int nlengths) {
  ASSERT(nlengths > 0, "bad lengths");
  for (int i = 0; i < 256; i++) {
    hash->bytes[i] = i;
  }
  hash->position = 0;
  hash->skip_size = 0;
  hash->nlengths = nlengths;
  hash->lengths = lengths;
}

static void hash_prepare(struct hash *hash, const char *input) {
  size_t len;
  for (len = 0;; len++) {
    if (input[len] == '\0' || input[len] == '\n') {
      break;
    }
  }

  uint8_t *lengths = aoc_malloc(len + 5);
  memcpy(lengths, input, len);

  lengths[len + 0] = 17;
  lengths[len + 1] = 31;
  lengths[len + 2] = 73;
  lengths[len + 3] = 47;
  lengths[len + 4] = 23;

  hash_init(hash, lengths, len + 5);
}

static void hash_run_length(struct hash *hash, uint8_t length) {
#define SWAP(a, b)                                                                                                     \
  do {                                                                                                                 \
    uint8_t _tmp = (a);                                                                                                \
    (a) = (b);                                                                                                         \
    (b) = _tmp;                                                                                                        \
  } while (0)

  for (uint8_t i = 0; i < length / 2; i++) {
    uint8_t a = hash->position + i;
    uint8_t b = hash->position + length - i - 1;
    SWAP(hash->bytes[a], hash->bytes[b]);
  }
  hash->position += length + hash->skip_size;
  hash->skip_size++;

#undef SWAP
}

static void hash_run(struct hash *hash) {
  for (size_t i = 0; i < hash->nlengths; i++) {
    hash_run_length(hash, hash->lengths[i]);
  }
}

static void hash_run_many(struct hash *hash, int n) {
  for (int i = 0; i < n; i++) {
    hash_run(hash);
  }
}

static char to_hex(uint8_t val) {
  ASSERT(val <= 0xF, "bad val");
  if (val < 10) {
    return '0' + val;
  } else {
    return 'a' + val - 10;
  }
}

static void hash_digest(const struct hash *hash, char *output) {
  for (int i = 0; i < 16; i++) {
    uint8_t byte = 0;
    for (int j = 0; j < 16; j++) {
      byte ^= hash->bytes[i * 16 + j];
    }

    uint8_t hi = byte >> 4;
    uint8_t lo = byte & 0x0F;

    output[i * 2] = to_hex(hi);
    output[i * 2 + 1] = to_hex(lo);
  }
}

static void solution1(const char *input, char *const output) {
  int len;
  uint8_t *sequence = aoc_parse_sequence(&input, &len, sizeof(*sequence), 16, parse_int);

  struct hash hash;
  hash_init(&hash, sequence, len);
  hash_run(&hash);

  int res = hash.bytes[0] * hash.bytes[1];

  snprintf(output, OUTPUT_BUFFER_SIZE, "%d", res);
  free(sequence);
}

static void solution2(const char *input, char *const output) {
  struct hash hash;
  hash_prepare(&hash, input);
  hash_run_many(&hash, 64);

  char digest[32];
  hash_digest(&hash, digest);

  snprintf(output, OUTPUT_BUFFER_SIZE, "%.*s", 32, digest);
  free(hash.lengths);
}

int main(int argc, char *argv[]) { return aoc_run(argc, argv, solution1, solution2); }
