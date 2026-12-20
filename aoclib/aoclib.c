#include "aoclib.h"
#include <ctype.h>
#include <limits.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef DEBUG

__attribute__((format(printf, 3, 0))) static void aoc_err_prnt(const int srcline, const char *const type,
                                                               const char *const msg, va_list ap) {
  fprintf(stderr, "(line %d) %s: ", srcline, type);
  vfprintf(stderr, msg, ap);
  fprintf(stderr, "\n");
}

void aoc_fail(const int srcline, const char *const msg, ...) {
  va_list ap;
  va_start(ap, msg);
  aoc_err_prnt(srcline, "ASSERT ERROR", msg, ap);
  va_end(ap);
  abort();
}

void aoc_failif(const bool condition, const int srcline, const char *const msg, ...) {
  if (condition) {
    va_list ap;
    va_start(ap, msg);
    aoc_err_prnt(srcline, "ASSERT ERROR", msg, ap);
    va_end(ap);
    abort();
  }
}

void aoc_dbg(const int srcline, const char *const msg, ...) {
  va_list ap;
  va_start(ap, msg);
  aoc_err_prnt(srcline, "DBG", msg, ap);
  va_end(ap);
}

#endif

int aoc_manhattan_distance(struct aoc_point a, struct aoc_point b) {
  return AOC_ABS(a.x - b.x) + AOC_ABS(a.y - b.y);
}

struct aoc_point aoc_point_move(struct aoc_point p, enum aoc_direction dir) {
  struct aoc_point q = p;
  switch (dir) {
  case AOC_DIRECTION_NORTH:
    q.y--;
    break;
  case AOC_DIRECTION_EAST:
    q.x++;
    break;
  case AOC_DIRECTION_SOUTH:
    q.y++;
    break;
  case AOC_DIRECTION_WEST:
    q.x--;
    break;
  default:
    FAIL("invalid direction %d", dir);
  }
  return q;
}

void aoc_dynarr_init(struct aoc_dynarr *arr, size_t size, int cap) {
  arr->data = aoc_malloc(size * cap);
  arr->size = size;
  arr->len = 0;
  arr->cap = cap;
}

void aoc_dynarr_free(struct aoc_dynarr *arr) { free(arr->data); }

void aoc_dynarr_ensure_capacity(struct aoc_dynarr *arr, int cap) {
  if (arr->cap >= cap) {
    return;
  }

  do {
    arr->cap *= 2;
  } while (arr->cap < cap);

  arr->data = aoc_realloc(arr->data, arr->cap * arr->size);
}

void *aoc_dynarr_grow(struct aoc_dynarr *arr, int amount) {
  int oldlen = arr->len;
  arr->len += amount;

  aoc_dynarr_ensure_capacity(arr, arr->len);

  return (char *)arr->data + (arr->size * oldlen);
}

void *aoc_dynarr_shrink(struct aoc_dynarr *arr, int amount) {
  ASSERT(arr->len >= amount, "attempt to shrink array of len %d by %d", arr->len, amount);
  arr->len -= amount;
  return (char *)arr->data + (arr->size * arr->len);
}

void aoc_dynarr_truncate(struct aoc_dynarr *arr) { arr->len = 0; }

bool aoc_sorted_dynarr_try_get_const(const struct aoc_dynarr *arr, const void *key, void *value, aoc_cmp_callback cmp) {
  int idx = aoc_lower_bound(key, arr->data, arr->len, arr->size, cmp);

  if (idx >= arr->len) {
    return false;
  }

  const void *entry = (const unsigned char *)arr->data + arr->size * idx;

  if (cmp(key, entry) != 0) {
    return false;
  }

  if (value != NULL) {
    memcpy(value, entry, arr->size);
  }

  return true;
}

bool aoc_sorted_dynarr_get_or_insert(struct aoc_dynarr *arr, const void *key, void **value, aoc_cmp_callback cmp) {
  int idx = aoc_lower_bound(key, arr->data, arr->len, arr->size, cmp);

  if (idx >= arr->len) {
    *value = aoc_dynarr_grow(arr, 1);
    return false;
  }

  void *entry = (unsigned char *)arr->data + arr->size * idx;

  if (cmp(key, entry) == 0) {
    *value = entry;
    return true;
  }

  aoc_dynarr_grow(arr, 1);
  unsigned char *data = arr->data;
  memmove(data + (idx + 1) * arr->size, data + idx * arr->size, (arr->len - idx - 1) * arr->size);
  *value = data + idx * arr->size;
  return false;
}

