#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <vector>

using clk = std::chrono::steady_clock;

int main(int argc, char** argv) {
    size_t N = (argc > 1) ? strtoul(argv[1], nullptr, 10) : 8192;

    std::vector<int32_t> a(N * N);

    for (size_t k = 0; k < N * N; k++) {
        a[k] = (int32_t)((k * 2654435761u) >> 20) % 1000;
    }

    const int REPS = 3;
    double tr = 0, tc = 0;
    long long sr = 0, sc = 0;

    for (int r = 0; r < REPS; r++) {
        long long sum = 0;

        auto t0 = clk::now();

        for (size_t i = 0; i < N; i++) {
            for (size_t j = 0; j < N; j++) {
                sum += a[i * N + j];
            }
        }

        double t = std::chrono::duration<double, std::milli>(
            clk::now() - t0
        ).count();

        tr += t;
        sr = sum;

        printf(
            "по строкам  #%d: сумма=%lld  время=%.2f мс\n",
            r + 1, sum, t
        );

        sum = 0;
        t0 = clk::now();

        for (size_t j = 0; j < N; j++) {
            for (size_t i = 0; i < N; i++) {
                sum += a[i * N + j];
            }
        }

        t = std::chrono::duration<double, std::milli>(
            clk::now() - t0
        ).count();

        tc += t;
        sc = sum;

        printf(
            "по столбцам #%d: сумма=%lld  время=%.2f мс\n",
            r + 1, sum, t
        );
    }

    tr /= REPS;
    tc /= REPS;

    printf("\nСуммы %s\n", sr == sc ? "совпали" : "НЕ СОВПАЛИ!");

    printf(
        "Среднее по строкам : %.2f мс\n"
        "Среднее по столбцам: %.2f мс\n"
        "Во сколько раз медленнее: %.2f\n",
        tr, tc, tc / tr
    );

    return 0;
}
