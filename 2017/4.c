#include <aoclib.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

struct passphrase {
  int len;
  uint64_t *words;
};

static bool parse_word(const char **input, void *vword) {
  uint64_t *word = vword;
  if (**input == '\0' || **input == '\n') {
    return false;
  }

  *word = aoc_parse_bijective_base26(input, 'a');
  aoc_skip_space_ex_newline(input);
  return true;
}

static bool parse_passphrase(const char **input, void *vpass) {
  struct passphrase *pass = vpass;
  if (**input == '\0') {
    return false;
  }

  pass->words = aoc_parse_sequence(input, &pass->len, sizeof(*pass->words), 16, parse_word);
  aoc_skip_space(input);
  return true;
}

struct permute_args {
  uint64_t val;
  char *str;
  int len;
  struct aoc_hashset *set;
  bool valid;
};

static void permute_cb(int *permuted_indices, void *vargs) {
  struct permute_args *args = vargs;

  if (!args->valid) {
    return;
  }

  char permutation[AOC_FORMATTED_BIJECTIVE_BASE26_SIZE];
  for (int i = 0; i < args->len; i++) {
    permutation[i] = args->str[permuted_indices[i]];
  }
  permutation[args->len] = '\0';

  const char *ptr = permutation;
  uint64_t val = aoc_parse_bijective_base26(&ptr, 'a');
  if (val == args->val) {
    return;
  }

  if (aoc_hashset_contains(args->set, val)) {
    args->valid = false;
    DBG("collision: %s", permutation);
  }
}

static bool test_anagrams(uint64_t word, struct aoc_hashset *set) {
  char str[AOC_FORMATTED_BIJECTIVE_BASE26_SIZE];
  aoc_format_bijective_base26(word, 'a', str);
  int len = strlen(str);
  int indices[len];
  for (int i = 0; i < len; i++) {
    indices[i] = i;
  }

  struct permute_args args;
  args.val = word;
  args.str = str;
  args.len = len;
  args.set = set;
  args.valid = true;

  aoc_permute(indices, len, permute_cb, &args);

  return args.valid;
}

static void solution(const char *input, char *const output, bool anagrams) {
  int len;
  struct passphrase *passphrases = aoc_parse_sequence(&input, &len, sizeof(*passphrases), 128, parse_passphrase);

  int total = 0;
  for (int i = 0; i < len; i++) {
    struct aoc_hashset set;
    aoc_hashset_init(&set, 4);

    bool valid = true;

    for (int j = 0; j < passphrases[i].len; j++) {
      if (!aoc_hashset_insert(&set, passphrases[i].words[j])) {
        valid = false;
        break;
      }
    }

    for (int j = 0; j < passphrases[i].len; j++) {
      if (anagrams && valid && !test_anagrams(passphrases[i].words[j], &set)) {
        valid = false;
        break;
      }
    }

    aoc_hashset_free(&set);

    if (valid) {
      total += 1;
    }
  }

  snprintf(output, OUTPUT_BUFFER_SIZE, "%d", total);

  for (int i = 0; i < len; i++) {
    free(passphrases[i].words);
  }
  free(passphrases);
}

static void solution1(const char *input, char *const output) { solution(input, output, false); }

static void solution2(const char *input, char *const output) { solution(input, output, true); }

int main(int argc, char *argv[]) { return aoc_run(argc, argv, solution1, solution2); }