void *aoc_malloc(size_t size) {
  void *ptr = malloc(size);
  if (ptr == NULL) {
    perror("malloc");
    FAIL("memory error");
  }
  return ptr;
}

void *aoc_realloc(void *ptr, size_t size) {
  void *newptr = realloc(ptr, size);
  if (newptr == NULL) {
    perror("realloc");
    FAIL("memory error");
  }
  return newptr;
}

static char *read_input() {
  int c;
  size_t p4kB = 4096, i = 0;
  char *ptrString = aoc_malloc((p4kB + 1) * sizeof(*ptrString));

  while ((c = getchar()) != EOF) {
    if (i == p4kB * sizeof(char)) {
      p4kB += 4096;
      ptrString = aoc_realloc(ptrString, (p4kB + 1) * sizeof(*ptrString));
    }
    ptrString[i++] = c;
  }

  ptrString[i] = '\0';
  return ptrString;
}

int aoc_run(const int argc, char *const *const argv, aoc_solution_callback *const solution1,
            aoc_solution_callback *const solution2) {
  char output[OUTPUT_BUFFER_SIZE];
  int retcode = 0;

  if (argc != 2) {
    strcpy(output, "ERROR ARGUMENT NUMBER");
    retcode = 1;
  } else {
    char *input = read_input();
    if (input == NULL) {
      strcpy(output, "ERROR READING INPUT");
      retcode = 2;
    }

    if (argv[1][0] == '1') {
      solution1(input, output);
    } else if (argv[1][0] == '2') {
      solution2(input, output);
    } else {
      strcpy(output, "ERROR ARGUMENT NOT 1 OR 2");
      retcode = 3;
    }
    free(input);
  }

  if (output[0] == '\0') {
    strcpy(output, "ERROR NO OUTPUT");
    retcode = 4;
  }

  fputs(output, stdout);
  return retcode;
}

static void swap(int *const array, const size_t i, const size_t j) {
  const int tmp = array[i];
  array[i] = array[j];
  array[j] = tmp;
}

// Heap's algorithm
// https://en.wikipedia.org/wiki/Heap%27s_algorithm
void aoc_permute(int *const array, const size_t size, aoc_permute_callback *const func, void *const args) {
  if (size == 1) {
    func(array, args);
  } else {
    aoc_permute(array, size - 1, func, args);

    for (size_t i = 0; i < size - 1; i++) {
      if (size % 2 == 0) {
        swap(array, i, size - 1);
      } else {
        swap(array, 0, size - 1);
      }

      aoc_permute(array, size - 1, func, args);
    }
  }
}

static void combinations_recursive(const size_t offset, const int *const array, const size_t len, int *const aux,
                                   const size_t n, aoc_combinations_callback *const fun, void *const args) {
  if (n < 1) {
    FAIL("Attempt to make combinations of less than one element");
  } else if (n > len) {
    FAIL("Attempt to make combinations of more elements than the length of the "
         "collection itself");
  } else if (len < 1) {
    return;
  } else if (n == len) {
    memcpy(aux + offset, array, len * sizeof(int));
    fun(aux, args);
  } else if (n == 1) {
    for (size_t i = 0; i < len; i++) {
      aux[offset] = array[i];
      fun(aux, args);
    }
  } else {
    /*
     A B C D E

     A B C
     A B D
     A B E
     A C D
     A C E
     A D E
     B C D
     B C E
     B D E
     C D E

     Iterate so we get A, B, C then in each iteration recurse using
     the rest of the array as the argument and one less element in
     the combination: combinations((A,B,C,D,E), 3) = A + combinations((B,C,D,E),
     2), B + combinations((C,D,E), 2), C + combinations((D,E), 2)
     */
    for (size_t i = 0; i <= len - n; i++) {
      aux[offset] = array[i];
      combinations_recursive(offset + 1, array + i + 1, len - i - 1, aux, n - 1, fun, args);
    }
  }
}

void aoc_combinations(const int *const array, const size_t len, const size_t n, aoc_combinations_callback *const func,
                      void *const args) {
  int *const aux = aoc_malloc(n * sizeof(int));
  combinations_recursive(0, array, len, aux, n, func, args);
  free(aux);
}

