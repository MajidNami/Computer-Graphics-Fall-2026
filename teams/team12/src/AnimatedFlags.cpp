#include "Materials.h"
#include "Pitch.h"
#include <citylab/Shapes.h>
#include "AnimatedFlags.h"
#include "Plaza.h"
#include "Textures.h"

#include <cmath>
#include <glm/gtc/constants.hpp>

namespace team12 {
namespace {

constexpr float width = 2.45f;
constexpr float top = 5.65f;
constexpr float height = 1.43f;
constexpr float amplitude = 0.31f;
constexpr float waveNumber = 2.0f * glm::pi<float>();
constexpr double rate = glm::two_pi<double>() / 2.45;

constexpr glm::vec3 red{0.78f, 0.045f, 0.11f};
constexpr glm::vec3 white{0.93f, 0.94f, 0.94f};
bool usesArtwork(std::size_t index) {
    return index == 1 || index == 2;
}

void drawPole() {
    drawBox({0.0f, 0.15f, 0.0f}, {0.52f, 0.30f, 0.52f}, palette::concrete);
    const ScopedMaterial finish{polished};
    const ScopedMatrix pole;
    glTranslatef(0,.30f,0);
    glColor3f(.30f,.33f,.38f);
    citylab::shapes::cylinder(.0415f,5.53f,8,false);
    glTranslatef(0,5.53f,0);
    glColor3f(.82f,.67f,.34f);
    citylab::shapes::sphere(.09f,6,2);
}

}  // namespace

void AnimatedFlags::init(const StadiumLayout& layout, GLuint atlas) {
    atlas_ = atlas;
    scale_ = layout.pitch.size.x / 70.0f;
    const float front = layout.plot.depth * 0.5f;
    flags_[0].origin = {-28*scale_,front-2*scale_};
    flags_[1].origin = {-21*scale_,front-2*scale_};
    flags_[2].origin = {14*scale_,front-2*scale_};
    flags_[3].origin = {22*scale_,front-2*scale_};
    for (auto& flag : flags_) {
        flag.outward = std::copysign(1.0f, flag.origin.x);
        flag.primary.reserve(4 * columns * rows);
        flag.secondary.reserve(4 * columns * rows);
    }
    poleList_.compile(drawPole);
    reset();
}

void AnimatedFlags::update(double time) {
    motion_ = static_cast<float>(std::fmod(rate * time, glm::two_pi<double>()));
    for (std::size_t i = 0; i < flags_.size(); ++i) {
        auto& flag = flags_[i];
        const float phase = motion_ + i * glm::half_pi<float>();
        for (int col = 0; col <= columns; ++col) {
            const float u = static_cast<float>(col) / columns;
            const float angle = waveNumber * u + phase;
            const float sine = std::sin(angle);
            const float slope = amplitude * (sine + u * waveNumber * std::cos(angle)) / width;
            flag.wave[col] = {amplitude * u * sine,
                              glm::normalize(glm::vec3{-flag.outward * slope, 0.0f, 1.0f})};
        }
        const auto region = flagAtlasRegion(i == 2);
        const auto vertex = [&](int c, int r, float side) {
            const auto& column = flag.wave[c];
            const float x = flag.outward * width * c / columns;
            const float y = top - height * r / rows;
            const float u = (flag.outward*side > 0.f) ? float(c)/columns : 1.f-float(c)/columns;
            const float v = 1.f-float(r)/rows;
            return SurfaceVertex{{x,y,column.offset},side*column.normal,
                                 {glm::mix(region.x,region.z,u),glm::mix(region.y,region.w,v)}};
        };
        const int right = flag.outward > 0.0f ? 1 : 0;
        const int left = 1 - right;
        flag.primary.clear();
        flag.secondary.clear();
        for (int row = 0; row < rows; ++row) {
            for (int col = 0; col < columns; ++col) {
                for (float side : {1.0f, -1.0f}) {
                    const auto a = vertex(col + left, row, side);
                    const auto b = vertex(col + left, row + 1, side);
                    const auto c = vertex(col + right, row + 1, side);
                    const auto d = vertex(col + right, row, side);
                    auto& cloth = !usesArtwork(i) && row == 1 ? flag.secondary : flag.primary;
                    if (side > 0.0f) {
                        addSmoothTriangle(cloth, a, b, c);
                        addSmoothTriangle(cloth, a, c, d);
                    } else {
                        addSmoothTriangle(cloth, a, c, b);
                        addSmoothTriangle(cloth, a, d, c);
                    }
                }
            }
        }

    }
}

void AnimatedFlags::draw() const {
    for (std::size_t i = 0; i < flags_.size(); ++i) {
        const auto& flag = flags_[i];
        const ScopedMatrix flagFrame;
        glTranslatef(flag.origin.x, 0.011f, flag.origin.y);
        glScalef(scale_, scale_, scale_);
        poleList_.draw(drawPole);

        // Exactly coincident layers require culling to select the observer-facing side.
        glPushAttrib(GL_ENABLE_BIT | GL_POLYGON_BIT);
        glEnable(GL_CULL_FACE);
        glCullFace(GL_BACK);
        if (usesArtwork(i)) drawTexturedMesh(flag.primary,white,atlas_);
        else {
            drawMesh(flag.primary,red);
            drawMesh(flag.secondary,white);
        }
        glPopAttrib();
    }
}

void AnimatedFlags::drawPitchCorners(const StadiumLayout& layout) const {
    const ScopedMatrix pitchFrame;
    applyPitchTransform(layout);
    int phase = 0;
    for (float x : {-1.f,1.f}) for (float z : {-1.f,1.f}) {
        const ScopedMatrix corner;
        const auto half = layout.pitch.size*.5f;
        glTranslatef(x*half.x,0,z*half.y);
        glRotatef(6.f*x,0,0,1);
        drawBox({0,.54f,0},{.033f,1.08f,.033f},white);
        const glm::vec3 a{0,1.08f,0}, b{0,.82f,0};
        const glm::vec3 c{-x*.40f,.94f,.075f*std::sin(motion_+phase++*glm::half_pi<float>())};
        const auto normal = glm::normalize(glm::cross(b-a,c-a));
        if (showingNormals()) {
            drawFaceNormal((a+b+c)/3.f,normal);
            drawFaceNormal((a+b+c)/3.f,-normal);
            continue;
        }
        glPushAttrib(GL_ENABLE_BIT | GL_POLYGON_BIT | GL_CURRENT_BIT);
        glEnable(GL_CULL_FACE);
        glCullFace(GL_BACK);
        glColor3f(.89f,.24f,.10f);
        glBegin(GL_TRIANGLES);
        glNormal3fv(&normal.x);
        for (const auto p : {a,b,c}) glVertex3fv(&p.x);
        const auto back = -normal;
        glNormal3fv(&back.x);
        for (const auto p : {a,c,b}) glVertex3fv(&p.x);
        glEnd();
        glPopAttrib();
    }
}

}  // namespace team12
