#pragma once

#include <citylab/CityLab.h>

namespace team16::palette {

struct Color { float r, g, b; };

inline constexpr Color forest{0.156863f, 0.305882f, 0.270588f};
inline constexpr Color ivory{0.909804f, 0.874510f, 0.811765f};
inline constexpr Color charcoal{0.203922f, 0.239216f, 0.250980f};
inline constexpr Color glass{0.560784f, 0.725490f, 0.749020f};
inline constexpr Color orange{0.831373f, 0.419608f, 0.235294f};
inline constexpr Color steel{0.349020f, 0.400000f, 0.415686f};
inline constexpr Color terracotta{0.721569f, 0.435294f, 0.321569f};
inline constexpr Color sage{0.568627f, 0.658824f, 0.541176f};
inline constexpr Color ochre{0.772549f, 0.603922f, 0.337255f};
inline constexpr Color stone{0.725490f, 0.698039f, 0.647059f};
inline constexpr Color moss{0.505882f, 0.576471f, 0.419608f};
inline constexpr Color wood{0.709804f, 0.541176f, 0.376471f};
inline constexpr Color darkGreen{0.211765f, 0.345098f, 0.278431f};
inline constexpr Color lightStone{0.827451f, 0.800000f, 0.745098f};
inline constexpr Color cream{0.941176f, 0.905882f, 0.843137f};

inline void apply(Color color) {
    glColor3f(color.r, color.g, color.b);
}

inline void apply(Color color, float alpha) {
    glColor4f(color.r, color.g, color.b, alpha);
}

} // namespace team16::palette
