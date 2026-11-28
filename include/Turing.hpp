#pragma once
#include <cstdint>
#include <vector>
class Turing {
  private:
    int width_, height_;
    std::vector<float> u_, v_;
    std::vector<float> uNext_, vNext_;
    float Du_ = 1.0f, Dv_ = 0.5f;
    float F_ = 0.0367f, k_ = 0.0635f;
    float dt_ = 1.0f;

  public:
    Turing(int width, int height);
    void step();
    void reset();
    void setParams(float newF, float newK);
    void addChemicals(int gridX, int gridY, int r);
    const std::vector<float> &getV() const;
    int getWidth() const;
    int getHeight() const;
    void seedSpirals();
    void seedCenterCluster(std::uint32_t seed = 42);
};
