#pragma once

#include <glm/glm.hpp>

namespace team12 {

struct Material {
    float specular;
    float shininess;
    glm::vec3 emission{};
};

inline constexpr Material matte{0.0f, 0.0f};
inline constexpr Material semiGloss{0.35f, 12.0f};
inline constexpr Material polished{0.85f, 80.0f};
inline constexpr Material emissive{0.0f, 0.0f, {1.0f, 1.0f, 1.0f}};

class ScopedMaterial {
public:
    explicit ScopedMaterial(const Material& material, glm::vec3 emissionScale = glm::vec3{1.0f});
    ~ScopedMaterial();
    ScopedMaterial(const ScopedMaterial&) = delete;
    ScopedMaterial& operator=(const ScopedMaterial&) = delete;
};

}  // namespace team12
