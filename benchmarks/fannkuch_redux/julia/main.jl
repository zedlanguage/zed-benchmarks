# fannkuch_redux - CLBG permutation reversal combinatorics benchmark (Julia).
# Usage: julia -O3 main.jl [N] (default N = 11)

function fannkuch(n::Int)
    perm = Vector{Int}(undef, n)
    perm1 = collect(1:n)
    count = zeros(Int, n)

    max_flips = 0
    checksum = 0
    perm_count = 0
    r = n

    @inbounds while true
        while r != 1
            count[r] = r
            r -= 1
        end
        for i in 1:n
            perm[i] = perm1[i]
        end
        flips = 0
        k = perm[1]
        while k != 1
            k2 = k >> 1
            for i in 1:k2
                tmp = perm[i]
                perm[i] = perm[k - i + 1]
                perm[k - i + 1] = tmp
            end
            flips += 1
            k = perm[1]
        end
        if flips > max_flips
            max_flips = flips
        end
        checksum += (perm_count & 1) == 0 ? flips : -flips

        while true
            if r == n
                return (checksum, max_flips)
            end
            perm0 = perm1[1]
            for i in 1:r
                perm1[i] = perm1[i + 1]
            end
            perm1[r + 1] = perm0
            count[r + 1] -= 1
            if count[r + 1] > 0
                break
            end
            r += 1
        end
        perm_count += 1
    end
end

function main()
    n = length(ARGS) >= 1 ? parse(Int, ARGS[1]) : 11
    warm = parse(Int, get(ENV, "ZED_BENCH_WARM_ITERS", "0"))
    for _ in 1:warm
        fannkuch(n)
    end
    t0 = warm > 0 ? time_ns() : UInt64(0)
    checksum, max_flips = fannkuch(n)
    if warm > 0
        println(stderr, "WARM_NS=", time_ns() - t0)
    end
    println(checksum)
    println("Pfannkuchen(", n, ") = ", max_flips)
end

main()
