#ifndef _AOCLIB_H
#define _AOCLIB_H

#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>
#include <stdint.h>

#ifdef DEBUG

#define FAIL(msg, ...) aoc_fail(__LINE__, msg, ##__VA_ARGS__)
#define ASSERT(cond, msg, ...) aoc_failif(!(cond), __LINE__, msg, ##__VA_ARGS__)
#define DBG(msg, ...) aoc_dbg(__LINE__, msg, ##__VA_ARGS__)

__attribute__((format(printf, 2, 3))) void __attribute__((noreturn))
aoc_fail(const int srcline, const char *const msg, ...);
__attribute__((format(printf, 3, 4))) void aoc_failif(const bool condition, const int srcline, const char *const msg,
                                                      ...);
__attribute__((format(printf, 2, 3))) void aoc_dbg(const int srcline, const char *const msg, ...);

#else

#define FAIL(msg, ...) __builtin_unreachable()
#define ASSERT(cond, msg, ...)                                                                                         \
  if (!(cond))                                                                                                         \
  __builtin_unreachable()
#define DBG(msg, ...)                                                                                                  \
  do {                                                                                                                 \
  } while (0)

#endif

#define OUTPUT_BUFFER_SIZE 256

#define AOC_ABS(x) ((x) > 0 ? (x) : -(x))
#define AOC_MAX(x, y) ((x) > (y) ? (x) : (y))
#define AOC_MIN(x, y) ((x) < (y) ? (x) : (y))

// Generic 2D point
struct aoc_point {
  int x;
  int y;
};

enum aoc_direction {
  AOC_DIRECTION_NORTH,
  AOC_DIRECTION_EAST,
  AOC_DIRECTION_SOUTH,
  AOC_DIRECTION_WEST,
};

__attribute__((const)) struct aoc_point aoc_point_move(struct aoc_point p, enum aoc_direction dir);
__attribute__((const)) int aoc_manhattan_distance(struct aoc_point a, struct aoc_point b);

#define aoc_point_in_limits(p, width, height) ((p).x >= 0 && (p).y >= 0 && (p).x < (width) && (p).y < (height))
#define aoc_invert_dir(dir) (((dir) + 2) % 4)

#define AOC_2D_IDX(x, y, width) ((y) * (width) + (x))
#define AOC_3D_IDX(x, y, z, width, height) ((z) * (width) * (height) + (y) * (width) + (x))
#define AOC_IDX_TO_2D(idx, width) ((struct aoc_point){.x = (idx) % (width), .y = (idx) / (width)})
#define AOC_IDX_TO_3D(idx, width, height)                                                                              \
  ((struct aoc_point3d){.x = (idx) % (width), .y = ((idx) / (width)) % (height), .z = (idx) / ((width) * (height))})

// Generic dynamic array implementation
struct aoc_dynarr {
  void *data;
  size_t size;
  int len;
  int cap;
};

// Initialize the array. Size is the size of each element.
void aoc_dynarr_init(struct aoc_dynarr *arr, size_t size, int cap);

void aoc_dynarr_free(struct aoc_dynarr *arr);

// Grow the array by the given amount. Return a pointer to a memory region of
// least amount*size bytes. Pointer is valid until next array operation.
void *aoc_dynarr_grow(struct aoc_dynarr *arr, int amount);

// Shrink the array by the given amount. Return a pointer to the memory region
// we just removed. Pointer is valid until next array operation. (This operation
// does not change the memory allocation of the array.)
void *aoc_dynarr_shrink(struct aoc_dynarr *arr, int amount);

// Ensures the underlying capacity of dynarr is at least the given amount. Does
// not modify the logical length of the array.
void aoc_dynarr_ensure_capacity(struct aoc_dynarr *arr, int cap);

// Remove every element from the array but keep memory reserved
void aoc_dynarr_truncate(struct aoc_dynarr *arr);

