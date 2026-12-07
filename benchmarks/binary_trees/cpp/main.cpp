// binary_trees - CLBG binary tree allocation, traversal, and deallocation (C++).
// Usage: binary_trees [N] (default N = 18)

#include <algorithm>
#include <cstdio>
#include <cstdlib>

namespace {

struct Node {
    Node* left;
    Node* right;

    ~Node() {
        delete left;
        delete right;
    }
};

Node* make_tree(int depth) {
    if (depth > 0) {
        return new Node{make_tree(depth - 1), make_tree(depth - 1)};
    }
    return new Node{nullptr, nullptr};
}

long long check_tree(const Node* node) {
    if (!node->left) {
        return 1;
    }
    return 1 + check_tree(node->left) + check_tree(node->right);
}

}  // namespace

int main(int argc, char** argv) {
    const int n = (argc > 1) ? std::atoi(argv[1]) : 18;
    constexpr int kMinDepth = 4;
    const int max_depth = std::max(kMinDepth + 2, n);
    const int stretch_depth = max_depth + 1;

    Node* stretch = make_tree(stretch_depth);
    std::printf("stretch tree of depth %d\t check: %lld\n", stretch_depth, check_tree(stretch));
    delete stretch;

    Node* long_lived = make_tree(max_depth);

    for (int depth = kMinDepth; depth <= max_depth; depth += 2) {
        const int iterations = 1 << (max_depth - depth + kMinDepth);
        long long check = 0;
        for (int i = 0; i < iterations; ++i) {
            Node* t = make_tree(depth);
            check += check_tree(t);
            delete t;
        }
        std::printf("%d\t trees of depth %d\t check: %lld\n", iterations, depth, check);
    }

    std::printf("long lived tree of depth %d\t check: %lld\n", max_depth, check_tree(long_lived));
    delete long_lived;
    return 0;
}
