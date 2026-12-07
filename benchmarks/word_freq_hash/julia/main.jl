# word_freq_hash - Deterministic synthetic corpus hashing, lowercasing, and top-K sort (Julia).
# Usage: julia -O3 main.jl [N] (default N = 500000)

@inline function next_rng(state::Int64)::Int64
    return (state * Int64(1103515245) + Int64(12345)) & Int64(0x7FFFFFFF)
end

function generate_corpus(n_words::Int)::Vector{UInt8}
    delims = (UInt8(','), UInt8('.'), UInt8(';'), UInt8(':'), UInt8('!'), UInt8('?'), UInt8('\n'), UInt8(' '))
    buf = Vector{UInt8}(undef, n_words * 12 + 64)
    len = 0
    rng = Int64(123456789)

    @inbounds for _ in 1:n_words
        rng = next_rng(rng)
        r1 = rng % 100
        if r1 < 50
            rng = next_rng(rng)
            w = rng % 32
        elseif r1 < 85
            rng = next_rng(rng)
            w = 32 + (rng % 256)
        else
            rng = next_rng(rng)
            w = 288 + (rng % 3808)
        end
        wlen = 4 + Int(w % 6)
        rng = next_rng(rng); c1 = rng
        rng = next_rng(rng); c2 = rng
        rng = next_rng(rng); d = rng
        cap_first = (c1 & 3) == 0
        cap_all = (c2 & 7) == 0

        wh = w + Int64(1)
        for k in 0:(wlen - 1)
            wh = next_rng(wh)
            ch = UInt8(97 + ((wh >> 16) % 26))
            if cap_all || (cap_first && k == 0)
                ch -= UInt8(32)
            end
            len += 1
            buf[len] = ch
        end
        sep = delims[Int(d & 7) + 1]
        len += 1
        buf[len] = sep
        if sep != UInt8(' ') && sep != UInt8('\n')
            len += 1
            buf[len] = UInt8(' ')
        end
    end
    resize!(buf, len)
    return buf
end

function run_once(n_words::Int)::String
    buf = generate_corpus(n_words)
    counts = Dict{String, Int64}()
    sizehint!(counts, 8192)
    total_words = Int64(0)
    word = Vector{UInt8}(undef, 16)
    wlen = 0

    @inbounds for b in buf
        if (b >= UInt8('a') && b <= UInt8('z')) || (b >= UInt8('A') && b <= UInt8('Z'))
            lb = (b >= UInt8('A') && b <= UInt8('Z')) ? (b + UInt8(32)) : b
            wlen += 1
            word[wlen] = lb
        elseif wlen > 0
            key = String(view(word, 1:wlen))
            counts[key] = get(counts, key, Int64(0)) + Int64(1)
            total_words += Int64(1)
            wlen = 0
        end
    end
    if wlen > 0
        key = String(view(word, 1:wlen))
        counts[key] = get(counts, key, Int64(0)) + Int64(1)
        total_words += Int64(1)
    end

    items = collect(counts)
    sort!(items; by = p -> (-p.second, p.first))

    io = IOBuffer()
    println(io, "words=", total_words, " unique=", length(items))
    top = min(10, length(items))
    for i in 1:top
        println(io, i, ":", items[i].first, "=", items[i].second)
    end
    return String(take!(io))
end

function main()
    n = length(ARGS) >= 1 ? parse(Int, ARGS[1]) : 500000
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
