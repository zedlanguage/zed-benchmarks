# binary_trees - CLBG binary tree allocation, traversal, and deallocation (Julia).
# Usage: julia -O3 main.jl [N] (default N = 18)

struct Node
    left::Union{Node, Nothing}
    right::Union{Node, Nothing}
end

function make_tree(depth::Int)::Node
    if depth > 0
        return Node(make_tree(depth - 1), make_tree(depth - 1))
    end
    return Node(nothing, nothing)
end

function check_tree(node::Node)::Int64
    if node.left === nothing
        return Int64(1)
    end
    return Int64(1) + check_tree(node.left) + check_tree(node.right)
end

function run_once(n::Int)::String
    min_depth = 4
    max_depth = max(min_depth + 2, n)
    stretch_depth = max_depth + 1
    io = IOBuffer()

    stretch = make_tree(stretch_depth)
    println(io, "stretch tree of depth ", stretch_depth, "\t check: ", check_tree(stretch))

    long_lived = make_tree(max_depth)

    for depth in min_depth:2:max_depth
        iterations = 1 << (max_depth - depth + min_depth)
        check = Int64(0)
        for _ in 1:iterations
            check += check_tree(make_tree(depth))
        end
        println(io, iterations, "\t trees of depth ", depth, "\t check: ", check)
    end

    println(io, "long lived tree of depth ", max_depth, "\t check: ", check_tree(long_lived))
    return String(take!(io))
end

function main()
    n = length(ARGS) >= 1 ? parse(Int, ARGS[1]) : 18
    warm = parse(Int, get(ENV, "ZED_BENCH_WARM_ITERS", "0"))
    for _ in 1:warm
        run_once(n)
    end
    t0 = warm > 0 ? time_ns() : UInt64(0)
    out = run_once(n)
    if warm > 0
        println(stderr, "WARM_NS=", time_ns() - t0)
    end
    print(out)
end

main()
