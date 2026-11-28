#include "LUT/Bio.hpp"
#include "Turing.hpp"
#include <SFML/Graphics.hpp>
#include <SFML/System/Clock.hpp>
#include <SFML/System/Time.hpp>
#include <SFML/System/Vector2.hpp>
#include <SFML/Window.hpp>
#include <SFML/Window/Event.hpp>
#include <SFML/Window/Keyboard.hpp>
#include <SFML/Window/Mouse.hpp>
#include <SFML/Window/WindowEnums.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <string>
#include <string_view>
#include <vector>

struct Preset {
    std::string_view name;
    float f;
    float k;
};

constexpr std::array presets = {Preset{"Mitosis", 0.0367f, 0.0632f}, Preset{"Coral", 0.0545f, 0.0620f},
    Preset{"Waves", 0.0250f, 0.0520f}, Preset{"Maze", 0.0290f, 0.0570f}, Preset{"Holes", 0.0390f, 0.0580f}};

int main() {
    constexpr int height = 640;
    constexpr int width = 640;

    sf::RenderWindow window(sf::VideoMode({640, 640}), "tur.ing", sf::Style::Default);
    window.setFramerateLimit(60);
    std::vector<std::uint8_t> pixels(width * height * 4, 255);

    sf::Texture texture(sf::Vector2u(width, height));
    texture.setSmooth(false);
    sf::Sprite sprite(texture);
    sprite.setScale({1.f, 1.f});

    sf::Clock clock;
    sf::Clock fpsClock;
    sf::Time accumulator = sf::Time::Zero;
    const sf::Time timePerStep = sf::microseconds(650);
    constexpr int maxSteps = 28;
    int frameCount = 0;
    float lastStepMs = 0.f;

    Turing turing(width, height);
    turing.setParams(presets[3].f, presets[3].k);
    turing.seedCenterCluster();

    bool demoMode = false;
    int demoStep = 0;

    while (window.isOpen()) {
        int steps = 0;
        sf::Time frameTime = clock.restart();

        if (frameTime > sf::milliseconds(250)) {
            frameTime = sf::milliseconds(250);
        }

        accumulator += frameTime;

        while (accumulator >= timePerStep && steps < maxSteps) {
            if (demoMode) {
                if (demoStep == 0) {
                    turing.setParams(0.0290f, 0.0570f); // maze
                    std::cout << "[Demo] Act 1: Maze\n";
                } else if (demoStep == 7000) {
                    turing.setParams(0.0180f, 0.0510f); // spirals
                    std::cout << "[Demo] Act 2: Spirals\n";
                }
                ++demoStep;
            }
            sf::Clock stepClock;
            turing.step();
            lastStepMs = stepClock.restart().asMicroseconds() / 1000.f;
            accumulator -= timePerStep;
            ++steps;
        }

        if (steps == maxSteps && accumulator >= timePerStep) {
            accumulator = sf::Time::Zero;
        }

        while (const std::optional event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                window.close();
            } else if (const auto *keyPressed = event->getIf<sf::Event::KeyPressed>()) {
                if (keyPressed->code == sf::Keyboard::Key::Escape) {
                    window.close();
                } else if (keyPressed->code == sf::Keyboard::Key::D) {
                    demoMode = true;
                    demoStep = 0;
                    window.setMouseCursorVisible(false);
                    turing.setParams(0.0290f, 0.0570f);
                    turing.seedCenterCluster();
                } else if (keyPressed->code == sf::Keyboard::Key::R) {
                    demoMode = false;
                    window.setMouseCursorVisible(true);
                    turing.reset();
                } else if (keyPressed->code == sf::Keyboard::Key::Num1) {
                    demoMode = false;
                    window.setMouseCursorVisible(true);
                    turing.setParams(presets[0].f, presets[0].k);
                    turing.seedCenterCluster();
                } else if (keyPressed->code == sf::Keyboard::Key::Num2) {
                    demoMode = false;
                    window.setMouseCursorVisible(true);
                    turing.setParams(presets[1].f, presets[1].k);
                    turing.seedCenterCluster();
                } else if (keyPressed->code == sf::Keyboard::Key::Num3) {
                    demoMode = false;
                    window.setMouseCursorVisible(true);
                    turing.setParams(presets[2].f, presets[2].k);
                    turing.seedCenterCluster();
                } else if (keyPressed->code == sf::Keyboard::Key::Num4) {
                    demoMode = false;
                    window.setMouseCursorVisible(true);
                    turing.setParams(presets[3].f, presets[3].k);
                    turing.seedCenterCluster();
                } else if (keyPressed->code == sf::Keyboard::Key::Num5) {
                    demoMode = false;
                    window.setMouseCursorVisible(true);
                    turing.setParams(presets[4].f, presets[4].k);
                    turing.seedCenterCluster();
                }
            }
        }

        if (window.hasFocus() && sf::Mouse::isButtonPressed(sf::Mouse::Button::Left)) {
            sf::Vector2i mousePos = sf::Mouse::getPosition(window);

            if (mousePos.x >= 0 && mousePos.y >= 0) {
                int gridX = (mousePos.x * width) / static_cast<int>(window.getSize().x);
                int gridY = (mousePos.y * height) / static_cast<int>(window.getSize().y);
                turing.addChemicals(gridX, gridY, 5);
            }
        }

        const auto &v = turing.getV();

#pragma omp parallel for schedule(static)
        for (int y = 0; y < height; ++y) {
            const int yU = (y == 0) ? height - 1 : y - 1;
            const int yD = (y == height - 1) ? 0 : y + 1;
            const float ny = (y - height * 0.5f) / (height * 0.5f);

            for (int x = 0; x < width; ++x) {
                const int xL = (x == 0) ? width - 1 : x - 1;
                const int xR = (x == width - 1) ? 0 : x + 1;
                const int cIdx = y * width + x;

                const float body = std::clamp((v[cIdx] - 0.03f) / 0.32f, 0.0f, 1.0f);

                const float dx = v[y * width + xR] - v[y * width + xL];
                const float dy = v[yD * width + x] - v[yU * width + x];
                float edge = std::clamp(std::sqrt(dx * dx + dy * dy) * 4.5f, 0.0f, 1.0f);
                edge = edge * edge * (3.0f - 2.0f * edge);

                const float chem = std::clamp(body * 0.52f + edge * 0.68f, 0.0f, 1.0f);
                const auto &c = BIOLUM_LUT[static_cast<std::uint8_t>(chem * 255.0f)];

                const float nx = (x - width * 0.5f) / (width * 0.5f);
                const float vig = std::clamp(1.0f - 0.25f * (nx * nx + ny * ny), 0.50f, 1.0f);

                const int pixelIdx = cIdx * 4;
                pixels[pixelIdx + 0] = static_cast<std::uint8_t>(c.r * vig);
                pixels[pixelIdx + 1] = static_cast<std::uint8_t>(c.g * vig);
                pixels[pixelIdx + 2] = static_cast<std::uint8_t>(c.b * vig);
                pixels[pixelIdx + 3] = 255;
            }
        }

        texture.update(pixels.data());
        window.clear(sf::Color::Black);
        window.draw(sprite);
        window.display();

        frameCount++;
        if (fpsClock.getElapsedTime() >= sf::seconds(1.0f)) {
            float elapsedSec = fpsClock.restart().asSeconds();
            float avgFps = frameCount / elapsedSec;

            window.setTitle(
                "FPS: " + std::to_string(static_cast<int>(avgFps)) + " Step: " + std::to_string(lastStepMs) + " ms");
            frameCount = 0;
        }
    }
}