#define AOC_DYNARR_PTR(arr, idx, type)                                                                                 \
  ({                                                                                                                   \
    struct aoc_dynarr __arr = (arr);                                                                                   \
    int __idx = (idx);                                                                                                 \
    ASSERT(__idx >= 0 && __idx < __arr.len, "oob access");                                                             \
    ASSERT(sizeof(type) == __arr.size, "invalid type size");                                                           \
    ASSERT(__arr.data != NULL, "uninitialized array");                                                                 \
    &((type *)__arr.data)[__idx];                                                                                      \
  })

#define AOC_DYNARR_IDX(arr, idx, type) (*AOC_DYNARR_PTR(arr, idx, type))

__attribute__((malloc)) __attribute__((alloc_size(1))) __attribute__((returns_nonnull)) void *aoc_malloc(size_t size);
__attribute__((alloc_size(2))) __attribute__((returns_nonnull)) void *aoc_realloc(void *ptr, size_t size);

typedef int(aoc_cmp_callback)(const void *, const void *);

// Get an element from a sorted dynarr by key. Return whether the element was found. If value is non-NULL it will be
// copied to the pointed to memory.
bool aoc_sorted_dynarr_try_get_const(const struct aoc_dynarr *arr, const void *key, void *value, aoc_cmp_callback cmp);

// Get or insert an element into a sorted dynarr by key. Return whether the element was found. *value is initalized with
// a pointer to the newly inserted memory when this returns false. It must be correctly initialized with the sort value
// of key to avoid violating the sort invariant. Any modifying operation on arr may invalidate the *value pointer.
bool aoc_sorted_dynarr_get_or_insert(struct aoc_dynarr *arr, const void *key, void **value, aoc_cmp_callback cmp);

typedef void(aoc_solution_callback)(const char *const, char *const);
typedef void(aoc_permute_callback)(int *, void *);
typedef void(aoc_combinations_callback)(int *, void *);
typedef void(aoc_parse_grid_callback)(const char **input, void *value, int x, int y, void *ctx);

struct aoc_heap {
  struct aoc_dynarr arr;
  aoc_cmp_callback *cmp;
};

void aoc_heap_init(struct aoc_heap *heap, size_t size, int cap, aoc_cmp_callback cb);
__attribute__((pure)) bool aoc_heap_empty(const struct aoc_heap *heap);
void aoc_heap_free(struct aoc_heap *heap);
void aoc_heap_push(struct aoc_heap *heap, const void *element);
void aoc_heap_pop(struct aoc_heap *heap, void *result);

// Process arguments and call either solution function
// which should take an input and an output it must write to
int aoc_run(const int argc, char *const *const argv, aoc_solution_callback *const solution1,
            aoc_solution_callback *const solution2);

// Permute the given array of given size and call func with each permutation and
// with args
void aoc_permute(int *const array, const size_t size, aoc_permute_callback *const func, void *const args);

// Find combinations of n elements in an array of len size.
// When a combination is found call func with two parameters:
//   * pointer to first element of an array of n elements of type int
//   * the args void pointer
// The given array is unmodified. Incorrect parameters will call the FAIL macro.
void aoc_combinations(const int *const array, const size_t len, const size_t n, aoc_combinations_callback *const func,
                      void *const args);

// Read the characters in the given "image" and return them as a
// dynamically allocated string. Skip columns of blank characters.
char *aoc_ocr(const char *image, size_t image_width, size_t image_height);

// Parse a grid from input, where rows are separated by newline characters. All
// rows must have the same number of columns. The grid is parsed using a
// callback function that processes each grid cell. The callback takes five
// arguments: a pointer to the current position in the input string
// (modifiable), a pointer to the memory where the parsed cell value should be
// written, the current x coordinate we're parsing, the current y coordinate and
// the args pointer passed to the function (for reentrant passing of additional
// arguments to the callback). The function parses until it encounters either a
// null character or two newlines in a row and leaves the pointer pointing to
// the character where it finished parsing (either the second newline or the
// null character).
//
// Example: Parsing space-separated 2-digit numbers into an integer grid:
//
// static void callback(const char **input, void *parsed, int x, int y, void
// *args) {
//     int n = 0;
//     ASSERT(isdigit(**input), "parse error");
//     n += **input - '0';
//     *input += 1;
//     n *= 10;
//     ASSERT(isdigit(**input), "parse error");
//     n += **input - '0';
//     *input += 1;
//     if (**input == ' ') *input += 1;
//     *((int*)parsed) = n;
// }
//
// char *input = ...
// int width, height;
// int *numbers = aoc_parse_grid(&input, callback, sizeof(int), &height, &width,
// NULL);
//
// Access elements: numbers[row * width + col]
void *aoc_parse_grid(const char **input, aoc_parse_grid_callback callback, size_t size, int *height, int *width,
                     void *args);

