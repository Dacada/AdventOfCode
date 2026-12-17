#include <aoclib.h>
#include <stdio.h>
#include <string.h>

#define HASHES 1024

#define hexidx(c) (((c) <= '9') ? ((c) - '0') : ((c) - 'a' + 10))

struct idxinfo {
  char first_triple;
  bool has_quintuple[16];
};

struct idxinfoqueue {
  struct idxinfo elements[HASHES];
  size_t first;
};

static size_t num2str(size_t num, uint8_t *const str) {
  size_t len = 0;
  while (num != 0) {
    str[len++] = '0' + num % 10;
    num /= 10;
  }
  for (size_t i = 0; i < len / 2; i++) {
    ASSERT(i < 16, "logic error");
    size_t j = len - i - 1;
    ASSERT(j < 16, "logic error");
    char tmp = str[i];
    str[i] = str[j];
    str[j] = tmp;
  }
  return len;
}

static void hash1(size_t idx, uint8_t *const salts[AOC_MD5_SIMD_LANES], size_t salt_len,
                       char digests[32][AOC_MD5_SIMD_LANES]) {
  size_t lens[AOC_MD5_SIMD_LANES];
  for (int i = 0; i < AOC_MD5_SIMD_LANES; i++) {
    size_t numlen = num2str(idx + i, salts[i] + salt_len);
    lens[i] = salt_len + numlen;
  }

  uint32_t md5_block[16][AOC_MD5_SIMD_LANES];
  bool success = aoc_md5_prepare_vec(md5_block, (const uint8_t *const *)salts, lens);
  ASSERT(success, "input too long");

  uint32_t md5_state[4][AOC_MD5_SIMD_LANES];
  aoc_md5_initialize_vec(md5_state);
  aoc_md5_compress_vec(md5_state, md5_block);

  aoc_md5_digest_vec(digests, md5_state);
}

static void hash2(size_t idx, uint8_t *const salts[AOC_MD5_SIMD_LANES], size_t salt_len,
                        char digests[32][AOC_MD5_SIMD_LANES]) {
  size_t lens[AOC_MD5_SIMD_LANES];
  for (int i = 0; i < AOC_MD5_SIMD_LANES; i++) {
    size_t numlen = num2str(idx + i, salts[i] + salt_len);
    lens[i] = salt_len + numlen;
  }

  uint32_t md5_block[16][AOC_MD5_SIMD_LANES];
  bool success = aoc_md5_prepare_vec(md5_block, (const uint8_t *const *)salts, lens);
  ASSERT(success, "input too long");

  uint32_t md5_state[4][AOC_MD5_SIMD_LANES];

  for (int i = 0; i < 2016; i++) {
    aoc_md5_initialize_vec(md5_state);
    aoc_md5_compress_vec(md5_state, md5_block);
    aoc_md5_prepare_rehash_vec(md5_block, md5_state);
  }

  aoc_md5_initialize_vec(md5_state);
  aoc_md5_compress_vec(md5_state, md5_block);

  aoc_md5_digest_vec(digests, md5_state);
}

static void set_idxinfo(struct idxinfo *const info,
                        const char *hex) {
  *info = (struct idxinfo){0};

  char prev = '\0';
  unsigned run = 0;

  for (size_t i = 0; i < 32; i++) {
    char c = hex[i];

    if (c == prev) {
      run++;
    } else {
      prev = c;
      run = 1;
    }

    if (run == 3 && info->first_triple == '\0') {
      info->first_triple = c;
    }

    if (run == 5) {
      info->has_quintuple[hexidx(c)] = true;
    }
  }
}

static bool iskey(const struct idxinfo *const candidate, const struct idxinfo *const searchspace, size_t first) {
  char c = candidate->first_triple;
  if (c == '\0') {
    return false;
  }

  unsigned j = hexidx(c);
  for (size_t i = 0; i < 1000; i++) {
    if (searchspace[(first + i) % HASHES].has_quintuple[j]) {
      return true;
    }
  }
  return false;
}

#define SOLUTION(n)                                                                                                    \
  static void solution##n(const char *const input, char *const output) {                                               \
    char digests[32][AOC_MD5_SIMD_LANES];                                                                              \
                                                                                                                       \
    size_t salt_len = strlen(input) - 1;                                                                               \
                                                                                                                       \
    static uint8_t salts_data[AOC_MD5_SIMD_LANES][64];                                                                 \
    uint8_t *salts[AOC_MD5_SIMD_LANES];                                                                                \
    for (int i = 0; i < AOC_MD5_SIMD_LANES; i++) {                                                                     \
      salts[i] = salts_data[i];                                                                                        \
      memcpy(salts_data[i], input, salt_len);                                                                          \
    }                                                                                                                  \
                                                                                                                       \
    static struct idxinfoqueue hashinfo;                                                                               \
    for (int i = 0; i < HASHES; i += AOC_MD5_SIMD_LANES) {                                                             \
      hash##n(i, salts, salt_len, digests);                                                                            \
      for (int j = 0; j < AOC_MD5_SIMD_LANES; j++) {                                                                   \
        char digest[32];                                                                                               \
        for (int k = 0; k < 32; k++) {                                                                                 \
          digest[k] = digests[k][j];                                                                                   \
        }                                                                                                              \
        set_idxinfo(hashinfo.elements + i + j, digest);                                                                \
      }                                                                                                                \
    }                                                                                                                  \
                                                                                                                       \
    unsigned count = 0;                                                                                                \
                                                                                                                       \
    for (size_t i = 0;; i += AOC_MD5_SIMD_LANES) {                                                                     \
      hash##n(i + HASHES, salts, salt_len, digests);                                                                   \
                                                                                                                       \
      for (int j = 0; j < AOC_MD5_SIMD_LANES; j++) {                                                                   \
        struct idxinfo info = hashinfo.elements[hashinfo.first];                                                       \
                                                                                                                       \
        char digest[32];                                                                                               \
        for (int k = 0; k < 32; k++) {                                                                                 \
          digest[k] = digests[k][j];                                                                                   \
        }                                                                                                              \
                                                                                                                       \
        set_idxinfo(hashinfo.elements + hashinfo.first, digest);                                                       \
        hashinfo.first = (hashinfo.first + 1) % HASHES;                                                                \
                                                                                                                       \
        if (iskey(&info, hashinfo.elements, hashinfo.first)) {                                                         \
          count++;                                                                                                     \
          DBG("%lu is key (%u/64)", i + j, count);                                                                     \
                                                                                                                       \
          if (count == 64) {                                                                                           \
            snprintf(output, OUTPUT_BUFFER_SIZE, "%zu", i + j);                                                        \
            return;                                                                                                    \
          }                                                                                                            \
        }                                                                                                              \
      }                                                                                                                \
    }                                                                                                                  \
  }


SOLUTION(1)
SOLUTION(2)

int main(int argc, char *argv[]) { return aoc_run(argc, argv, solution1, solution2); }
