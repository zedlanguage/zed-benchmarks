"""binary_trees - CLBG binary tree allocation, traversal, and deallocation (Python).
Usage: python3 main.py [N] (default N = 18)
"""
import sys


def make_tree(depth):
    if depth > 0:
        d = depth - 1
        return (make_tree(d), make_tree(d))
    return (None, None)


def check_tree(node):
    left, right = node
    if left is None:
        return 1
    return 1 + check_tree(left) + check_tree(right)


def main():
    n = int(sys.argv[1]) if len(sys.argv) > 1 else 18
    min_depth = 4
    max_depth = max(min_depth + 2, n)
    stretch_depth = max_depth + 1

    stretch = make_tree(stretch_depth)
    print(f"stretch tree of depth {stretch_depth}\t check: {check_tree(stretch)}")
    del stretch

    long_lived = make_tree(max_depth)

    for depth in range(min_depth, max_depth + 1, 2):
        iterations = 1 << (max_depth - depth + min_depth)
        check = 0
        for _ in range(iterations):
            check += check_tree(make_tree(depth))
        print(f"{iterations}\t trees of depth {depth}\t check: {check}")

    print(f"long lived tree of depth {max_depth}\t check: {check_tree(long_lived)}")


if __name__ == "__main__":
    main()
