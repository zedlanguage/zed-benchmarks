# spectral_norm - CLBG eigenvalue spectral-norm benchmark (Julia).
# Usage: julia -O3 main.jl [N] (default N = 2000)

using Printf

@inline function eval_a(i::Int, j::Int)
    ij = i + j
    return 1.0 / Float64(((ij * (ij + 1)) >> 1) + i + 1)
end

function eval_a_times_u!(u::Vector{Float64}, au::Vector{Float64})
    n = length(u)
    @inbounds for i in 0:(n - 1)
        s = 0.0
        for j in 0:(n - 1)
            s += eval_a(i, j) * u[j + 1]
        end
        au[i + 1] = s
    end
end

function eval_at_times_u!(u::Vector{Float64}, atu::Vector{Float64})
    n = length(u)
    @inbounds for i in 0:(n - 1)
        s = 0.0
        for j in 0:(n - 1)
            s += eval_a(j, i) * u[j + 1]
        end
        atu[i + 1] = s
    end
end

function eval_ata_times_u!(u::Vector{Float64}, atau::Vector{Float64}, tmp::Vector{Float64})
    eval_a_times_u!(u, tmp)
    eval_at_times_u!(tmp, atau)
end

function run_once(n::Int)
    u = ones(Float64, n)
    v = zeros(Float64, n)
    tmp = zeros(Float64, n)
    for _ in 1:10
        eval_ata_times_u!(u, v, tmp)
        eval_ata_times_u!(v, u, tmp)
    end
    vbv = 0.0
    vv = 0.0
    @inbounds for i in 1:n
        vbv += u[i] * v[i]
        vv += v[i] * v[i]
    end
    return sqrt(vbv / vv)
end

function main()
    n = length(ARGS) >= 1 ? parse(Int, ARGS[1]) : 2000
    warm = parse(Int, get(ENV, "ZED_BENCH_WARM_ITERS", "0"))
    for _ in 1:warm
        run_once(n)
    end
    t0 = warm > 0 ? time_ns() : UInt64(0)
    res = run_once(n)
    if warm > 0
        println(stderr, "WARM_NS=", time_ns() - t0)
    end
    @printf("%.9f\n", res)
end

main()