struct aoc_ocr_letter {
  bool init;
  size_t width;
  const char *letter;
};

const struct aoc_ocr_letter alphabet[26] = {
    {
        .init = true,
        .width = 4,
        .letter = " ## "
                  "#  #"
                  "#  #"
                  "####"
                  "#  #"
                  "#  #",
    },
    {
        .init = true,
        .width = 4,
        .letter = "### "
                  "#  #"
                  "### "
                  "#  #"
                  "#  #"
                  "### ",
    },
    {
        .init = true,
        .width = 4,
        .letter = " ## "
                  "#  #"
                  "#   "
                  "#   "
                  "#  #"
                  " ## ",
    },
    {
        .init = false,
    },
    {
        .init = true,
        .width = 4,
        .letter = "####"
                  "#   "
                  "### "
                  "#   "
                  "#   "
                  "####",
    },
    {
        .init = true,
        .width = 4,
        .letter = "####"
                  "#   "
                  "### "
                  "#   "
                  "#   "
                  "#   ",
    },
    {
        .init = true,
        .width = 4,
        .letter = " ## "
                  "#  #"
                  "#   "
                  "# ##"
                  "#  #"
                  " ###",
    },
    {
        .init = false,
    },
    {
        .init = true,
        .width = 3,
        .letter = "###"
                  " # "
                  " # "
                  " # "
                  " # "
                  "###",
    },
    {
        .init = true,
        .width = 4,
        .letter = "  ##"
                  "   #"
                  "   #"
                  "   #"
                  "#  #"
                  " ## ",
    },
    {
        .init = true,
        .width = 4,
        .letter = "#  #"
                  "# # "
                  "##  "
                  "# # "
                  "# # "
                  "#  #",
    },
    {
        .init = true,
        .width = 4,
        .letter = "#   "
                  "#   "
                  "#   "
                  "#   "
                  "#   "
                  "####",
    },
    {
        .init = false,
    },
    {
        .init = false,
    },
    {
        .init = false,
    },
    {
        .init = true,
        .width = 4,
        .letter = "### "
                  "#  #"
                  "#  #"
                  "### "
                  "#   "
                  "#   ",
    },
    {
        .init = false,
    },
    {
        .init = true,
        .width = 4,
        .letter = "### "
                  "#  #"
                  "#  #"
                  "### "
                  "# # "
                  "#  #",
    },
    {
        .init = false,
    },
    {
        .init = false,
    },
    {
        .init = true,
        .width = 4,
        .letter = "#  #"
                  "#  #"
                  "#  #"
                  "#  #"
                  "#  #"
                  " ## ",
    },
    {
        .init = false,
    },
    {
        .init = false,
    },
    {
        .init = false,
    },
    {
        .init = true,
        .width = 5,
        .letter = "#   #"
                  "#   #"
                  " # # "
                  "  #  "
                  "  #  "
                  "  #  ",
    },
    {
        .init = true,
        .width = 4,
        .letter = "####"
                  "   #"
                  "  # "
                  " #  "
                  "#   "
                  "####",
    },
};

// Return whether the image has the given letter in the given offset
// matching exactly
static bool aoc_ocr_letter_match(const char *image, size_t image_height, size_t image_width, size_t image_width_offset,
                                 struct aoc_ocr_letter letter) {
  for (size_t i = 0; i < letter.width; i++) {
    if (i + image_width_offset >= image_width) {
      return false;
    }

    for (size_t j = 0; j < image_height; j++) {
      char c = image[image_width * j + i + image_width_offset];
      char l = letter.letter[letter.width * j + i];

      bool equal = (isblank(c) && isblank(l)) || c == l;
      if (!equal) {
        return false;
      }
    }
  }

  return true;
}

// Return whether the image has a blank (all spaces) column in the
// given width offset
static bool aoc_ocr_blank_column(const char *image, size_t image_height, size_t image_width,
                                 size_t image_width_offset) {
  for (size_t j = 0; j < image_height; j++) {
    char c = image[image_width * j + image_width_offset];
    if (!isblank(c)) {
      return false;
    }
  }
  return true;
}

