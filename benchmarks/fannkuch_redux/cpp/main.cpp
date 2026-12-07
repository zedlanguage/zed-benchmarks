// fannkuch_redux - CLBG permutation reversal combinatorics benchmark (C++).
// Usage: fannkuch_redux [N] (default N = 11)

#include <array>
#include <cstdio>
#include <cstdlib>
#include <utility>

namespace {

std::pair<int, int> fannkuch(int n) {
    std::array<int, 32> perm{};
    std::array<int, 32> perm1{};
    std::array<int, 32> count{};

    for (int i = 0; i < n; ++i) {
        perm1[i] = i;
    }

    int max_flips = 0;
    int checksum = 0;
    int perm_count = 0;
    int r = n;

    for (;;) {
        while (r != 1) {
            count[r - 1] = r;
            --r;
        }
        for (int i = 0; i < n; ++i) {
            perm[i] = perm1[i];
        }
        int flips = 0;
        int k = 0;
        while ((k = perm[0]) != 0) {
            const int k2 = (k + 1) >> 1;
            for (int i = 0; i < k2; ++i) {
                std::swap(perm[i], perm[k - i]);
            }
            ++flips;
        }
        if (flips > max_flips) {
            max_flips = flips;
        }
        checksum += (perm_count & 1) == 0 ? flips : -flips;

        for (;;) {
            if (r == n) {
                return {checksum, max_flips};
            }
            const int perm0 = perm1[0];
            for (int i = 0; i < r; ++i) {
                perm1[i] = perm1[i + 1];
            }
            perm1[r] = perm0;
            count[r] -= 1;
            if (count[r] > 0) {
                break;
            }
            ++r;
        }
        ++perm_count;
    }
}

}  // namespace

int main(int argc, char** argv) {
    const int n = (argc > 1) ? std::atoi(argv[1]) : 11;
    if (n < 2 || n > 20) {
        return 1;
    }
    const auto [checksum, max_flips] = fannkuch(n);
    std::printf("%d\nPfannkuchen(%d) = %d\n", checksum, n, max_flips);
    return 0;
}
