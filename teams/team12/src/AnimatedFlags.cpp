#include "AnimatedFlags.h"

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
constexpr glm::vec3 blue{0.06f, 0.34f, 0.66f};

void drawPole() {
    drawBox({0.0f, 0.15f, 0.0f}, {0.52f, 0.30f, 0.52f}, palette::concrete);
    drawBox({0.0f, 2.985f, 0.0f}, {0.083f, 5.63f, 0.083f}, palette::steel);
    drawBox({0.0f, 5.83f, 0.0f}, {0.14f, 0.14f, 0.14f}, {0.82f, 0.67f, 0.34f});
}

void color(const glm::vec3& rgb) {
    glColor3f(rgb.r, rgb.g, rgb.b);
}

}  // namespace

void AnimatedFlags::init(const StadiumLayout& layout) {
    scale_ = layout.pitch.size.x / 70.0f;
    const float front = layout.plot.depth * 0.5f;
    const float gate = layout.plot.gateWidth * 0.5f;
    const float innerX = gate + 6.8f * scale_;
    const float outerX = innerX + 4.8f * scale_;
    const float innerZ = front - 6.4f * scale_;
    const float outerZ = front - 4.0f * scale_;
    flags_[0].origin = {-outerX, outerZ};
    flags_[1].origin = {-innerX, innerZ};
    flags_[2].origin = {innerX, innerZ};
    flags_[3].origin = {outerX, outerZ};
    for (auto& flag : flags_) {
        flag.outward = std::copysign(1.0f, flag.origin.x);
    }
    poleList_.compile(drawPole);
    reset();
}

void AnimatedFlags::update(double time) {
    const float motion = static_cast<float>(std::fmod(rate * time, glm::two_pi<double>()));
    for (std::size_t i = 0; i < flags_.size(); ++i) {
        auto& flag = flags_[i];
        const float phase = motion + i * glm::half_pi<float>();
        for (int col = 0; col <= columns; ++col) {
            const float u = static_cast<float>(col) / columns;
            const float angle = waveNumber * u + phase;
            const float sine = std::sin(angle);
            const float slope = amplitude * (sine + u * waveNumber * std::cos(angle)) / width;
            flag.wave[col] = {amplitude * u * sine,
                              glm::normalize(glm::vec3{-flag.outward * slope, 0.0f, 1.0f})};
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

        const auto vertex = [&](int c, int r) {
            const auto& column = flag.wave[c];
            const float x = flag.outward * width * c / columns;
            const float y = top - height * r / rows;
            glNormal3f(column.normal.x, column.normal.y, column.normal.z);
            glVertex3f(x, y, column.offset);
        };
        // Reverse the winding for poles whose cloth extends to the left.
        const int right = flag.outward > 0.0f ? 1 : 0;
        const int left = 1 - right;
        glBegin(GL_TRIANGLES);
        for (int row = 0; row < rows; ++row) {
            for (int col = 0; col < columns; ++col) {
                const bool diagonalPattern = i == 1 || i == 2;
                color(diagonalPattern ? (i == 1 ? blue : red) : (row == 1 ? white : red));
                vertex(col + left, row);
                vertex(col + left, row + 1);
                vertex(col + right, row + 1);
                if (diagonalPattern) color(white);
                vertex(col + left, row);
                vertex(col + right, row + 1);
                vertex(col + right, row);
            }
        }
        glEnd();
    }
}

}  // namespace team12