// Read a single character from image using alphabet, skip blank
// columns first
static char aoc_ocr_letter(const char *image, size_t image_width, size_t image_height, size_t *image_width_offset) {
  // Skip any blank columns
  while (aoc_ocr_blank_column(image, image_height, image_width, *image_width_offset)) {
    *image_width_offset += 1;
  }

  for (size_t i = 0; i < 26; i++) {
    if (!alphabet[i].init) {
      continue;
    }

    if (aoc_ocr_letter_match(image, image_height, image_width, *image_width_offset, alphabet[i])) {
      *image_width_offset += alphabet[i].width;
      return 'A' + i;
    }
  }

  return '\0';
}

char *aoc_ocr(const char *image, size_t image_width, size_t image_height) {
  size_t result_cap = 4;
  char *result = aoc_malloc(sizeof(char) * result_cap);
  size_t result_len = 0;

  size_t image_width_offset = 0;

  for (;;) {
    if (result_len >= result_cap) {
      result_cap *= 10;
      result = aoc_realloc(result, sizeof(char) * result_cap);
    }

    char c = aoc_ocr_letter(image, image_width, image_height, &image_width_offset);
    result[result_len++] = c;
    if (c == '\0') {
      break;
    }
  }

  return result;
}

void *aoc_parse_grid(const char **const input, aoc_parse_grid_callback callback, size_t size, int *height, int *width,
                     void *args) {
  struct aoc_dynarr arr;
  aoc_dynarr_init(&arr, size, 32);

  int w = 0;
  int h = 0;

  while (**input != '\0') {
    if (**input == '\n') {
      if ((*input)[1] == '\0' || (*input)[1] == '\n') {
        break;
      }
      if (w == 0) {
        w = arr.len;
      }
      h += 1;
      ASSERT(arr.len % w == 0, "row %d has inconsistent column count", w);
      *input += 1;
      continue;
    }

    int x, y;
    if (w == 0) {
      x = arr.len;
      y = 0;
    } else {
      x = arr.len % w;
      y = arr.len / w;
    }

    void *mem = aoc_dynarr_grow(&arr, 1);
    callback(input, mem, x, y, args);
  }

  h += 1;

  ASSERT(arr.len == w * h, "grid parse error: %d != %d * %d (width * height)", arr.len, w, h);

  *height = h;
  *width = w;
  return arr.data;
}

static void aoc_parse_grid_char_callback(const char **input, void *res, int x, int y, void *args) {
  (void)x;
  (void)y;
  (void)args;

  char *result = res;
  *result = **input;
  *input += 1;
}

static void aoc_parse_grid_digit_callback(const char **input, void *res, int x, int y, void *args) {
  (void)x;
  (void)y;
  (void)args;

  int *result = res;
  ASSERT(isdigit(**input), "expected digit but got: %c", **input);
  *result = **input - '0';
  *input += 1;
}

char *aoc_parse_grid_chars(const char **input, int *nrows, int *ncols) {
  return aoc_parse_grid(input, aoc_parse_grid_char_callback, sizeof(char), nrows, ncols, NULL);
}

int *aoc_parse_grid_digits(const char **input, int *nrows, int *ncols) {
  return aoc_parse_grid(input, aoc_parse_grid_digit_callback, sizeof(int), nrows, ncols, NULL);
}

#define PARSE_NUM(input, type)                                                                                         \
  ({                                                                                                                   \
    ASSERT(isdigit(**input), "parse error, expected %c to be a digit", **input);                                       \
                                                                                                                       \
    type n = **input - '0';                                                                                            \
    *input += 1;                                                                                                       \
                                                                                                                       \
    while (isdigit(**input)) {                                                                                         \
      n *= 10;                                                                                                         \
      n += **input - '0';                                                                                              \
      *input += 1;                                                                                                     \
    }                                                                                                                  \
                                                                                                                       \
    n;                                                                                                                 \
  })

int aoc_parse_int(const char **input) { return PARSE_NUM(input, int); }
long aoc_parse_long(const char **input) { return PARSE_NUM(input, long); }

#undef PARSE_NUM

#define PARSE_SIGNED(parse_num, type)                                                                                  \
  ({                                                                                                                   \
    char sign = **input;                                                                                               \
    if (sign == '+' || sign == '-') {                                                                                  \
      *input += 1;                                                                                                     \
    }                                                                                                                  \
                                                                                                                       \
    type n = parse_num(input);                                                                                         \
    if (sign == '-') {                                                                                                 \
      return -n;                                                                                                       \
    }                                                                                                                  \
    n;                                                                                                                 \
  })

