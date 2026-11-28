#include <array>
#include <cstdint>

struct RGB {
    std::uint8_t r, g, b;
};

constexpr std::array<RGB, 256> makeBiolumLUT() {
    constexpr std::array<RGB, 5> stops = {{
        {6, 10, 18},    // deep obsidian background
        {9, 42, 110},   // soft royal-blue outer halo
        {12, 130, 224}, // electric blue mid-band
        {18, 222, 232}, // bright cyan ridge
        {200, 255, 242} // luminous mint-white core
    }};

    std::array<RGB, 256> lut{};
    for (int i = 0; i < 256; ++i) {
        float t = (i / 255.0f) * 4.0f;
        int seg = static_cast<int>(t);
        if (seg >= 4) {
            lut[i] = stops[4];
            continue;
        }
        float u = t - static_cast<float>(seg);
        lut[i] = {static_cast<std::uint8_t>(stops[seg].r + u * (stops[seg + 1].r - stops[seg].r)),
            static_cast<std::uint8_t>(stops[seg].g + u * (stops[seg + 1].g - stops[seg].g)),
            static_cast<std::uint8_t>(stops[seg].b + u * (stops[seg + 1].b - stops[seg].b))};
    }
    return lut;
}

inline constexpr auto BIOLUM_LUT = makeBiolumLUT();
