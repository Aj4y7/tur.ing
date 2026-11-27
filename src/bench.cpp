#include "Turing.hpp"
#include <chrono>
#include <iostream>
#include <omp.h>
#include <ratio>

void runBench(int size, int warmupSteps, int benchSteps) {
    Turing sim(size, size);
    for (int i = 0; i < warmupSteps; ++i) {
        sim.step();
    }

    auto start = std::chrono::steady_clock::now();
    for (int i = 0; i < benchSteps; ++i) {
        sim.step();
    }
    auto end = std::chrono::steady_clock::now();

    volatile float sink = sim.getV()[0];
    (void)sink;

    double totalMs = std::chrono::duration<double, std::milli>(end - start).count();
    double msStep = totalMs / (double)benchSteps;
    double mCellsS = ((size * size) / (double)1e6) / (msStep / (double)1000);

    std::cout << "Threads: " << omp_get_max_threads() << " | Size: " << size << " | ms/step: " << msStep
              << " | MCells/s: " << mCellsS << "\n";
}

int main() {
    runBench(400, 100, 1000);
    runBench(800, 50, 500);
    runBench(1024, 50, 500);

    return 0;
}
