#include "Turing.hpp"
#include <algorithm>
#include <random>
#include <utility>

Turing::Turing(int width, int height)
    : width_(width), height_(height), u_(height * width, 1.0f), v_(height * width, 0.0f), uNext_(height * width, 1.0f),
      vNext_(height * width, 0.0f) {
    reset();
}

void Turing::step() {
#pragma omp parallel for schedule(static)
    for (int y = 0; y < height_; ++y) {
        int ym = (y == 0) ? height_ - 1 : y - 1;
        int yp = (y == height_ - 1) ? 0 : y + 1;

        int row = y * width_;
        int rowM = ym * width_;
        int rowP = yp * width_;

        for (int x = 0; x < width_; ++x) {
            int xm = (x == 0) ? width_ - 1 : x - 1;
            int xp = (x == width_ - 1) ? 0 : x + 1;

            int idx = row + x;
            float u = u_[idx], v = v_[idx];

            // 9 point laplacian
            float lapU = -u + 0.20f * (u_[rowM + x] + u_[rowP + x] + u_[row + xm] + u_[row + xp]) +
                         0.05f * (u_[rowM + xm] + u_[rowP + xp] + u_[rowM + xp] + u_[rowP + xm]);
            float lapV = -v + 0.20f * (v_[rowM + x] + v_[rowP + x] + v_[row + xm] + v_[row + xp]) +
                         0.05f * (v_[rowM + xm] + v_[rowP + xp] + v_[rowM + xp] + v_[rowP + xm]);

            float uvv = u * v * v;
            uNext_[idx] = u + (Du_ * lapU - uvv + F_ * (1.0f - u)) * dt_;
            vNext_[idx] = v + (Dv_ * lapV + uvv - v * (k_ + F_)) * dt_;
        }
    }

    std::swap(u_, uNext_);
    std::swap(v_, vNext_);
}

void Turing::reset() {
    std::fill(u_.begin(), u_.end(), 1.0f);
    std::fill(v_.begin(), v_.end(), 0.0f);

    addChemicals(width_ / 2, height_ / 2, 10);
}

void Turing::setParams(float newF, float newK) {
    F_ = newF;
    k_ = newK;
}

void Turing::addChemicals(int gridX, int gridY, int r) {
    for (int dy = -r; dy <= r; ++dy) {
        for (int dx = -r; dx <= r; ++dx) {
            if (dx * dx + dy * dy <= r * r) {
                int nx = gridX + dx;
                int ny = gridY + dy;
                if (nx >= 0 && nx < width_ && ny >= 0 && ny < height_) {
                    v_[ny * width_ + nx] = 0.25f;
                    u_[ny * width_ + nx] = 0.50f;
                }
            }
        }
    }
}

const std::vector<float> &Turing::getV() const {
    return v_;
}

int Turing::getWidth() const {
    return width_;
}

int Turing::getHeight() const {
    return height_;
}
void Turing::seedSpirals() {
    reset();
    int cx = width_ / 2;
    int cy = height_ / 2;

    for (int y = cy - 40; y <= cy + 40; ++y) {
        for (int x = cx - 10; x < cx; ++x) {
            u_[y * width_ + x] = 0.0f;
            v_[y * width_ + x] = 0.0f;
        }
        for (int x = cx; x < cx + 6; ++x) {
            u_[y * width_ + x] = 0.5f;
            v_[y * width_ + x] = 0.25f;
        }
    }
}

void Turing::seedCenterCluster(std::uint32_t seed) {
    std::fill(u_.begin(), u_.end(), 1.0f);
    std::fill(v_.begin(), v_.end(), 0.0f);

    std::mt19937 rng(seed);
    std::uniform_real_distribution<float> jitter(-0.015f, 0.015f);

    const int cx0 = width_ / 2;
    const int cy0 = height_ / 2;

    // 5-point symmetric quincunx: center + 4 mirrored satellites
    constexpr int d = 22;
    constexpr int offsets[5][3] = {
        {0, 0, 8},    // center disc (radius 8)
        {-d, -d, 10}, // top-left
        {d, -d, 10},  // top-right
        {-d, d, 10},  // bottom-left
        {d, d, 10}    // bottom-right
    };

    for (const auto &[ox, oy, r] : offsets) {
        const int cx = cx0 + ox;
        const int cy = cy0 + oy;

        for (int dy = -r; dy <= r; ++dy) {
            for (int dx = -r; dx <= r; ++dx) {
                if (dx * dx + dy * dy <= r * r) {
                    const int idx = (cy + dy) * width_ + (cx + dx);
                    u_[idx] = 0.50f + jitter(rng);
                    v_[idx] = 0.25f + jitter(rng);
                }
            }
        }
    }
}
