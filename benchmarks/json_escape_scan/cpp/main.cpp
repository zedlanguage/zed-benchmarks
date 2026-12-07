// json_escape_scan - Deterministic JSON record scan, byte-class switch/LUT dispatch,
// escape length estimation, and signed integer field aggregation (C++).
// Usage: json_escape_scan [N] (default N = 1000000)

#include <cinttypes>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

namespace {

constexpr int kPoolSize = 2048;
constexpr std::uint64_t kMask56 = UINT64_C(0x00FFFFFFFFFFFFFF);

std::int64_t next_rng(std::int64_t& state) {
    state = (state * INT64_C(1103515245) + INT64_C(12345)) & INT64_C(0x7FFFFFFF);
    return state;
}

inline int classify_byte(std::uint8_t b) {
    switch (b) {
        case '"':
            return 1;
        case '\\':
            return 2;
        case 0x08:
        case 0x09:
        case 0x0A:
        case 0x0C:
        case 0x0D:
            return 3;
        case '{':
        case '}':
        case '[':
        case ']':
        case ':':
        case ',':
            return 5;
        case ' ':
            return 6;
        case '-':
            return 8;
        case '_':
            return 9;
        default:
            if (b < 0x20) return 4;
            if (b >= '0' && b <= '9') return 7;
            if ((b >= 'A' && b <= 'Z') || (b >= 'a' && b <= 'z')) return 9;
            if (b >= 0x80) return 10;
            return 11;
    }
}

std::vector<std::vector<std::uint8_t>> build_pool() {
    static constexpr std::uint8_t kEscChars[8] = {'"', '\\', 'n', 't', 'r', 'b', 'f', '/'};
    static constexpr std::uint8_t kPunctChars[8] = {'{', '}', '[', ']', ':', ',', ' ', '-'};
    std::vector<std::vector<std::uint8_t>> pool;
    pool.reserve(kPoolSize);
    std::int64_t rng = 987654321;

    for (int r = 0; r < kPoolSize; ++r) {
        const std::int64_t id_val = next_rng(rng) % 100000;
        const std::int64_t score_val = (next_rng(rng) % 2001) - 1000;
        const int msg_len = 8 + static_cast<int>(next_rng(rng) % 24);
        std::string head =
            "{\"id\":" + std::to_string(id_val) + ",\"v\":" + std::to_string(score_val) + ",\"m\":\"";
        std::vector<std::uint8_t> rec(head.begin(), head.end());
        rec.reserve(head.size() + static_cast<std::size_t>(msg_len) * 2 + 4);

        for (int j = 0; j < msg_len; ++j) {
            const std::int64_t t = next_rng(rng) % 100;
            if (t < 6) {
                rec.push_back('\\');
                rec.push_back(kEscChars[next_rng(rng) & 7]);
            } else if (t < 11) {
                rec.push_back(static_cast<std::uint8_t>(next_rng(rng) & 0x1F));
            } else if (t < 16) {
                rec.push_back(0xC3);
                rec.push_back(static_cast<std::uint8_t>(0x80 + (next_rng(rng) & 0x3F)));
            } else if (t < 24) {
                rec.push_back(kPunctChars[next_rng(rng) & 7]);
            } else if (t < 42) {
                rec.push_back(static_cast<std::uint8_t>('0' + (next_rng(rng) % 10)));
            } else {
                const std::int64_t c = next_rng(rng) % 52;
                rec.push_back(static_cast<std::uint8_t>(c < 26 ? ('a' + c) : ('A' + (c - 26))));
            }
        }
        rec.push_back('"');
        rec.push_back('}');
        pool.push_back(std::move(rec));
    }
    return pool;
}

}  // namespace

int main(int argc, char** argv) {
    const std::int64_t n = (argc > 1) ? std::atoll(argv[1]) : 1000000LL;
    const auto pool = build_pool();

    std::int64_t esc_needed = 0;
    std::int64_t esc_seqs = 0;
    std::int64_t tokens = 0;
    std::int64_t out_bytes = 0;
    std::int64_t val_sum = 0;
    std::uint64_t chk = 0;

    for (std::int64_t i = 0; i < n; ++i) {
        const auto& rec = pool[static_cast<std::size_t>(((i * 131) + (i >> 4)) & 2047)];
        bool in_str = false;
        bool escaped = false;
        bool in_num = false;
        bool num_neg = false;
        std::int64_t num_acc = 0;
        std::uint64_t rchk = 0;

        for (std::uint8_t b : rec) {
            const int cls = classify_byte(b);
            rchk = (rchk * 31 + static_cast<std::uint64_t>(cls)) & kMask56;

            if (in_str) {
                if (escaped) {
                    escaped = false;
                    out_bytes += 1;
                } else if (cls == 1) {
                    in_str = false;
                } else if (cls == 2) {
                    escaped = true;
                    esc_seqs += 1;
                    esc_needed += 1;
                    out_bytes += 2;
                } else if (cls == 3) {
                    esc_needed += 1;
                    out_bytes += 2;
                } else if (cls == 4) {
                    esc_needed += 1;
                    out_bytes += 6;
                } else {
                    out_bytes += 1;
                }
            } else {
                if (cls == 7) {
                    if (!in_num) {
                        in_num = true;
                        num_neg = false;
                        num_acc = static_cast<std::int64_t>(b - '0');
                    } else {
                        num_acc = num_acc * 10 + static_cast<std::int64_t>(b - '0');
                    }
                } else if (cls == 8 && !in_num) {
                    in_num = true;
                    num_neg = true;
                    num_acc = 0;
                } else {
                    if (in_num) {
                        val_sum += num_neg ? -num_acc : num_acc;
                        in_num = false;
                    }
                    if (cls == 1) {
                        in_str = true;
                    } else if (cls == 5) {
                        tokens += 1;
                    }
                }
            }
        }
        if (in_num) {
            val_sum += num_neg ? -num_acc : num_acc;
        }
        chk = (chk * 131 + rchk + static_cast<std::uint64_t>(i & 255)) & kMask56;
    }

    std::printf(
        "records=%" PRId64 " esc_needed=%" PRId64 " esc_seqs=%" PRId64
        " tokens=%" PRId64 " out_bytes=%" PRId64 " val_sum=%" PRId64
        " chk=%014" PRIx64 "\n",
        n, esc_needed, esc_seqs, tokens, out_bytes, val_sum, chk
    );
    return 0;
}
