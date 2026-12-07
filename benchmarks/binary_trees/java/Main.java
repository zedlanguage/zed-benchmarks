// binary_trees - CLBG binary tree allocation, traversal, and deallocation (Java).
// Usage: java Main [N] (default N = 18)

public final class Main {
    private static final class Node {
        final Node left;
        final Node right;

        Node(Node left, Node right) {
            this.left = left;
            this.right = right;
        }
    }

    private static Node makeTree(int depth) {
        if (depth > 0) {
            return new Node(makeTree(depth - 1), makeTree(depth - 1));
        }
        return new Node(null, null);
    }

    private static long checkTree(Node node) {
        if (node.left == null) {
            return 1L;
        }
        return 1L + checkTree(node.left) + checkTree(node.right);
    }

    private static String runOnce(int n) {
        final int minDepth = 4;
        int maxDepth = Math.max(minDepth + 2, n);
        int stretchDepth = maxDepth + 1;
        StringBuilder sb = new StringBuilder();

        Node stretch = makeTree(stretchDepth);
        sb.append("stretch tree of depth ").append(stretchDepth)
            .append("\t check: ").append(checkTree(stretch)).append('\n');

        Node longLived = makeTree(maxDepth);

        for (int depth = minDepth; depth <= maxDepth; depth += 2) {
            int iterations = 1 << (maxDepth - depth + minDepth);
            long check = 0L;
            for (int i = 0; i < iterations; i++) {
                check += checkTree(makeTree(depth));
            }
            sb.append(iterations).append("\t trees of depth ").append(depth)
                .append("\t check: ").append(check).append('\n');
        }

        sb.append("long lived tree of depth ").append(maxDepth)
            .append("\t check: ").append(checkTree(longLived)).append('\n');
        return sb.toString();
    }

    public static void main(String[] args) {
        int n = args.length > 0 ? Integer.parseInt(args[0]) : 18;
        String warmEnv = System.getenv("ZED_BENCH_WARM_ITERS");
        int warmIters = (warmEnv != null && !warmEnv.isEmpty()) ? Integer.parseInt(warmEnv) : 0;
        for (int w = 0; w < warmIters; w++) {
            runOnce(n);
        }
        long t0 = warmIters > 0 ? System.nanoTime() : 0L;
        String out = runOnce(n);
        if (warmIters > 0) {
            System.err.println("WARM_NS=" + (System.nanoTime() - t0));
        }
        System.out.print(out);
    }
}
