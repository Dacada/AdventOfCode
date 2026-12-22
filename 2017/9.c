#include <aoclib.h>
#include <stdio.h>

enum token_type {
  TOK_GROUP,
  TOK_GARBAGE,
};

struct token {
  enum token_type type;
  size_t size;
};

static void tokenize_garbage(int *idx, const char *input, struct aoc_dynarr *arr) {
  ASSERT(input[*idx] == '<', "tokenization error");
  *idx += 1;

  struct token *token = aoc_dynarr_grow(arr, 1);
  token->type = TOK_GARBAGE;

  enum {
    RUNNING,
    CANCELLED,
  } state = RUNNING;

  token->size = 0;
  for (;; *idx += 1) {
    if (state == CANCELLED) {
      state = RUNNING;
      continue;
    }

    char c = input[*idx];

    if (c == '!') {
      state = CANCELLED;
      continue;
    }

    if (c == '>') {
      break;
    }

    token->size++;
  }

  *idx += 1;
}

static void tokenize(int *idx, const char *input, struct aoc_dynarr *arr);
static void tokenize_group(int *idx, const char *input, struct aoc_dynarr *arr) {
  ASSERT(input[*idx] == '{', "tokenization error");
  *idx += 1;

  aoc_dynarr_grow(arr, 1);
  int dynarr_idx = arr->len - 1;
  struct token token;

  token.type = TOK_GROUP;

  token.size = 0;
  while (input[*idx] != '}' && input[*idx] != '\0') {
    tokenize(idx, input, arr);
    token.size++;

    if (input[*idx] == ',') {
      *idx += 1;
    } else {
      ASSERT(input[*idx] == '}', "tokenization error");
    }
  }
  ASSERT(input[*idx] == '}', "tokenization error");

  *idx += 1;

  AOC_DYNARR_IDX(*arr, dynarr_idx, struct token) = token;
}

static void tokenize(int *idx, const char *input, struct aoc_dynarr *arr) {
  switch (input[*idx]) {
  case '{':
    tokenize_group(idx, input, arr);
    break;
  case '<':
    tokenize_garbage(idx, input, arr);
    break;
  default:
    FAIL("tokenization error %c %d", input[*idx], *idx);
  }
}

static struct token *get_tokens(const char *input, int *len) {
  struct aoc_dynarr arr;
  aoc_dynarr_init(&arr, sizeof(struct token), 128);

  int idx = 0;
  tokenize(&idx, input, &arr);

  *len = arr.len;
  return arr.data;
}

static size_t score_groups(struct token *token, int score, int *total) {
  if (token->type == TOK_GARBAGE) {
    *total = 0;
    return 1;
  }

  size_t offset = 0;
  *total = score;

  for (size_t i = 0; i < token->size; i++) {
    int this_score;
    offset += score_groups(token + 1 + offset, score + 1, &this_score);
    *total += this_score;
  }

  return offset + 1;
}

static void solution1(const char *input, char *const output) {
  int len;
  struct token *tokens = get_tokens(input, &len);

  int res;
  score_groups(tokens, 1, &res);

  snprintf(output, OUTPUT_BUFFER_SIZE, "%d", res);
  free(tokens);
}

static int count_garbage(struct token *tokens, int len) {
  int total = 0;
  for (int i = 0; i < len; i++) {
    if (tokens[i].type == TOK_GARBAGE) {
      total += tokens[i].size;
    }
  }
  return total;
}

static void solution2(const char *input, char *const output) {
  int len;
  struct token *tokens = get_tokens(input, &len);

  int res = count_garbage(tokens, len);

  snprintf(output, OUTPUT_BUFFER_SIZE, "%d", res);
  free(tokens);
}

int main(int argc, char *argv[]) { return aoc_run(argc, argv, solution1, solution2); }
