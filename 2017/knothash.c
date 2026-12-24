#include "knothash.h"
#include <aoclib.h>
#include <stdint.h>
#include <string.h>

void knothash_init(struct knothash_state *hash, uint8_t *lengths, int nlengths) {
  ASSERT(nlengths > 0, "bad lengths");

  for (int i = 0; i < 256; i++) {
    hash->bytes[i] = i;
  }

  hash->position = 0;
  hash->skip_size = 0;
  hash->nlengths = nlengths;
  hash->lengths = lengths;
}

void knothash_prepare(struct knothash_state *hash, const char *input) {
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

  knothash_init(hash, lengths, len + 5);
}

static void hash_run_length(struct knothash_state *hash, uint8_t length) {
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

void knothash_run_once(struct knothash_state *hash) {
  for (size_t i = 0; i < hash->nlengths; i++) {
    hash_run_length(hash, hash->lengths[i]);
  }
}

void knothash_run(struct knothash_state *hash) {
  for (int i = 0; i < 64; i++) {
    knothash_run_once(hash);
  }
}

void knothash_finalize(const struct knothash_state *hash, uint8_t output[16]) {
  for (int i = 0; i < 16; i++) {
    uint8_t byte = 0;
    for (int j = 0; j < 16; j++) {
      byte ^= hash->bytes[i * 16 + j];
    }
    output[i] = byte;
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

void knothash_digest_to_hexstring(const uint8_t digest[16], char output[32]) {
  for (int i = 0; i < 16; i++) {
    uint8_t byte = digest[i];

    uint8_t hi = byte >> 4;
    uint8_t lo = byte & 0x0F;

    output[i * 2] = to_hex(hi);
    output[i * 2 + 1] = to_hex(lo);
  }
}

void knothash_free(struct knothash_state *hash) {
  free(hash->lengths);
}