int aoc_parse_signed_int(const char **input) { return PARSE_SIGNED(aoc_parse_int, int); }
long aoc_parse_signed_long(const char **input) { return PARSE_SIGNED(aoc_parse_long, long); }

#undef PARSE_NUM

uint64_t aoc_parse_bijective_base26(const char **input, char base) {
  char end = base + 26 - 1;
  ASSERT(**input >= base && **input <= end, "parse error, expected letter between %c and %c, got %c", base, end, **input);

  uint64_t res = 0;
  while (**input >= base && **input <= end) {
    uint64_t digit = **input - base + 1;

    ASSERT(res <= UINT64_MAX / 26, "overflow detected");
    res *= 26;

    ASSERT(res <= UINT64_MAX - res, "overflow detected");
    res += digit;

    *input += 1;
  }
  return res;
}

void aoc_format_bijective_base26(uint64_t value, char base, char *buffer) {
  ASSERT(value != 0, "invalid value");

  int len = 0;
  while (value) {
    value--;
    buffer[len++] = base + value % 26;
    value /= 26;
  }
  buffer[len] = '\0';

  ASSERT(len < AOC_FORMATTED_BIJECTIVE_BASE26_SIZE, "impossible as long as value is uint64_t");

  for (int i = 0; i < len / 2; i++) {
    int j = len - i - 1;
    char tmp = buffer[i];
    buffer[i] = buffer[j];
    buffer[j] = tmp;
  }
}

void aoc_skip_space(const char **input) {
  while (isspace(**input)) {
    *input += 1;
  }
}

void aoc_skip_space_ex_newline(const char **input) {
  while (**input != '\n' && isspace(**input)) {
    *input += 1;
  }
}

void aoc_expect_text(const char **input, const char *text, size_t len) {
  ASSERT(strncmp(*input, text, len) == 0, "parse error: expected text '%s' not found", text);
  *input += len;
}

void aoc_expect_char(const char **input, char expect) {
  ASSERT(**input == expect, "parse error: expected character '%c' but found '%c'", expect, **input);
  *input += 1;
}

void *aoc_parse_sequence(const char **input, int *sequence_len, size_t size, int cap, parser_callback cb) {
  struct aoc_dynarr arr;
  aoc_dynarr_init(&arr, size, cap);

  while (cb(input, aoc_dynarr_grow(&arr, 1)))
    ;

  *sequence_len = arr.len - 1;
  return arr.data;
}

#define CMP(v1, v2, type)                                                                                              \
  const type *p1 = v1;                                                                                                 \
  const type *p2 = v2;                                                                                                 \
  return (*p1 > *p2) - (*p1 < *p2);

int aoc_cmp_int(const void *v1, const void *v2){CMP(v1, v2, int)}

int aoc_cmp_long(const void *v1, const void *v2){CMP(v1, v2, long)}

int aoc_cmp_u64(const void *v1, const void *v2){CMP(v1, v2, uint64_t)}

#undef CMP

#define MODULO(a, b, type)                                                                                             \
  ({                                                                                                                   \
    type result = a % b;                                                                                               \
    if (result < 0) {                                                                                                  \
      result += (b > 0) ? b : -b;                                                                                      \
    }                                                                                                                  \
    result;                                                                                                            \
  })

int aoc_modulo_int(int a, int b) { return MODULO(a, b, int); }

long aoc_modulo_long(long a, long b) { return MODULO(a, b, long); }

#undef MODULO

void aoc_heap_init(struct aoc_heap *heap, size_t size, int cap, aoc_cmp_callback cb) {
  aoc_dynarr_init(&heap->arr, size, cap);
  heap->cmp = cb;
}

void aoc_heap_free(struct aoc_heap *heap) { aoc_dynarr_free(&heap->arr); }

bool aoc_heap_empty(const struct aoc_heap *heap) { return heap->arr.len == 0; }

static void siftup(void *arr, int idx, size_t size, aoc_cmp_callback cmp) {
  while (idx > 0) {
    int parent_idx = (idx - 1) / 2;
    void *current = (char *)arr + idx * size;
    void *parent = (char *)arr + parent_idx * size;

    if (cmp(current, parent) <= 0) {
      break;
    }

    char tmp[size];
    memcpy(tmp, current, size);
    memcpy(current, parent, size);
    memcpy(parent, tmp, size);

    idx = parent_idx;
  }
}

