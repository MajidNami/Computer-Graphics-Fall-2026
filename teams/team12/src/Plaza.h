#pragma once

#include <string_view>
#include "Surfaces.h"

namespace team12 {

namespace plazaPalette {
inline constexpr glm::vec3 red{0.863f, 0.020f, 0.176f};
inline constexpr glm::vec3 deepRed{0.596f, 0.0f, 0.125f};
inline constexpr glm::vec3 white{0.96f, 0.97f, 0.98f};
inline constexpr glm::vec3 graphite{0.145f, 0.16f, 0.196f};
inline constexpr glm::vec3 metal{0.57f, 0.60f, 0.64f};
inline constexpr glm::vec3 blue{0.0f, 0.40f, 0.698f};
}

enum class Wayfinding {
    Arena, Stadium, Tickets, Shop, Parking, TicketOne, TicketTwo,
    Kits, Scarves, Footballs, Checkout, Accessible, Entry, Exit, TicketOffice, FanShop, Hours, Matchday, JerseyPrice, ScarfPrice, BallPrice, Validate,
    Pay, Stall01, Stall02, Stall03, Stall04, Stall05, Stall06,
    Stall07, Stall08, Stall09, Stall10, Stall11, Stall12,
    EastSections, SouthSections, WestSections, NorthSections,
    EastExit, SouthExit, WestExit, NorthExit,
    Section201, Section202, Section203, Section204,
    Section301, Section302, Section303, Section304,
    AccessibleView, Count
};

GLuint makeWayfinding(citylab::Context& ctx);
void drawWayfinding(GLuint texture, Wayfinding label, glm::vec3 center, float width, float height, bool backlit = true);
void drawPaving(Footprint area, float height, glm::vec3 paint);
void registerPlaza(const StadiumLayout& layout, citylab::Context& ctx);
void drawPlaza(const StadiumLayout& layout, GLuint signs, const Canopy& canopy, GLuint cloth, GLuint wood);
void drawPlazaBench(GLuint wood = 0);
void drawPlazaPlanter();
void drawPlazaBin();

}  // namespace team12
