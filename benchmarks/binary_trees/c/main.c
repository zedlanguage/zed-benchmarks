/*
 * binary_trees - CLBG binary tree allocation, traversal, and deallocation (C).
 * Usage: binary_trees [N] (default N = 18)
 */
#include <stdio.h>
#include <stdlib.h>

typedef struct Node {
    struct Node *left;
    struct Node *right;
} Node;

static Node *make_tree(int depth) {
    Node *node = (Node *)malloc(sizeof(Node));
    if (!node) {
        exit(1);
    }
    if (depth > 0) {
        node->left = make_tree(depth - 1);
        node->right = make_tree(depth - 1);
    } else {
        node->left = NULL;
        node->right = NULL;
    }
    return node;
}

static long long check_tree(const Node *node) {
    if (!node->left) {
        return 1;
    }
    return 1 + check_tree(node->left) + check_tree(node->right);
}

static void free_tree(Node *node) {
    if (!node) {
        return;
    }
    if (node->left) {
        free_tree(node->left);
        free_tree(node->right);
    }
    free(node);
}

int main(int argc, char **argv) {
    int n = (argc > 1) ? atoi(argv[1]) : 18;
    const int min_depth = 4;
    int max_depth = (min_depth + 2 > n) ? (min_depth + 2) : n;
    int stretch_depth = max_depth + 1;

    Node *stretch = make_tree(stretch_depth);
    printf("stretch tree of depth %d\t check: %lld\n", stretch_depth, check_tree(stretch));
    free_tree(stretch);

    Node *long_lived = make_tree(max_depth);

    for (int depth = min_depth; depth <= max_depth; depth += 2) {
        int iterations = 1 << (max_depth - depth + min_depth);
        long long check = 0;
        for (int i = 0; i < iterations; ++i) {
            Node *t = make_tree(depth);
            check += check_tree(t);
            free_tree(t);
        }
        printf("%d\t trees of depth %d\t check: %lld\n", iterations, depth, check);
    }

    printf("long lived tree of depth %d\t check: %lld\n", max_depth, check_tree(long_lived));
    free_tree(long_lived);
    return 0;
}