// Some generic grid parsers that don't need callbacks
char *aoc_parse_grid_chars(const char **input, int *height, int *width);
int *aoc_parse_grid_digits(const char **input, int *height, int *width);

// Parse a sequence of numbers from the input, stopping at the first non digit
// character, as a base 10 unsigned integer. Fail if the first character pointed
// to by the input is not a digit.
int aoc_parse_int(const char **input);
long aoc_parse_long(const char **input);

// Same as the above, but also optionally expect '-' or '+' before the number itself.
int aoc_parse_signed_int(const char **input);
long aoc_parse_signed_long(const char **input);

// Parse an alphabetic string as bijective base-26
#define AOC_FORMATTED_BIJECTIVE_BASE26_SIZE 15
uint64_t aoc_parse_bijective_base26(const char **input, char base);
void aoc_format_bijective_base26(uint64_t value, char base, char *buffer);

// Other parsing utils
void aoc_skip_space(const char **input);
void aoc_skip_space_ex_newline(const char **input);
void aoc_expect_text(const char **input, const char *text, size_t len);
void aoc_expect_char(const char **input, char expect);

// Parse a sequence of objects from the input. The callback is called repeatedly with the running input pointer until it
// return false. Returns an allocated array of objects of the given size.
typedef bool(parser_callback)(const char **, void *);
void *aoc_parse_sequence(const char **input, int *sequence_len, size_t size, int cap, parser_callback cb);

__attribute__((pure)) int aoc_cmp_int(const void *v1, const void *v2);
__attribute__((pure)) int aoc_cmp_long(const void *v1, const void *v2);
__attribute__((pure)) int aoc_cmp_u64(const void *v1, const void *v2);

__attribute__((const)) int aoc_modulo_int(int a, int b);
__attribute__((const)) long aoc_modulo_long(long a, long b);

size_t aoc_lower_bound(const void *key, const void *base, size_t nmemb, size_t size, aoc_cmp_callback cmp);

/*
 * Solves m linear equations in n integer variables.
 *
 * A: m*(n+1) row-major augmented matrix (last column is RHS).
 * x: n-element solution vector.
 * V: n*n scratch space.
 * unique: n booleans; unique[i] iff x[i] is uniquely determined.
 *
 * Returns: -1 no integer solution, 0 unique, 1 infinite.
 * On failure, x and unique are unchanged.
 *
 * Modifies A and V. No internal allocations.
 * Arrays must not overlap. Assumes positive dimensions
 * and no signed integer overflow.
 */
int aoc_linalg(int m, int n, int64_t *A, int64_t *x, int64_t *V, bool *unique);

__attribute__((const)) long aoc_isqrt(long n);
__attribute__((const)) long aoc_triangular_number(long n);
__attribute__((const)) long aoc_inverse_triangular_number(long n, bool round_up);

struct aoc_queue {
  void *elements;
  size_t head;
  size_t tail;

  size_t element_size;
  size_t array_length;
};

void aoc_queue_init(struct aoc_queue *q, size_t element_size, unsigned array_length_exponent);
void aoc_queue_free(struct aoc_queue *q);
void aoc_queue_reset(struct aoc_queue *q);
__attribute__((pure)) bool aoc_queue_empty(const struct aoc_queue *q);
__attribute__((pure)) bool aoc_queue_full(const struct aoc_queue *q);
__attribute__((pure)) size_t aoc_queue_size(const struct aoc_queue *q);
void *aoc_queue_push(struct aoc_queue *q);
__attribute__((pure)) void *aoc_queue_at(struct aoc_queue *q, size_t idx);
__attribute__((pure)) void *aoc_queue_peek(struct aoc_queue *q);
void *aoc_queue_pop(struct aoc_queue *q);