static void siftdown(void *arr, int len, size_t size, aoc_cmp_callback cmp) {
  int idx = 0;

  for (;;) {
    int left_idx = 2 * idx + 1;
    int right_idx = 2 * idx + 2;
    int largest_idx = idx;

    void *current = (char *)arr + idx * size;
    void *left = (char *)arr + left_idx * size;
    void *right = (char *)arr + right_idx * size;
    void *largest = current;

    if (left_idx < len && cmp(left, largest) > 0) {
      largest_idx = left_idx;
      largest = left;
    }

    if (right_idx < len && cmp(right, largest) > 0) {
      largest_idx = right_idx;
      largest = right;
    }

    if (largest_idx == idx) {
      break;
    }

    char tmp[size];
    memcpy(tmp, current, size);
    memcpy(current, largest, size);
    memcpy(largest, tmp, size);

    idx = largest_idx;
  }
}

void aoc_heap_push(struct aoc_heap *heap, const void *element) {
  void *new = aoc_dynarr_grow(&heap->arr, 1);
  memcpy(new, element, heap->arr.size);
  siftup(heap->arr.data, heap->arr.len - 1, heap->arr.size, heap->cmp);
}

void aoc_heap_pop(struct aoc_heap *heap, void *result) {
  ASSERT(heap->arr.len > 0, "pop from empty heap");

  memcpy(result, heap->arr.data, heap->arr.size);
  if (heap->arr.len > 1) {
    memcpy(heap->arr.data, (char *)heap->arr.data + (heap->arr.len - 1) * heap->arr.size, heap->arr.size);
  }
  aoc_dynarr_shrink(&heap->arr, 1);
  if (heap->arr.len > 1) {
    siftdown(heap->arr.data, heap->arr.len, heap->arr.size, heap->cmp);
  }
}

size_t aoc_lower_bound(const void *key, const void *base, size_t nmemb, size_t size, aoc_cmp_callback compar) {
    const unsigned char *array = base;
    size_t lo = 0;
    size_t hi = nmemb;

    while (lo < hi) {
        size_t mid = lo + (hi - lo) / 2;

        if (compar(key, array + mid * size) > 0)
            lo = mid + 1;
        else
            hi = mid;
    }

    return lo;
}

static inline void swap64(int64_t *a, int64_t *b)
{
    int64_t t = *a;
    *a = *b;
    *b = t;
}

int aoc_linalg(int m, int n, int64_t *A, int64_t *x, int64_t *V, bool *unique) {
#define MAT(r, c) A[AOC_2D_IDX(c, r, n+1)]
#define TRF(r, c) V[AOC_2D_IDX(c, r, n)]

    // Initialize transformation matrix
    for (int i = 0; i < n; i++)
        for (int j = 0; j < n; j++)
            TRF(i, j) = (i == j);

    int rank = 0;

    while (rank < m && rank < n) {
        int k = rank;
        int r = -1, c = -1;

        // Find a nonzero pivot
        for (int i = k; i < m && r == -1; i++)
            for (int j = k; j < n; j++)
                if (MAT(i, j) != 0) {
                    r = i;
                    c = j;
                    break;
                }

        if (r == -1)
            break;

        // Swap rows
        for (int j = 0; j <= n; j++)
            swap64(&MAT(k, j), &MAT(r, j));

        // Swap columns
        for (int i = 0; i < m; i++)
            swap64(&MAT(i, k), &MAT(i, c));

        for (int i = 0; i < n; i++)
            swap64(&TRF(i, k), &TRF(i, c));

        // Diagonalize current row and column
        for (;;) {
            int changed = 0;

            // Clear entries below pivot
            for (int i = k + 1; i < m; i++) {
                if (MAT(i, k) == 0)
                    continue;

                int64_t q = MAT(i, k) / MAT(k, k);

                for (int j = k; j <= n; j++)
                    MAT(i, j) -= q * MAT(k, j);

                if (MAT(i, k) != 0)
                    for (int j = k; j <= n; j++)
                        swap64(&MAT(k, j), &MAT(i, j));

                changed = 1;
            }

            // Clear entries to the right of pivot
            for (int j = k + 1; j < n; j++) {
                if (MAT(k, j) == 0)
                    continue;

                int64_t q = MAT(k, j) / MAT(k, k);

                for (int i = 0; i < m; i++)
                    MAT(i, j) -= q * MAT(i, k);

                for (int i = 0; i < n; i++)
                    TRF(i, j) -= q * TRF(i, k);

                if (MAT(k, j) != 0) {
                    for (int i = 0; i < m; i++)
                        swap64(&MAT(i, k), &MAT(i, j));

                    for (int i = 0; i < n; i++)
                        swap64(&TRF(i, k), &TRF(i, j));
                }

                changed = 1;
            }

            if (!changed)
                break;
        }

        rank++;
    }

    // Check inconsistent equations
    for (int i = rank; i < m; i++)
        if (MAT(i, n) != 0)
            return -1;

    // Check integer divisibility
    for (int i = 0; i < rank; i++)
        if (MAT(i, n) % MAT(i, i) != 0)
            return -1;

    // Solve diagonal system in place
    for (int i = 0; i < rank; i++)
        MAT(i, n) /= MAT(i, i);

    // Recover original variables
    for (int i = 0; i < n; i++) {
        x[i] = 0;

        for (int j = 0; j < rank; j++)
            x[i] += TRF(i, j) * MAT(j, n);
    }

    // Determine which original variables are uniquely determined
    for (int i = 0; i < n; i++) {
      unique[i] = true;

      for (int j = rank; j < n; j++) {
        if (TRF(i, j) != 0) {
          unique[i] = false;
          break;
        }
      }
    }

#undef MAT
#undef TRF

    return (rank == n) ? 0 : 1;
}

