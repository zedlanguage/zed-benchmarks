// nbody - CLBG IEEE-754 fp64 5-body solar system orbital simulation (C++).
// Usage: nbody [N] (default N = 5000000)

#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace {

constexpr double kPi = 3.141592653589793;
constexpr double kSolarMass = 4.0 * kPi * kPi;
constexpr double kDaysPerYear = 365.24;
constexpr int kBodies = 5;

struct Body {
    double x, y, z;
    double vx, vy, vz;
    double mass;
};

std::array<Body, kBodies> init_bodies() {
    return {{
        {0.0, 0.0, 0.0, 0.0, 0.0, 0.0, kSolarMass},
        {
            4.84143144246472090e+00, -1.16032004402742839e+00, -1.03622044471123109e-01,
            1.66007664274403694e-03 * kDaysPerYear, 7.69901118419740425e-03 * kDaysPerYear,
            -6.90460016972063023e-05 * kDaysPerYear, 9.54791938424326609e-04 * kSolarMass,
        },
        {
            8.34336671824457987e+00, 4.12479856412430479e+00, -4.03523417114321381e-01,
            -2.76742510726862411e-03 * kDaysPerYear, 4.99852801234917238e-03 * kDaysPerYear,
            2.30417297573763929e-05 * kDaysPerYear, 2.85885980666130812e-04 * kSolarMass,
        },
        {
            1.28943695621391310e+01, -1.51111514016986312e+01, -2.23307578892655734e-01,
            2.96460137564761618e-03 * kDaysPerYear, 2.37847173959480950e-03 * kDaysPerYear,
            -2.96589568540237556e-05 * kDaysPerYear, 4.36624404335156298e-05 * kSolarMass,
        },
        {
            1.53796971148509165e+01, -2.59193146099879641e+01, 1.79258772950371181e-01,
            2.68067772490389322e-03 * kDaysPerYear, 1.62824170038242295e-03 * kDaysPerYear,
            -9.51592254519715870e-05 * kDaysPerYear, 5.15138902046611451e-05 * kSolarMass,
        },
    }};
}

void offset_momentum(std::array<Body, kBodies>& b) {
    double px = 0.0, py = 0.0, pz = 0.0;
    for (const auto& body : b) {
        px += body.vx * body.mass;
        py += body.vy * body.mass;
        pz += body.vz * body.mass;
    }
    b[0].vx = -px / kSolarMass;
    b[0].vy = -py / kSolarMass;
    b[0].vz = -pz / kSolarMass;
}

double energy(const std::array<Body, kBodies>& b) {
    double e = 0.0;
    for (int i = 0; i < kBodies; ++i) {
        e += 0.5 * b[i].mass * (b[i].vx * b[i].vx + b[i].vy * b[i].vy + b[i].vz * b[i].vz);
        for (int j = i + 1; j < kBodies; ++j) {
            const double dx = b[i].x - b[j].x;
            const double dy = b[i].y - b[j].y;
            const double dz = b[i].z - b[j].z;
            const double dist = std::sqrt(dx * dx + dy * dy + dz * dz);
            e -= (b[i].mass * b[j].mass) / dist;
        }
    }
    return e;
}

void advance(std::array<Body, kBodies>& b, double dt) {
    for (int i = 0; i < kBodies; ++i) {
        for (int j = i + 1; j < kBodies; ++j) {
            const double dx = b[i].x - b[j].x;
            const double dy = b[i].y - b[j].y;
            const double dz = b[i].z - b[j].z;
            const double d2 = dx * dx + dy * dy + dz * dz;
            const double mag = dt / (d2 * std::sqrt(d2));
            b[i].vx -= dx * b[j].mass * mag;
            b[i].vy -= dy * b[j].mass * mag;
            b[i].vz -= dz * b[j].mass * mag;
            b[j].vx += dx * b[i].mass * mag;
            b[j].vy += dy * b[i].mass * mag;
            b[j].vz += dz * b[i].mass * mag;
        }
    }
    for (auto& body : b) {
        body.x += dt * body.vx;
        body.y += dt * body.vy;
        body.z += dt * body.vz;
    }
}

}  // namespace

int main(int argc, char** argv) {
    const long long n = (argc > 1) ? std::atoll(argv[1]) : 5000000LL;
    auto bodies = init_bodies();
    offset_momentum(bodies);
    std::printf("%.9f\n", energy(bodies));
    for (long long step = 0; step < n; ++step) {
        advance(bodies, 0.01);
    }
    std::printf("%.9f\n", energy(bodies));
    return 0;
}
