# json_escape_scan - Deterministic JSON record scan, byte-class switch/LUT dispatch,
# escape length estimation, and signed integer field aggregation (Julia).
# Usage: julia -O3 main.jl [N] (default N = 1000000)

using Printf

const POOL_SIZE = 2048
const MASK56 = UInt64(0x00FFFFFFFFFFFFFF)

@inline function next_rng(state::Int64)::Int64
    return (state * Int64(1103515245) + Int64(12345)) & Int64(0x7FFFFFFF)
end

@inline function classify_byte(b::UInt8)::Int
    if b == UInt8('"')
        return 1
    elseif b == UInt8('\\')
        return 2
    elseif b == 0x08 || b == 0x09 || b == 0x0A || b == 0x0C || b == 0x0D
        return 3
    elseif b < 0x20
        return 4
    elseif b == UInt8('{') || b == UInt8('}') || b == UInt8('[') || b == UInt8(']') || b == UInt8(':') || b == UInt8(',')
        return 5
    elseif b == UInt8(' ')
        return 6
    elseif b >= UInt8('0') && b <= UInt8('9')
        return 7
    elseif b == UInt8('-')
        return 8
    elseif (b >= UInt8('A') && b <= UInt8('Z')) || (b >= UInt8('a') && b <= UInt8('z')) || b == UInt8('_')
        return 9
    elseif b >= 0x80
        return 10
    else
        return 11
    end
end

function build_pool()::Vector{Vector{UInt8}}
    esc_chars = (UInt8('"'), UInt8('\\'), UInt8('n'), UInt8('t'), UInt8('r'), UInt8('b'), UInt8('f'), UInt8('/'))
    punct_chars = (UInt8('{'), UInt8('}'), UInt8('['), UInt8(']'), UInt8(':'), UInt8(','), UInt8(' '), UInt8('-'))
    pool = Vector{Vector{UInt8}}(undef, POOL_SIZE)
    rng = Int64(987654321)

    for r in 1:POOL_SIZE
        rng = next_rng(rng); id_val = rng % 100000
        rng = next_rng(rng); score_val = (rng % 2001) - 1000
        rng = next_rng(rng); msg_len = 8 + Int(rng % 24)
        rec = Vector{UInt8}(codeunits("{\"id\":$(id_val),\"v\":$(score_val),\"m\":\""))

        for _ in 1:msg_len
            rng = next_rng(rng); t = rng % 100
            if t < 6
                rng = next_rng(rng)
                push!(rec, UInt8('\\'))
                push!(rec, esc_chars[Int(rng & 7) + 1])
            elseif t < 11
                rng = next_rng(rng)
                push!(rec, UInt8(rng & 0x1F))
            elseif t < 16
                rng = next_rng(rng)
                push!(rec, 0xC3)
                push!(rec, UInt8(0x80 + (rng & 0x3F)))
            elseif t < 24
                rng = next_rng(rng)
                push!(rec, punct_chars[Int(rng & 7) + 1])
            elseif t < 42
                rng = next_rng(rng)
                push!(rec, UInt8(48 + (rng % 10)))
            else
                rng = next_rng(rng); c = rng % 52
                push!(rec, UInt8(c < 26 ? (97 + c) : (65 + (c - 26))))
            end
        end
        push!(rec, UInt8('"'))
        push!(rec, UInt8('}'))
        pool[r] = rec
    end
    return pool
end

function run_once(n::Int64, pool::Vector{Vector{UInt8}})
    esc_needed = Int64(0)
    esc_seqs = Int64(0)
    tokens = Int64(0)
    out_bytes = Int64(0)
    val_sum = Int64(0)
    chk = UInt64(0)

    @inbounds for i in Int64(0):(n - 1)
        rec = pool[Int(((i * 131) + (i >> 4)) & 2047) + 1]
        in_str = false
        escaped = false
        in_num = false
        num_neg = false
        num_acc = Int64(0)
        rchk = UInt64(0)

        for b in rec
            cls = classify_byte(b)
            rchk = (rchk * UInt64(31) + UInt64(cls)) & MASK56

            if in_str
                if escaped
                    escaped = false
                    out_bytes += 1
                elseif cls == 1
                    in_str = false
                elseif cls == 2
                    escaped = true
                    esc_seqs += 1
                    esc_needed += 1
                    out_bytes += 2
                elseif cls == 3
                    esc_needed += 1
                    out_bytes += 2
                elseif cls == 4
                    esc_needed += 1
                    out_bytes += 6
                else
                    out_bytes += 1
                end
            elseif cls == 7
                if !in_num
                    in_num = true
                    num_neg = false
                    num_acc = Int64(b - UInt8('0'))
                else
                    num_acc = num_acc * 10 + Int64(b - UInt8('0'))
                end
            elseif cls == 8 && !in_num
                in_num = true
                num_neg = true
                num_acc = Int64(0)
            else
                if in_num
                    val_sum += num_neg ? -num_acc : num_acc
                    in_num = false
                end
                if cls == 1
                    in_str = true
                elseif cls == 5
                    tokens += 1
                end
            end
        end
        if in_num
            val_sum += num_neg ? -num_acc : num_acc
        end
        chk = (chk * UInt64(131) + rchk + UInt64(i & 255)) & MASK56
    end
    return (esc_needed, esc_seqs, tokens, out_bytes, val_sum, chk)
end

function main()
    n = length(ARGS) >= 1 ? parse(Int64, ARGS[1]) : Int64(1000000)
    pool = build_pool()
    warm = parse(Int, get(ENV, "ZED_BENCH_WARM_ITERS", "0"))
    for _ in 1:warm
        run_once(n, pool)
    end
    t0 = warm > 0 ? time_ns() : UInt64(0)
    esc_needed, esc_seqs, tokens, out_bytes, val_sum, chk = run_once(n, pool)
    if warm > 0
        println(stderr, "WARM_NS=", time_ns() - t0)
    end
    @printf(
        "records=%d esc_needed=%d esc_seqs=%d tokens=%d out_bytes=%d val_sum=%d chk=%014x\n",
        n, esc_needed, esc_seqs, tokens, out_bytes, val_sum, chk
    )
end

main()
