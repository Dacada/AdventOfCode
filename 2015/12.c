#include <aoclib.h>
#include <ctype.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int parse_int(const char *const input, const int start, const int end) {
  int number = 0;
  bool negative = false;

  const char c = input[start];
  if (c == '-') {
    negative = true;
  } else {
    number = c - 0x30;
  }

  for (int i = start + 1; i < end; i++) {
    number = number * 10 + input[i] - 0x30;
  }

  if (negative)
    return -number;
  else
    return number;
}

enum json_token_type {
  JSON_PRIMITIVE,
  JSON_STRING,
  JSON_ARRAY,
  JSON_OBJECT,
};

struct json_token {
  enum json_token_type type;
  int start;
  int end;
  int size;
};

__attribute__((noreturn))
static void bail(const char *msg) {
  fprintf(stderr, "%s", msg);
  abort();
}

static void skip_space(int *idx, const char *input) {
  while (isspace(input[*idx])) {
    *idx += 1;
  }
}

static void tokenize(int *idx, const char *input, struct aoc_dynarr *arr);

static void tokenize_object(int *idx, const char *input, struct aoc_dynarr *arr) {
  ASSERT(input[*idx] == '{', "parse error");
  *idx += 1;

  aoc_dynarr_grow(arr, 1);
  int dynarr_idx = arr->len - 1;
  struct json_token token;

  token.type = JSON_OBJECT;
  token.start = *idx;

  token.size = 0;
  while (input[*idx] != '}' && input[*idx] != '\0') {
    tokenize(idx, input, arr);

    skip_space(idx, input);
    if (input[*idx] != ':') {
      bail("expected : in object");
    } else {
      *idx += 1;
      skip_space(idx, input);
    }

    tokenize(idx, input, arr);

    token.size += 1;

    if (input[*idx] != ',') {
      skip_space(idx, input);
      if (input[*idx] != '}') {
        bail("expected , in object");
      }
      break;
    } else {
      *idx += 1;
      skip_space(idx, input);
    }
  }

  if (input[*idx] == '\0') {
    bail("missmatched {} brackets");
  }

  token.end = *idx;
  *idx += 1;

  AOC_DYNARR_IDX(*arr, dynarr_idx, struct json_token) = token;
}

static void tokenize_array(int *idx, const char *input, struct aoc_dynarr *arr) {
  ASSERT(input[*idx] == '[', "parse error");
  *idx += 1;

  aoc_dynarr_grow(arr, 1);
  int dynarr_idx = arr->len - 1;
  struct json_token token;

  token.type = JSON_ARRAY;
  token.start = *idx;

  token.size = 0;
  while (input[*idx] != ']' && input[*idx] != '\0') {
    tokenize(idx, input, arr);
    token.size += 1;

    skip_space(idx, input);

    if (input[*idx] != ',') {
      skip_space(idx, input);
      if (input[*idx] != ']') {
        bail("expected , in array");
      }
      break;
    } else {
      *idx += 1;
      skip_space(idx, input);
    }
  }

  if (input[*idx] == '\0') {
    bail("missmatched [] brackets");
  }

  token.end = *idx;
  *idx += 1;

  AOC_DYNARR_IDX(*arr, dynarr_idx, struct json_token) = token;
}

static void tokenize_string(int *idx, const char *input, struct aoc_dynarr *arr) {
  ASSERT(input[*idx] == '"', "parse error");
  *idx += 1;

  struct json_token *token = aoc_dynarr_grow(arr, 1);
  token->type = JSON_STRING;
  token->start = *idx;

  while (input[*idx] != '"' && input[*idx] != '\0') {
    *idx += 1;
  }

  if (input[*idx] == '\0') {
    bail("missmatched quotes");
  }

  token->end = *idx;
  *idx += 1;

  token->size = 1;
}

static void tokenize_primitive(int *idx, const char *input, struct aoc_dynarr *arr) {
  struct json_token *token = aoc_dynarr_grow(arr, 1);
  token->type = JSON_PRIMITIVE;
  token->start = *idx;

  if (input[*idx] == '-') {
    *idx += 1;
  }

  if (!isdigit(input[*idx])) {
    bail("expected digit");
  }

  while (isdigit(input[*idx])) {
    *idx += 1;
  }

  token->end = *idx;
  token->size = 1;
}

static void tokenize(int *idx, const char *input, struct aoc_dynarr *arr) {
  switch (input[*idx]) {
  case '{':
    tokenize_object(idx, input, arr);
    break;
  case '[':
    tokenize_array(idx, input, arr);
    break;
  case '"':
    tokenize_string(idx, input, arr);
    break;
  default:
    tokenize_primitive(idx, input, arr);
    break;
  }
}

static struct json_token *get_tokens(const char *input, unsigned int *const num_tokens) {
  struct aoc_dynarr arr;
  aoc_dynarr_init(&arr, sizeof(struct json_token), 128);

  int idx = 0;
  tokenize(&idx, input, &arr);

  *num_tokens = arr.len;
  return arr.data;
}

static void solution1(const char *const input, char *const output) {
  unsigned int num_tokens;
  struct json_token *tokens = get_tokens(input, &num_tokens);

  int total = 0;
  for (unsigned int i = 0; i < num_tokens; i++) {
    struct json_token token = tokens[i];
    if (token.type == JSON_PRIMITIVE) {
      char c = input[token.start];
      if (c == '-' || (c >= '0' && c <= '9')) {
        int n = parse_int(input, token.start, token.end);
        total += n;
      }
    }
  }

  free(tokens);
  snprintf(output, OUTPUT_BUFFER_SIZE, "%d", total);
}

static int sum_without_reds(const char *const input, const struct json_token *const tokens, const size_t count,
                            int *const total) {
  char c;
  int j, tmp_total;
  bool found_red;

  if (count == 0) {
    return 0;
  }

  const struct json_token token = tokens[0];
  switch (token.type) {
  case JSON_PRIMITIVE:
    c = input[token.start];
    if (c == '-' || (c >= '0' && c <= '9')) {
      int n = parse_int(input, token.start, token.end);
      *total += n;
    }
    return 1;

  case JSON_STRING:
    return 1;

  case JSON_ARRAY:
    j = 0;
    for (int i = 0; i < token.size; i++) {
      j += sum_without_reds(input, tokens + 1 + j, count - j, total);
    }
    return j + 1;

  case JSON_OBJECT:
    j = 0;
    tmp_total = 0;
    found_red = false;

    for (int i = 0; i < token.size; i++) {
      j += sum_without_reds(input, tokens + 1 + j, count - j, &tmp_total);

      const struct json_token *value_token = tokens + 1 + j;
      if (value_token->type == JSON_STRING &&
          strncmp("red", input + value_token->start, value_token->end - value_token->start) == 0) {
        found_red = true;
        j += 1;
      } else {
        j += sum_without_reds(input, value_token, count - j, &tmp_total);
      }
    }

    if (!found_red) {
      *total += tmp_total;
    }

    return j + 1;
  default:
    FAIL("undefined token");
    return 0;
  }
}

static void solution2(const char *const input, char *const output) {
  unsigned int num_tokens;
  struct json_token *tokens = get_tokens(input, &num_tokens);

  int total = 0;
  sum_without_reds(input, tokens, num_tokens, &total);

  free(tokens);
  snprintf(output, OUTPUT_BUFFER_SIZE, "%d", total);
}

int main(int argc, char *argv[]) { return aoc_run(argc, argv, solution1, solution2); }