long aoc_isqrt(long n) {
  if (n < 2) {
    return n;
  }

  long x = n / 2 + 1;
  long y = (x + n / x) / 2;

  while (y < x) {
    x = y;
    y = (x + n / x) / 2;
  }

  return x;
}

long aoc_triangular_number(long n) {
  return n * (n + 1) / 2;
}

long aoc_inverse_triangular_number(long n, bool round_up) {
  long k = (aoc_isqrt(8 * n + 1) - 1) / 2;
  return k + (round_up && aoc_triangular_number(k) != n);
}

#define QUEUE_MASK(q) ((q)->array_length - 1)

void aoc_queue_init(struct aoc_queue *q, size_t element_size, unsigned array_length_exponent) {
  q->head = 0;
  q->tail = 0;
  q->element_size = element_size;
  q->array_length = (size_t)1 << array_length_exponent;

  q->elements = aoc_malloc(q->element_size * q->array_length);
}

void aoc_queue_free(struct aoc_queue *q) { free(q->elements); }

void aoc_queue_reset(struct aoc_queue *q) {
  q->head = 0;
  q->tail = 0;
}

bool aoc_queue_empty(const struct aoc_queue *q) { return q->tail == q->head; }

bool aoc_queue_full(const struct aoc_queue *q) { return aoc_queue_size(q) == q->array_length; }

size_t aoc_queue_size(const struct aoc_queue *q) { return q->tail - q->head; }

void *aoc_queue_push(struct aoc_queue *q) {
  ASSERT(!aoc_queue_full(q), "push to full queue");

  void *ptr = (unsigned char *)q->elements + (q->tail & QUEUE_MASK(q)) * q->element_size;
  q->tail++;

  return ptr;
}

void *aoc_queue_at(struct aoc_queue *q, size_t idx) {
  ASSERT(idx < aoc_queue_size(q), "index queue out of bounds");
  return (unsigned char *)q->elements + ((q->head + idx) & QUEUE_MASK(q)) * q->element_size;
}

void *aoc_queue_peek(struct aoc_queue *q) {
  return aoc_queue_at(q, 0);
}

void *aoc_queue_pop(struct aoc_queue *q) {
  ASSERT(!aoc_queue_empty(q), "pop from empty queue");

  void *ptr = (unsigned char *)q->elements + (q->head & QUEUE_MASK(q)) * q->element_size;
  q->head++;

  return ptr;
}

#undef QUEUE_MASK

static inline uint64_t splitmix64_hash(uint64_t x) {
    x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9UL;
    x = (x ^ (x >> 27)) * 0x94d049bb133111ebUL;
    return x ^ (x >> 31);
}

void aoc_hashset_reset(struct aoc_hashset *h) {
  h->count = 0;
  size_t size = sizeof(*h->set) * ((size_t)1 << h->capacity_exp);
  memset(h->set, 0xFF, size);
}

