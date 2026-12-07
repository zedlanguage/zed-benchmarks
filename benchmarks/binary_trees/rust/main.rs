//! binary_trees - CLBG binary tree allocation, traversal, and deallocation (Rust).
//! Usage: binary_trees [N] (default N = 18)

#![forbid(unsafe_code)]

struct Node {
    left: Option<Box<Node>>,
    right: Option<Box<Node>>,
}

fn make_tree(depth: u32) -> Box<Node> {
    if depth > 0 {
        Box::new(Node {
            left: Some(make_tree(depth - 1)),
            right: Some(make_tree(depth - 1)),
        })
    } else {
        Box::new(Node {
            left: None,
            right: None,
        })
    }
}

fn check_tree(node: &Node) -> i64 {
    match (&node.left, &node.right) {
        (Some(l), Some(r)) => 1 + check_tree(l) + check_tree(r),
        _ => 1,
    }
}

fn main() {
    let n: u32 = std::env::args()
        .nth(1)
        .and_then(|s| s.parse().ok())
        .unwrap_or(18);
    const MIN_DEPTH: u32 = 4;
    let max_depth = (MIN_DEPTH + 2).max(n);
    let stretch_depth = max_depth + 1;

    {
        let stretch = make_tree(stretch_depth);
        println!(
            "stretch tree of depth {}\t check: {}",
            stretch_depth,
            check_tree(&stretch)
        );
    }

    let long_lived = make_tree(max_depth);

    let mut depth = MIN_DEPTH;
    while depth <= max_depth {
        let iterations = 1_u32 << (max_depth - depth + MIN_DEPTH);
        let mut check: i64 = 0;
        for _ in 0..iterations {
            let tree = make_tree(depth);
            check += check_tree(&tree);
        }
        println!("{}\t trees of depth {}\t check: {}", iterations, depth, check);
        depth += 2;
    }

    println!(
        "long lived tree of depth {}\t check: {}",
        max_depth,
        check_tree(&long_lived)
    );
}
