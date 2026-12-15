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

static void solution(const char *const input, char *const output, const uint8_t digest2_val) {
  size_t len = strlen(input) - 1;

  uint32_t md5_block[16];
  bool success = aoc_md5_prepare(md5_block, (const uint8_t *)input, len);
  ASSERT(success, "input too long");

  uint8_t *md5_block_as_bytes = (uint8_t*)md5_block;

  unsigned long result;
  for (result = 0;; result++) {
    size_t numlen = write_int(md5_block_as_bytes + len, result);
    md5_block_as_bytes[len + numlen] = 0x80;
    md5_block[14] = (len + numlen) * 8;

    uint32_t md5_state[4];
    aoc_md5_initialize(md5_state);
    aoc_md5_compress(md5_state, md5_block);

    const uint8_t *digest = (const uint8_t *)md5_state;
    if (digest[0] == 0 && digest[1] == 0 && digest[2] <= digest2_val) {
      break;
    }
  }

  sprintf(output, "%lu", result);
}

static void solution1(const char *const input, char *const output) { solution(input, output, 0xf); }

static void solution2(const char *const input, char *const output) { solution(input, output, 0); }

int main(int argc, char *argv[]) { return aoc_run(argc, argv, solution1, solution2); }
