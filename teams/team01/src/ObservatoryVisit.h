#pragma once

#include "CampusGeometry.h"
#include "Plot.h"

#include <array>

namespace team01::observatory {

inline constexpr std::array<float, 4> levels{0.10f, 5.80f, 11.50f, PlotLayout::observatoryRoofY};
inline constexpr float innerRadius = PlotLayout::observatoryRadius - .98f;
inline constexpr float exteriorRadius = PlotLayout::observatoryRadius - .25f;
inline constexpr float receptionHalfWidth = 13.f;
inline constexpr float receptionBack = 17.30f;
inline constexpr float receptionFront = 28.45f;
inline constexpr float receptionRoof = 5.36f;
inline constexpr float receptionCrown = 7.72f;
inline constexpr float ticketDeskX = -6.48f;
inline constexpr float ticketDeskZ = 20.72f;
inline constexpr float ticketDeskWidth = 4.4f;
inline constexpr float ticketDeskDepth = 1.36f;
inline constexpr float ticketCustomerZ = ticketDeskZ + ticketDeskDepth / 2 + .50f;
inline constexpr float ticketClerkZ = ticketDeskZ - ticketDeskDepth / 2 - .45f;

inline mesh::ArcWall wallSpan(float from, float to, float inner, float outer,
                              float bottom, float top, int segments) {
    return {outer, inner, mesh::pi - (to - from) * 0.5f, bottom, top,
            segments, (from + to) * 0.5f - mesh::pi};
}

inline constexpr int stairTreads = 15;
// Plot-local waypoints derived from the same extents as the rendered stair.
std::array<glm::vec3, 8> stairWalk(std::size_t level);
glm::vec3 telescopeVisitorSpot();
bool inReception(const glm::vec3& localEye);

void drawReceptionShell();
void drawAccessStructure();
void addAccessColliders(citylab::Context& ctx, const PlotLayout& layout);

class Visit {
public:
    ~Visit();
    void init(citylab::Context& ctx);
    void update(const citylab::Frame& frame, const PlotLayout& layout);
    void draw() const;
    void toggleView();
    void toggleSpectrum();
    void toggleImaging();
    void reset() { selected_ = -1; spectrumOn_ = true; infrared_ = false; elapsed_ = 0.0; }
    bool galleryVisible() const;

private:
    void drawLevel(int level) const;
    void drawRoof() const;
    void drawReception() const;
    void drawImagingDisplay() const;

    std::array<GLuint, 8> exhibitions_{};
    GLuint signage_ = 0;
    GLuint views_ = 0;
    GLuint guide_ = 0;
    GLuint rooms_ = 0;
    glm::vec3 eye_{};
    int selected_ = -1;
    bool spectrumOn_ = true;
    bool infrared_ = false;
    double elapsed_ = 0.0;
};

}  // namespace team01::observatory
