// spectral_norm - CLBG eigenvalue spectral-norm benchmark (C++).
// Usage: spectral_norm [N] (default N = 2000)

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>

namespace {

inline double eval_a(int i, int j) {
    const int ij = i + j;
    return 1.0 / static_cast<double>((ij * (ij + 1)) / 2 + i + 1);
}

void eval_a_times_u(const std::vector<double>& u, std::vector<double>& au) {
    const int n = static_cast<int>(u.size());
    for (int i = 0; i < n; ++i) {
        double sum = 0.0;
        for (int j = 0; j < n; ++j) {
            sum += eval_a(i, j) * u[j];
        }
        au[i] = sum;
    }
}

void eval_at_times_u(const std::vector<double>& u, std::vector<double>& atu) {
    const int n = static_cast<int>(u.size());
    for (int i = 0; i < n; ++i) {
        double sum = 0.0;
        for (int j = 0; j < n; ++j) {
            sum += eval_a(j, i) * u[j];
        }
        atu[i] = sum;
    }
}

void eval_ata_times_u(
    const std::vector<double>& u,
    std::vector<double>& atau,
    std::vector<double>& tmp
) {
    eval_a_times_u(u, tmp);
    eval_at_times_u(tmp, atau);
}

}  // namespace

int main(int argc, char** argv) {
    const int n = (argc > 1) ? std::atoi(argv[1]) : 2000;
    std::vector<double> u(static_cast<size_t>(n), 1.0);
    std::vector<double> v(static_cast<size_t>(n), 0.0);
    std::vector<double> tmp(static_cast<size_t>(n), 0.0);
    for (int iter = 0; iter < 10; ++iter) {
        eval_ata_times_u(u, v, tmp);
        eval_ata_times_u(v, u, tmp);
    }
    double vbv = 0.0, vv = 0.0;
    for (int i = 0; i < n; ++i) {
        vbv += u[i] * v[i];
        vv += v[i] * v[i];
    }
    std::printf("%.9f\n", std::sqrt(vbv / vv));
    return 0;
}
