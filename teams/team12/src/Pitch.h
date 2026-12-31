#pragma once

#include "Geometry.h"

namespace team12 {

inline constexpr float goalPostWidth = 0.12f;
inline constexpr float pitchLineWidth = 0.13f;
inline constexpr float pitchMarkingY = 0.035f;

struct PitchScene {
    StripMesh grass[2]{StripMesh{StripTopology::Quads},StripMesh{StripTopology::Quads}};
    StripMesh runoff{StripTopology::Quads};
    StripMesh goalWear{StripTopology::Quads};
    Mesh markings;
    std::vector<glm::vec3> netLines;
    std::vector<glm::vec3> rearNetLines;
    std::vector<glm::vec3> responsiveRearNetLines;
    float halfLength;
    float goalWidth;
    float goalHeight;
    float rearDepth;
};

PitchScene makePitch(const StadiumLayout& layout);
glm::vec3 pitchPointInStadium(const StadiumLayout& layout, glm::vec3 point);
void applyPitchTransform(const StadiumLayout& layout);
void drawPitch(const StadiumLayout& layout, const PitchScene& scene, GLuint turf, GLuint cushions);
void drawResponsiveGoalNet(const PitchScene& scene, float side, float deflection);

}  // namespace team12
