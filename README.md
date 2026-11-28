# tur.ing

Real-time 2D Gray-Scott reaction-diffusion solver written in C++17, SFML 3, and OpenMP.

Peaks at ~1.43 billion cell updates/sec on an 8-core Ryzen 7 5800H.

<p align="center">
  <img src="assets/demo.webp" alt="tur.ing demo" width="360" />
</p>

## The Model

Two chemicals $U$ and $V$ diffuse across a 2D grid and react according to:

```math
\begin{aligned}
\frac{\partial U}{\partial t} &= D_u \nabla^2 U - UV^2 + f(1 - U) \\
\frac{\partial V}{\partial t} &= D_v \nabla^2 V + UV^2 - (f + k)V
\end{aligned}
```

With $D_u = 1.0$, $D_v = 0.5$, and $\Delta t = 1.0$, changing just the feed rate ($f$) and kill rate ($k$) shifts the system between branching coral, dividing cells, mazes, and colliding spiral waves.

## Implementation Notes

- **Memory layout:** Four flat 1D `std::vector<float>` ping-pong buffers (`u_`, `v_`, `uNext_`, `vNext_`). Separate read/write buffers (Jacobi iteration) avoid data races under OpenMP, and `std::swap` flips them in $O(1)$ per step.
- **Stencil & parallelism:** 9-point periodic Laplacian (cardinal `0.2`, diagonal `0.05`, center `-1.0`) traversed row-major with `#pragma omp parallel for schedule(static)` on the outer loop.
- **Rendering:** Maps $V$ and its spatial gradient $|\nabla V|$ on a native `640x640` grid (1:1 pixels) through a `constexpr` 256-entry bioluminescent LUT into a preallocated RGBA buffer in parallel, uploaded with one `sf::Texture::update()` call per frame. Zero heap allocations inside the main loop.
- **Loop timing:** Fixed-timestep accumulator decouples physics steps from frame rate, with frame delta clamping to prevent spiral-of-death stalls.

## Controls

| Input             | Action                                                      |
| :---------------- | :---------------------------------------------------------- |
| Left click / drag | Add chemical $V$                                            |
| `1` - `5`         | Switch presets (Mitosis, Coral, Waves/Spirals, Maze, Holes) |
| `D`               | Run demo sequence (Maze → Spirals)                          |
| `R`               | Reset grid                                                  |
| `Esc`             | Quit                                                        |

## Benchmarks

Measured using the standalone headless `bench` target (no SFML/rendering) with `std::chrono::steady_clock`, warmup iterations to initialize the OpenMP thread pool and caches, and a `volatile` sink to prevent dead-code elimination. All values are the **median of 3 runs**.

- **CPU:** AMD Ryzen 7 5800H (8 physical cores / 16 threads, 16 MiB L3 cache)
- **OS / Compiler:** Arch Linux, `g++ (GCC) 16.2.1`
- **Flags:** `-O3 -ffast-math -march=native -fopenmp`
- **Pinning:** `OMP_PROC_BIND=close OMP_PLACES=cores`

| Threads | 400x400 (ms/step) | 400x400 (MCells/s) | 800x800 (ms/step) | 800x800 (MCells/s) | 1024x1024 (ms/step) | 1024x1024 (MCells/s) | Speedup (800x800) |
| :-----: | :---------------: | :----------------: | :---------------: | :----------------: | :-----------------: | :------------------: | :---------------: |
|    1    |       0.579       |       276.3        |       2.322       |       275.6        |        4.435        |        236.4         |       1.00x       |
|    2    |       0.306       |       522.6        |       1.216       |       526.3        |        2.327        |        450.6         |       1.91x       |
|    4    |       0.179       |       895.7        |       0.706       |       907.1        |        1.350        |        776.9         |       3.29x       |
|  **8**  |     **0.114**     |     **1408.9**     |     **0.449**     |     **1426.0**     |      **0.861**      |      **1218.3**      |     **5.17x**     |
|   16    |       0.124       |       1290.1       |       0.498       |       1284.5       |        1.080        |        971.1         |       4.66x       |

A few things that showed up in the numbers:

- **8 physical cores beat 16 threads:** At 16 threads, two OpenMP workers share each physical core. For a dense streaming stencil, they contend for the same L1/L2 cache and FP/load-store pipelines while doubling barrier sync overhead, dropping `1024x1024` throughput by ~20%.
- **The 16 MiB L3 cache wall:** Four `float` arrays take 16 bytes/cell. `400x400` (2.44 MiB) and `800x800` (9.77 MiB) fit comfortably inside L3, so `MCells/s` stays flat. At `1024x1024`, the buffers alone hit 16.00 MiB and spill into main RAM, causing a ~15% throughput drop across every thread count.
- **Why 8 cores scales to 5.17x:** All-core boost clocks on a laptop drop under power limits compared to 1-2 active cores, and on `1024x1024` the solver is already pushing close to dual-channel DDR4 bandwidth (~29 GB/s accounting for x86 write-allocate).

## Build & Run

Requires CMake, a C++17 compiler with OpenMP, and SFML 3.

```bash
git clone https://github.com/Aj4y7/tur.ing.git
cd tur.ing
mkdir build && cd build
cmake ..
make -j
```

Run the interactive simulation (pinned to physical cores for peak throughput):

```bash
OMP_NUM_THREADS=8 OMP_PROC_BIND=close OMP_PLACES=cores ./turing
```

Run the headless benchmark sweep:

```bash
for t in 1 2 4 8 16; do
  OMP_NUM_THREADS=$t OMP_PROC_BIND=close OMP_PLACES=cores ./bench
done
```
