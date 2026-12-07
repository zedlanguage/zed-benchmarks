# mandelbrot - CLBG Mandelbrot set bit-packed PBM checksum benchmark (Julia).
# Usage: julia -O3 main.jl [N] (default N = 4000)

using Printf

function run_once(n::Int)
    inv_n = 2.0 / Float64(n)
    fnv = UInt64(14695981039346656037)
    prime = UInt64(1099511628211)
    total_bytes = UInt64(0)
    inside = UInt64(0)

    for y in 0:(n - 1)
        ci = inv_n * Float64(y) - 1.0
        byte_acc = UInt8(0)
        bit_num = 0

        for x in 0:(n - 1)
            cr = inv_n * Float64(x) - 1.5
            zr = 0.0
            zi = 0.0
            tr = 0.0
            ti = 0.0
            for _ in 1:50
                zi = 2.0 * zr * zi + ci
                zr = tr - ti + cr
                tr = zr * zr
                ti = zi * zi
                if tr + ti > 4.0
                    break
                end
            end
            byte_acc <<= 1
            if tr + ti <= 4.0
                byte_acc |= UInt8(1)
                inside += UInt64(1)
            end
            bit_num += 1
            if bit_num == 8
                fnv = (fnv ⊻ UInt64(byte_acc)) * prime
                total_bytes += UInt64(1)
                byte_acc = UInt8(0)
                bit_num = 0
            elseif x == n - 1
                byte_acc <<= (8 - (n & 7))
                fnv = (fnv ⊻ UInt64(byte_acc)) * prime
                total_bytes += UInt64(1)
                byte_acc = UInt8(0)
                bit_num = 0
            end
        end
    end
    return (total_bytes, inside, fnv)
end

function main()
    n = length(ARGS) >= 1 ? parse(Int, ARGS[1]) : 4000
    warm = parse(Int, get(ENV, "ZED_BENCH_WARM_ITERS", "0"))
    for _ in 1:warm
        run_once(n)
    end
    t0 = warm > 0 ? time_ns() : UInt64(0)
    total_bytes, inside, fnv = run_once(n)
    if warm > 0
        println(stderr, "WARM_NS=", time_ns() - t0)
    end
    @printf("P4 %d %d bytes=%u inside=%u fnv64=%016x\n", n, n, total_bytes, inside, fnv)
end

main()
