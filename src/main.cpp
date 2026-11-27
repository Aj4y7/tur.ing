#include "LUT/Inferno.hpp"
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
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

struct Preset {
    std::string_view name;
    float f;
    float k;
};

constexpr std::array presets = {Preset{"Mitosis", 0.0367f, 0.0635f}, Preset{"Coral", 0.0545f, 0.0620f},
    Preset{"Waves", 0.0140f, 0.0470f}, Preset{"Maze", 0.0290f, 0.0570f}, Preset{"Holes", 0.0390f, 0.0580f}};

int main() {
    constexpr int height = 400;
    constexpr int width = 400;

    sf::RenderWindow window(sf::VideoMode({800, 800}), "tur.ing", sf::Style::Titlebar | sf::Style::Close);
    window.setFramerateLimit(60);
    std::vector<std::uint8_t> pixels(width * height * 4, 255);

    sf::Texture texture(sf::Vector2u(width, height));
    texture.setSmooth(false);
    sf::Sprite sprite(texture);
    sprite.setScale({2.f, 2.f});

    sf::Clock clock;
    sf::Clock fpsClock;
    sf::Time accumulator = sf::Time::Zero;
    const sf::Time timePerStep = sf::milliseconds(2);
    constexpr int maxSteps = 16;
    int frameCount = 0;
    float lastStepMs = 0.f;

    Turing turing(width, height);

    while (window.isOpen()) {
        int steps = 0;
        sf::Time frameTime = clock.restart();

        if (frameTime > sf::milliseconds(250)) {
            frameTime = sf::milliseconds(250);
        }

        accumulator += frameTime;

        while (accumulator >= timePerStep && steps < maxSteps) {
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
                if (keyPressed->code == sf::Keyboard::Key::R) {
                    turing.reset();
                } else if (keyPressed->code == sf::Keyboard::Key::Num1) {
                    turing.setParams(presets[0].f, presets[0].k);
                } else if (keyPressed->code == sf::Keyboard::Key::Num2) {
                    turing.setParams(presets[1].f, presets[1].k);
                } else if (keyPressed->code == sf::Keyboard::Key::Num3) {
                    turing.seedSpirals();
                    turing.setParams(presets[2].f, presets[2].k);
                } else if (keyPressed->code == sf::Keyboard::Key::Num4) {
                    turing.setParams(presets[3].f, presets[3].k);
                } else if (keyPressed->code == sf::Keyboard::Key::Num5) {
                    turing.setParams(presets[4].f, presets[4].k);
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

        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                int cellIdx = y * width + x;
                float chem = std::clamp(v[cellIdx] * 2.4f, 0.0f, 1.0f);

                int pixelIdx = cellIdx * 4;

                std::uint8_t shade = static_cast<uint8_t>(chem * 255.0f);
                pixels[pixelIdx + 0] = INFERNO_LUT[shade].r;
                pixels[pixelIdx + 1] = INFERNO_LUT[shade].g;
                pixels[pixelIdx + 2] = INFERNO_LUT[shade].b;
                pixels[pixelIdx + 3] = 255;
            }
        }

        texture.update(pixels.data());
        window.clear(sf::Color::White);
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
