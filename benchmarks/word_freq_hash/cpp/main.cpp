// word_freq_hash - Deterministic synthetic corpus hashing, lowercasing, and top-K sort (C++).
// Usage: word_freq_hash [N] (default N = 500000)

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace {

std::int64_t next_rng(std::int64_t& state) {
    state = (state * INT64_C(1103515245) + INT64_C(12345)) & INT64_C(0x7FFFFFFF);
    return state;
}

std::string generate_corpus(std::size_t n_words) {
    static constexpr char kDelims[8] = {',', '.', ';', ':', '!', '?', '\n', ' '};
    std::string buf;
    buf.reserve(n_words * 10);
    std::int64_t rng = 123456789;

    for (std::size_t i = 0; i < n_words; ++i) {
        const std::int64_t r1 = next_rng(rng) % 100;
        std::int64_t w = 0;
        if (r1 < 50) {
            w = next_rng(rng) % 32;
        } else if (r1 < 85) {
            w = 32 + (next_rng(rng) % 256);
        } else {
            w = 288 + (next_rng(rng) % 3808);
        }
        const int wlen = 4 + static_cast<int>(w % 6);
        const std::int64_t c1 = next_rng(rng);
        const std::int64_t c2 = next_rng(rng);
        const std::int64_t d = next_rng(rng);
        const bool cap_first = (c1 & 3) == 0;
        const bool cap_all = (c2 & 7) == 0;

        std::int64_t wh = w + 1;
        for (int k = 0; k < wlen; ++k) {
            wh = next_rng(wh);
            char ch = static_cast<char>('a' + ((wh >> 16) % 26));
            if (cap_all || (cap_first && k == 0)) {
                ch = static_cast<char>(ch - 32);
            }
            buf.push_back(ch);
        }
        const char sep = kDelims[d & 7];
        buf.push_back(sep);
        if (sep != ' ' && sep != '\n') {
            buf.push_back(' ');
        }
    }
    return buf;
}

}  // namespace

int main(int argc, char** argv) {
    const std::size_t n_words = (argc > 1) ? std::strtoull(argv[1], nullptr, 10) : 500000;
    const std::string buf = generate_corpus(n_words);

    std::unordered_map<std::string, std::int64_t> counts;
    counts.reserve(8192);

    std::int64_t total_words = 0;
    std::string word;
    word.reserve(16);

    for (unsigned char b : buf) {
        if ((b >= 'a' && b <= 'z') || (b >= 'A' && b <= 'Z')) {
            if (b >= 'A' && b <= 'Z') {
                b = static_cast<unsigned char>(b + 32);
            }
            word.push_back(static_cast<char>(b));
        } else if (!word.empty()) {
            counts[word] += 1;
            total_words += 1;
            word.clear();
        }
    }
    if (!word.empty()) {
        counts[word] += 1;
        total_words += 1;
    }

    std::vector<std::pair<std::string, std::int64_t>> items;
    items.reserve(counts.size());
    for (const auto& kv : counts) {
        items.emplace_back(kv.first, kv.second);
    }
    std::sort(items.begin(), items.end(), [](const auto& a, const auto& b) {
        if (a.second != b.second) {
            return a.second > b.second;
        }
        return a.first < b.first;
    });

    std::printf("words=%lld unique=%zu\n", static_cast<long long>(total_words), items.size());
    const std::size_t top = std::min<std::size_t>(10, items.size());
    for (std::size_t i = 0; i < top; ++i) {
        std::printf(
            "%zu:%s=%lld\n",
            i + 1,
            items[i].first.c_str(),
            static_cast<long long>(items[i].second)
        );
    }
    return 0;
}