void aoc_hashset_init(struct aoc_hashset *h, size_t capacity_exp) {
  h->capacity_exp = capacity_exp;

  size_t size = sizeof(*h->set) * ((size_t)1 << h->capacity_exp);
  h->set = aoc_malloc(size);

  aoc_hashset_reset(h);
}

void aoc_hashset_free(struct aoc_hashset *h) { free(h->set); }

__attribute__((pure))
static uint64_t *aoc_hashset_find(struct aoc_hashset *h, uint64_t val) {
  uint64_t idx = splitmix64_hash(val);
  size_t mask = ((size_t)1 << h->capacity_exp) - 1;

  uint64_t *cell;
  do {
    idx &= mask;
    cell = &h->set[idx];
    idx++;
  } while (*cell != val && *cell != UINT64_MAX);

  return cell;
}

static void aoc_hashset_resize(struct aoc_hashset *h) {
  size_t old_capacity_exp = h->capacity_exp;
  size_t old_capacity = (size_t)1 << old_capacity_exp;
  uint64_t *old_set = h->set;

  aoc_hashset_init(h, old_capacity_exp + 1);

  for (size_t i = 0; i < old_capacity; i++) {
    uint64_t val = old_set[i];
    if (val == UINT64_MAX) {
      continue;
    }

    *aoc_hashset_find(h, val) = val;
    h->count++;
  }

  free(old_set);
}

bool aoc_hashset_insert(struct aoc_hashset *h, uint64_t val) {
  ASSERT(val != UINT64_MAX, "hash set reserves UINT64_MAX");

  uint64_t *cell = aoc_hashset_find(h, val);
  if (*cell != UINT64_MAX) {
    return false;
  }

  h->count++;
  *cell = val;

  size_t capacity = (size_t)1 << h->capacity_exp;

  // ~75% full
  if (h->count >= capacity - (capacity >> 2)) {
    aoc_hashset_resize(h);
  }

  return true;
}

bool aoc_hashset_contains(struct aoc_hashset *h, uint64_t val) {
  ASSERT(val != UINT64_MAX, "hash set reserves UINT64_MAX");

  return *aoc_hashset_find(h, val) == val;
}

static void aoc_md5_compress_bytes(uint32_t state[4], const uint8_t bytes[64]) {
  uint32_t block[16];

  for (size_t i = 0; i < 16; i++) {
    const uint8_t *p = bytes + i * 4;
    block[i] = (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
  }

  aoc_md5_compress(state, block);
}

void aoc_md5_streaming_context_init(struct aoc_md5_streaming_context *ctx) {
  aoc_md5_initialize(ctx->state);
  ctx->length = 0;
}

void aoc_md5_streaming_context_update(struct aoc_md5_streaming_context *ctx, const uint8_t *data, size_t len) {
  if (len == 0) {
    return;
  }

  size_t used = ctx->length % 64;
  ctx->length += len;

  if (used != 0) {
    size_t remains = 64 - used;

    size_t to_add;
    if (remains > len) {
      to_add = len;
    } else {
      to_add = remains;
    }

    memcpy(ctx->buffer + used, data, to_add);

    used += to_add;
    data += to_add;
    len -= to_add;

    if (used < 64) {
      return;
    }

    aoc_md5_compress_bytes(ctx->state, ctx->buffer);
  }

  while (len >= 64) {
    aoc_md5_compress_bytes(ctx->state, data);
    data += 64;
    len -= 64;
  }

  if (len != 0) {
    memcpy(ctx->buffer, data, len);
  }
}

void aoc_md5_streaming_context_finalize(struct aoc_md5_streaming_context *ctx) {
  size_t used = ctx->length % 64;
  uint64_t bits = (uint64_t)ctx->length * 8;

  ctx->buffer[used++] = 0x80;
  memset(ctx->buffer + used, 0, 64 - used);

  if (used > 56) {
    aoc_md5_compress_bytes(ctx->state, ctx->buffer);
    memset(ctx->buffer, 0, sizeof(ctx->buffer));
  }

  for (size_t i = 0; i < 8; i++) {
    ctx->buffer[56 + i] = (uint8_t)(bits >> (i * 8));
  }

  aoc_md5_compress_bytes(ctx->state, ctx->buffer);
}
