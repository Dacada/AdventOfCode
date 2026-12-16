#include <aoclib.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static size_t write_int(uint8_t *buf, unsigned long val) {
  size_t len = 0;

  do {
    buf[len++] = '0' + val % 10;
    val /= 10;
  } while (val);

  for (size_t i = 0; i < len / 2; i++) {
    uint8_t tmp = buf[i];
    buf[i] = buf[len - i - 1];
    buf[len - i - 1] = tmp;
  }

  return len;
}

static inline void write_byte(uint32_t block[16][AOC_MD5_SIMD_LANES], size_t lane, size_t pos, uint8_t byte) {
  ((uint8_t *)&block[pos / 4][lane])[pos % 4] = byte;
}

static void solution(const char *const input, char *const output, const uint8_t digest2_val) {
  uint32_t mask = 0x00FFFFFFu ^ ((uint32_t)digest2_val << 16);
  size_t len = strlen(input) - 1;

  const uint8_t *inputs[AOC_MD5_SIMD_LANES];
  size_t lens[AOC_MD5_SIMD_LANES];
  for (int i = 0; i < AOC_MD5_SIMD_LANES; i++) {
    inputs[i] = (const uint8_t *)input;
    lens[i] = len;
  }

  uint32_t md5_block[16][AOC_MD5_SIMD_LANES];
  bool success = aoc_md5_prepare_vec(md5_block, inputs, lens);
  ASSERT(success, "input too long");

  unsigned long result = 0;
  for (unsigned long num = 0;; num += AOC_MD5_SIMD_LANES) {
    for (int i = 0; i < AOC_MD5_SIMD_LANES; i++) {
      uint8_t buf[32];
      size_t numlen = write_int(buf, num + i);

      for (size_t j = 0; j < numlen; j++) {
        write_byte(md5_block, i, len + j, buf[j]);
      }

      write_byte(md5_block, i, len + numlen, 0x80);
      md5_block[14][i] = (len + numlen) * 8;
    }

    uint32_t md5_state[4][AOC_MD5_SIMD_LANES];
    aoc_md5_initialize_vec(md5_state);
    aoc_md5_compress_vec(md5_state, md5_block);

    for (int i = 0; i < AOC_MD5_SIMD_LANES; i++) {
      if ((md5_state[0][i] & mask) == 0) {
        result = num + i;
        goto done;
      }
    }
  }

 done:
  sprintf(output, "%lu", result);
}

static void solution1(const char *const input, char *const output) { solution(input, output, 0xf); }

static void solution2(const char *const input, char *const output) { solution(input, output, 0); }

int main(int argc, char *argv[]) { return aoc_run(argc, argv, solution1, solution2); }
