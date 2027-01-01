#pragma once

#include <glm/vec3.hpp>

namespace citylab {
class Context;
struct PlotInfo;
}

namespace team25::steam {

// The compact equipment yard sits behind the central electrical court.
void draw(const citylab::PlotInfo& plot, bool normals);
void drawReceiverShell(const citylab::PlotInfo& plot, bool normals, bool flat);
void drawRotors(const citylab::PlotInfo& plot, float angleDegrees);
void addColliders(citylab::Context& ctx);
glm::vec3 switchgearPosition(const citylab::PlotInfo& plot);
glm::vec3 receiverPosition(const citylab::PlotInfo& plot);

}  // namespace team25::steam
