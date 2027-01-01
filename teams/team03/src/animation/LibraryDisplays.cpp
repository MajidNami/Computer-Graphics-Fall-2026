#include "LibraryDisplays.h"

#include "common/Colors.h"
#include "common/Drawing.h"
#include "scene/Layout.h"

#include <citylab/CityLab.h>

#include <cmath>
#include <stdexcept>

namespace team03 {
namespace {

constexpr double Pi = 3.14159265358979323846;
constexpr double ShadePeriodSeconds = 9.0;
constexpr double CarouselPeriodSeconds = 30.0;
constexpr float ShadeMiddleDegrees = 12.0f;
constexpr float ShadeAmplitudeDegrees = 12.0f;
constexpr float CarouselBaseHeight = 0.50f;
constexpr float CarouselHalfWidth = 0.75f;
constexpr float GroundFloorSurface = 0.203f;

constexpr Color Teal{0.14f, 0.43f, 0.42f};
constexpr Color Brass{0.82f, 0.64f, 0.33f};
constexpr std::array<Color, 5> BookColors{{
    Teal, Brass, {0.64f, 0.29f, 0.23f}, {0.29f, 0.46f, 0.60f}, {0.54f, 0.60f, 0.37f},
}};

void box(const Vec3& center, const Vec3& size, const Color& color) {
    Transform transform;
    transform.position = center;
    transform.scale = size;
    drawing::drawBox(transform, color);
}

void moveTo(const Vec3& position) {
    glTranslatef(position.x, position.y, position.z);
}

void drawCarouselMesh() {
    glPushMatrix();
    glTranslatef(0.0f, 0.78f, 0.0f);
    drawing::setColor(colors::LightWood);
    citylab::shapes::cylinder(0.69f, 0.10f, 12);
    glPopMatrix();

    for (std::size_t book = 0; book < BookColors.size(); ++book) {
        glPushMatrix();
        glRotatef(360.0f * static_cast<float>(book) / BookColors.size(), 0.0f, 1.0f, 0.0f);
        const float height = 0.26f + 0.025f * static_cast<float>(book % 3);
        box({0.0f, 0.88f + height * 0.5f, 0.41f}, {0.21f, height, 0.055f}, BookColors[book]);
        box({0.0f, 0.88f + height * 0.70f, 0.440f}, {0.145f, 0.045f, 0.010f}, colors::Paper);
        glPopMatrix();
    }
}

}  // namespace

LibraryDisplays::~LibraryDisplays() {
    if (carouselList_ != 0) {
        glDeleteLists(carouselList_, 1);
    }
}

void LibraryDisplays::init(const SceneLayout& layout, citylab::Context& context) {
    const auto& pavilion = layout.readingPavilion;
    constexpr std::array<float, 4> ShadeOffsets{-10.8f, -8.2f, 8.2f, 10.8f};
    for (std::size_t shade = 0; shade < shadeHinges_.size(); ++shade) {
        shadeHinges_[shade] = {pavilion.position.x + ShadeOffsets[shade], pavilion.position.y + pavilion.dimensions.y - 0.62f,
                              pavilion.position.z + pavilion.dimensions.z * 0.5f + 0.23f};
    }

    const auto& library = layout.mainLibrary;
    carousel_ = {library.position.x - 11.5f, library.position.y + GroundFloorSurface, library.position.z + 9.5f};
    context.addCollider({carousel_.x - CarouselHalfWidth, carousel_.y, carousel_.z - CarouselHalfWidth},
                        {carousel_.x + CarouselHalfWidth, carousel_.y + CarouselBaseHeight, carousel_.z + CarouselHalfWidth});

    carouselList_ = glGenLists(1);
    if (carouselList_ == 0) {
        throw std::runtime_error("Failed to create book carousel display list");
    }
    glNewList(carouselList_, GL_COMPILE);
    drawCarouselMesh();
    glEndList();
    update(0.0);
}

void LibraryDisplays::update(double seconds) {
    const double cycle = std::fmod(seconds, ShadePeriodSeconds) / ShadePeriodSeconds;
    for (std::size_t shade = 0; shade < shadeDegrees_.size(); ++shade) {
        const double phase = static_cast<double>(shade) * Pi * 0.5;
        shadeDegrees_[shade] = ShadeMiddleDegrees +
                               ShadeAmplitudeDegrees * static_cast<float>(std::sin(2.0 * Pi * cycle + phase));
    }
    carouselDegrees_ = static_cast<float>(std::fmod(seconds, CarouselPeriodSeconds) * 360.0 / CarouselPeriodSeconds);
}

void LibraryDisplays::drawStatic() const {
    for (const auto& hinge : shadeHinges_) {
        glPushMatrix();
        moveTo(hinge);
        box({0.0f, 0.13f, -0.22f}, {1.19f, 0.30f, 0.51f}, colors::DarkWood);
        glPopMatrix();
    }

    glPushMatrix();
    moveTo(carousel_);
    box({0.0f, CarouselBaseHeight * 0.5f, 0.0f}, {1.50f, CarouselBaseHeight, 1.50f}, Teal);
    box({0.0f, 0.64f, 0.0f}, {0.18f, 0.28f, 0.18f}, colors::Metal);
    glPopMatrix();
}

void LibraryDisplays::drawDynamic() const {
    for (std::size_t shade = 0; shade < shadeHinges_.size(); ++shade) {
        glPushMatrix();
        moveTo(shadeHinges_[shade]);
        // The panel rotates around its upper edge.
        glRotatef(-shadeDegrees_[shade], 1.0f, 0.0f, 0.0f);
        box({0.0f, -0.42f, 0.0f}, {1.18f, 0.84f, 0.07f}, colors::LightWood);
        box({0.0f, -0.79f, 0.04f}, {1.18f, 0.085f, 0.045f}, Brass);
        glPopMatrix();
    }

    glPushMatrix();
    moveTo(carousel_);
    glRotatef(carouselDegrees_, 0.0f, 1.0f, 0.0f);
    glCallList(carouselList_);
    glPopMatrix();
}

}  // namespace team03
