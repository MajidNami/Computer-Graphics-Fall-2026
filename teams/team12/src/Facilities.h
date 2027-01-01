#pragma once

#include "Surfaces.h"
#include "Textures.h"
#include "ParkingTrip.h"

namespace team12 {

inline constexpr int parkingBendSegments = 6;
inline constexpr float movingCarGround = .143f;

struct MovingCarShadow {
    std::array<glm::vec2,4> perimeter;
    float height;
};

MovingCarShadow movingCarShadow(const ParkingCarPose& pose);

class MovingParkingCar {
public:
    void init();
    void draw(const ParkingCarPose& pose, float night) const;

private:
    DisplayList body_;
    std::array<DisplayList,2> wheels_;
    std::array<DisplayList,2> lenses_;
};

struct StadiumFacilities {
    GLuint wayfinding;
    GLuint entranceBillboardImage;
    Canopy entranceCanopy;
};

std::array<Footprint, 9> parkedCarFootprints(const StadiumLayout& layout);
StadiumFacilities makeFacilities(const StadiumLayout& layout, citylab::Context& ctx);
void drawFacilitiesGround(const StadiumLayout& layout, const StadiumFacilities& facilities, GLuint asphalt, GLuint concrete);
void drawFacilities(const StadiumLayout& layout, const StadiumFacilities& facilities,
                    const StadiumTextures& textures);
void drawFacilityGlass(const StadiumLayout& layout, glm::vec3 camera);
void drawParkingLenses(const Footprint& parking, bool rear, bool active);
void drawTunnelHood(const StadiumLayout& layout, float extension);
void drawTunnelLights(const StadiumLayout& layout, float night);
void drawFacilityLights(const StadiumLayout& layout, float night);
void drawPlayerTunnel(const StadiumLayout& layout, GLuint concrete);

}  // namespace team12