struct aoc_hashset {
  uint64_t *set;
  size_t capacity_exp;
  size_t count;
};

// actual capacity = 1 << capacity_exp
void aoc_hashset_init(struct aoc_hashset *h, size_t capacity_exp);

void aoc_hashset_free(struct aoc_hashset *h);

// returns whether insertion succeeds (false = val was already in set)
// may resize set, which is a O(capacity) operation
bool aoc_hashset_insert(struct aoc_hashset *h, uint64_t val);

__attribute__((pure)) bool aoc_hashset_contains(struct aoc_hashset *h, uint64_t val);

void aoc_hashset_reset(struct aoc_hashset *h);

// see md5.zig for definitions

// scalar
void aoc_md5_initialize(uint32_t state[4]);
bool aoc_md5_prepare(uint32_t block[16], const uint8_t *data, size_t len); // returns false on failure (data too large)
void aoc_md5_compress(uint32_t state[4], const uint32_t block[16]);
void aoc_md5_digest(char digest[32], const uint32_t state[4]);
void aoc_md5_prepare_rehash(uint32_t block[16], const uint32_t state[4]);

// vectorized
#define MAKE_VECTORIZED(n)                                                                                             \
  void aoc_md5_##n##_initialize(uint32_t state[4][n]);                                                                 \
  bool aoc_md5_##n##_prepare(uint32_t block[16][n], const uint8_t *const data[n], size_t len[n]);                      \
  void aoc_md5_##n##_compress(uint32_t state[4][n], const uint32_t block[16][n]);                                      \
  void aoc_md5_##n##_digest(char digest[32][n], const uint32_t state[4][n]);                                           \
  void aoc_md5_##n##_prepare_rehash(uint32_t[16][n], const uint32_t state[4][n]);

MAKE_VECTORIZED(1)
MAKE_VECTORIZED(4)
MAKE_VECTORIZED(8)
MAKE_VECTORIZED(16)

#undef MAKE_VECTORIZED

#if defined(__AVX512F__)
#define AOC_MD5_SIMD_LANES 16
#elif defined(__AVX2__)
#define AOC_MD5_SIMD_LANES 8
#elif defined(__SSE2__) || defined(__ARM_NEON) || defined(__wasm_simd128__)
#define AOC_MD5_SIMD_LANES 4
#else
#define AOC_MD5_SIMD_LANES 1
#endif

#ifdef AOC_MD5_SIMD_LANES

#define _AOC_MD5_CONCAT_IMPL(a, b, c) a##b##c
#define _AOC_MD5_CONCAT(a, b, c) _AOC_MD5_CONCAT_IMPL(a, b, c)

#define aoc_md5_initialize_vec _AOC_MD5_CONCAT(aoc_md5_, AOC_MD5_SIMD_LANES, _initialize)
#define aoc_md5_prepare_vec _AOC_MD5_CONCAT(aoc_md5_, AOC_MD5_SIMD_LANES, _prepare)
#define aoc_md5_compress_vec _AOC_MD5_CONCAT(aoc_md5_, AOC_MD5_SIMD_LANES, _compress)
#define aoc_md5_digest_vec _AOC_MD5_CONCAT(aoc_md5_, AOC_MD5_SIMD_LANES, _digest)
#define aoc_md5_prepare_rehash_vec _AOC_MD5_CONCAT(aoc_md5_, AOC_MD5_SIMD_LANES, _prepare_rehash)

#endif

struct aoc_md5_streaming_context {
  uint32_t state[4];
  uint8_t buffer[64];
  uint64_t length;
};

void aoc_md5_streaming_context_init(struct aoc_md5_streaming_context *ctx);
void aoc_md5_streaming_context_update(struct aoc_md5_streaming_context *ctx, const uint8_t *data, size_t len);
void aoc_md5_streaming_context_finalize(struct aoc_md5_streaming_context *ctx);

#endif /* _AOCLIB_H */
