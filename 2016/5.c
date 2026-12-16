#include <aoclib.h>
#include <bsd/md5.h>
#include <stdio.h>
#include <string.h>

static size_t write_int(uint8_t *buf, unsigned val) {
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

#define TOHEX(n) (((n) < 10) ? ('0' + (n)) : ('a' + (n) - 10))

static void solution(const char *const input, char *const output, int part) {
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

  char password1[9] = {0};
  char password2[9] = {0};
  int k1 = 0;
  int k2 = 0;

  for (unsigned num = 0; (part == 1 && k1 < 8) || (part == 2 && k2 < 8); num += AOC_MD5_SIMD_LANES) {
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
      uint32_t word = md5_state[0][i];

      if ((word & 0x00F0FFFFu) == 0) {
        uint8_t sixth = (word >> 16) & 0xF;

        if (k1 < 8) {
          password1[k1++] = TOHEX(sixth);
        }

        if (k2 < 8) {
          if (sixth < 8 && password2[sixth] == 0) {
            uint8_t seventh = (word >> 28) & 0xF;
            password2[sixth] = TOHEX(seventh);
            k2++;
          }
        }
      }
    }
  }

  if (part == 1) {
    snprintf(output, OUTPUT_BUFFER_SIZE, "%s", password1);
  }
  if (part == 2) {
    snprintf(output, OUTPUT_BUFFER_SIZE, "%s", password2);
  }
}

static void solution1(const char *const input, char *const output) { solution(input, output, 1); }
static void solution2(const char *const input, char *const output) { solution(input, output, 2); }

int main(int argc, char *argv[]) { return aoc_run(argc, argv, solution1, solution2); }
