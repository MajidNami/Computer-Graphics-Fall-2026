#include "Materials.h"

#include <citylab/OpenGL.h>

namespace team12 {

ScopedMaterial::ScopedMaterial(const Material& material, glm::vec3 emissionScale) {
    glPushAttrib(GL_LIGHTING_BIT);
    const auto glow = material.emission * emissionScale;
    const GLfloat specular[]{material.specular, material.specular, material.specular, 1.0f};
    const GLfloat emission[]{glow.r, glow.g, glow.b, 1.0f};
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, specular);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, material.shininess);
    glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, emission);
}

ScopedMaterial::~ScopedMaterial() { glPopAttrib(); }

}  // namespace team12
