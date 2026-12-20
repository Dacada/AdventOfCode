#include <aoclib.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

struct node {
  uint64_t id;
  int weight;
  long total_weight;

  int nchildren;
  uint64_t *children;

  uint64_t parent_id;
};

static bool parse_child_id(const char **input, void *val) {
  uint64_t *id = val;
  if (**input == '\n') {
    return false;
  }

  *id = aoc_parse_bijective_base26(input, 'a');
  if (**input == ',') {
    aoc_expect_text(input, ", ", 2);
  }

  return true;
}

static bool parse_node(const char **input, void *val) {
  struct node *node = val;
  if (**input == '\0') {
    return false;
  }

  node->id = aoc_parse_bijective_base26(input, 'a');
  aoc_expect_text(input, " (", 2);

  node->weight = aoc_parse_int(input);
  aoc_expect_char(input, ')');

  node->parent_id = UINT64_MAX;
  node->total_weight = -1;

  aoc_skip_space(input);
  if (**input != '-') {
    node->nchildren = 0;
    node->children = NULL;
    return true;
  }

  aoc_expect_text(input, "-> ", 3);
  node->children = aoc_parse_sequence(input, &node->nchildren, sizeof(*node->children), 16, parse_child_id);

  aoc_skip_space(input);
  return true;
}

static void populate_parents(struct node *nodes, int nnodes) {
  for (int i = 0; i < nnodes; i++) {
    for (int j = 0; j < nodes[i].nchildren; j++) {
      struct node *child = bsearch(&nodes[i].children[j], nodes, nnodes, sizeof(*nodes), aoc_cmp_u64);
      ASSERT(child != NULL, "missing child??");
      child->parent_id = nodes[i].id;
    }
  }
}

static struct node *find_root(struct node *nodes) {
  for (int i = 0;; i++) {
    if (nodes[i].parent_id == UINT64_MAX) {
      return &nodes[i];
    }
  }
  FAIL("no roots????");
}

#ifdef DEBUG
static void verify_one_root(struct node *nodes, int nnodes) {
  bool found = false;
  for (int i = 0; i<nnodes; i++) {
    if (nodes[i].parent_id == UINT64_MAX) {
      ASSERT(!found, "too many roots");
      found = true;
    }
  }
  ASSERT(found, "no roots");
}
#endif

static void solution1(const char *input, char *const output) {
  int nnodes;
  struct node *nodes = aoc_parse_sequence(&input, &nnodes, sizeof(*nodes), 128, parse_node);
  qsort(nodes, nnodes, sizeof(*nodes), aoc_cmp_u64);
  populate_parents(nodes, nnodes);

#ifdef DEBUG
  verify_one_root(nodes, nnodes);
#endif
  struct node *root = find_root(nodes);

  char name[AOC_FORMATTED_BIJECTIVE_BASE26_SIZE];
  aoc_format_bijective_base26(root->id, 'a', name);

  snprintf(output, OUTPUT_BUFFER_SIZE, "%s", name);
  for (int i = 0; i < nnodes; i++) {
    free(nodes[i].children);
  }
  free(nodes);
}

static void calc_node_total_weight(struct node *node, struct node *nodes, int nnodes) {
  if (node->total_weight != -1) {
    return;
  }

  node->total_weight = node->weight;
  for (int i = 0; i < node->nchildren; i++) {
    struct node *child = bsearch(&node->children[i], nodes, nnodes, sizeof(*nodes), aoc_cmp_u64);
    calc_node_total_weight(child, nodes, nnodes);
    node->total_weight += child->total_weight;
  }
}

static bool find_unbalancing_node(struct node *node, long *expected_weight, struct node *nodes, int nnodes) {
  if (node->nchildren == 0) {
    return false;
  }

  if (node->nchildren == 1) {
    struct node *child = bsearch(&node->children[0], nodes, nnodes, sizeof(*nodes), aoc_cmp_u64);
    return find_unbalancing_node(child, expected_weight, nodes, nnodes);
  }

  if (node->nchildren == 2) {
    struct node *child1 = bsearch(&node->children[0], nodes, nnodes, sizeof(*nodes), aoc_cmp_u64);
    struct node *child2 = bsearch(&node->children[1], nodes, nnodes, sizeof(*nodes), aoc_cmp_u64);
    bool found1 = find_unbalancing_node(child1, expected_weight, nodes, nnodes);
    bool found2 = find_unbalancing_node(child2, expected_weight, nodes, nnodes);
    ASSERT(!found1 || !found2, "both children can't be unbalanced!");
    return found1 || found2;
  }

  struct node_weight {
    long weight;
    struct node *node;
  };

  struct node_weight weights[node->nchildren];
  for (int i = 0; i < node->nchildren; i++) {
    struct node *child = bsearch(&node->children[i], nodes, nnodes, sizeof(*nodes), aoc_cmp_u64);
    calc_node_total_weight(node, nodes, nnodes);
    weights[i].weight = child->total_weight;
    weights[i].node = child;
  }
  qsort(weights, node->nchildren, sizeof(weights[0]), aoc_cmp_long);

  if (weights[0].weight != weights[1].weight) {
    long diff = weights[1].weight - weights[0].weight;
    *expected_weight = weights[0].node->weight + diff;
    find_unbalancing_node(weights[0].node, expected_weight, nodes, nnodes);
    return true;
  }

  if (weights[node->nchildren - 1].weight != weights[node->nchildren - 2].weight) {
    long diff = weights[node->nchildren - 2].weight - weights[node->nchildren - 1].weight;
    *expected_weight = weights[node->nchildren - 1].node->weight + diff;
    find_unbalancing_node(weights[node->nchildren - 1].node, expected_weight, nodes, nnodes);
    return true;
  }

  return false;
}

static void solution2(const char *input, char *const output) {
  int nnodes;
  struct node *nodes = aoc_parse_sequence(&input, &nnodes, sizeof(*nodes), 128, parse_node);
  qsort(nodes, nnodes, sizeof(*nodes), aoc_cmp_u64);
  populate_parents(nodes, nnodes);
  struct node *root = find_root(nodes);

  long expected;
  bool found = find_unbalancing_node(root, &expected, nodes, nnodes);
  ASSERT(found, "root is balanced???");

  snprintf(output, OUTPUT_BUFFER_SIZE, "%ld", expected);
  for (int i = 0; i < nnodes; i++) {
    free(nodes[i].children);
  }
  free(nodes);
}

int main(int argc, char *argv[]) { return aoc_run(argc, argv, solution1, solution2); }
