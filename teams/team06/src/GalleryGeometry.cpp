#include "GalleryGeometry.h"

#include <array>
#include <cmath>

namespace team06 {
namespace {

using namespace palette;

void vertex(const Vec& point) {
    glVertex3f(point.x, point.y, point.z);
}

void normal(const Vec& a, const Vec& b, const Vec& c) {
    const Vec n = glm::normalize(glm::cross(b - a, c - a));
    glNormal3f(n.x, n.y, n.z);
}

void quad(const Vec& a, const Vec& b, const Vec& c, const Vec& d) {
    normal(a, b, c);
    vertex(a);
    vertex(b);
    vertex(c);
    vertex(d);
}

void triangle(const Vec& a, const Vec& b, const Vec& c) {
    normal(a, b, c);
    vertex(a);
    vertex(b);
    vertex(c);
}

// Extrude a counter-clockwise polygon in its local XY plane.
template <std::size_t N>
void extrusion(const std::array<glm::vec2, N>& profile, float halfDepth) {
    const auto at = [&](std::size_t i, float z) {
        return Vec{profile[i].x, profile[i].y, z};
    };
    glBegin(GL_TRIANGLES);
    for (std::size_t i = 1; i + 1 < N; ++i) {
        triangle(at(0, halfDepth), at(i, halfDepth), at(i + 1, halfDepth));
        triangle(at(0, -halfDepth), at(i + 1, -halfDepth), at(i, -halfDepth));
    }
    glEnd();
    glBegin(GL_QUADS);
    for (std::size_t i = 0; i < N; ++i) {
        const auto j = (i + 1) % N;
        quad(at(i, -halfDepth), at(j, -halfDepth), at(j, halfDepth), at(i, halfDepth));
    }
    glEnd();
}

constexpr int kRibbonSections = 48;
constexpr float kFullTurn = 6.28318530718f;

std::array<Vec, 4> ribbonSection(int index) {
    const float angle = kFullTurn * static_cast<float>(index) / kRibbonSections;
    const Vec radial{std::cos(angle), std::sin(angle), 0.0f};
    const Vec center = Vec{0.0f, 5.10f, 0.0f}
        + radial * Vec{5.25f, 4.55f, 0.0f}
        + Vec{0.0f, 0.0f, 1.10f * std::sin(2.0f * angle) + 0.45f * std::cos(angle)};
    const Vec axis{0.0f, 0.0f, 1.0f};
    const float twist = 0.52f + 0.90f * std::cos(angle + 0.38f);
    const float breadth = 0.93f + 0.18f * std::sin(angle + 0.25f);
    const Vec width = breadth * (std::cos(twist) * radial + std::sin(twist) * axis);
    const Vec thickness = 0.075f * (-std::sin(twist) * radial + std::cos(twist) * axis);
    return {center - width - thickness, center + width - thickness,
            center + width + thickness, center - width + thickness};
}

constexpr int kTreeDepth = 3;
constexpr int kBranchSlices = 5;

void branch(float length, float radius, int depth) {
    color(depth == 1 ? bronze : Vec{0.35f, 0.22f, 0.13f});
    citylab::shapes::cylinder(radius, length, kBranchSlices, true);
    if (depth == 1) {
        MatrixFrame leaves;
        glTranslatef(0.0f, length * 0.9f, 0.0f);
        glScalef(0.92f, 0.48f, 0.79f);
        color(olive);
        citylab::shapes::sphere(1.0f, 7, 4);
        return;
    }
    for (const float sign : {-1.0f, 1.0f}) {
        MatrixFrame fork;
        glTranslatef(0.0f, length * 0.89f, 0.0f);
        glRotatef(sign * 58.0f + depth * 19.0f, 0.0f, 1.0f, 0.0f);
        glRotatef(sign * 32.0f, 0.0f, 0.0f, 1.0f);
        branch(length * 0.72f, radius * 0.60f, depth - 1);
    }
}

}  // namespace

void Placement::apply() const {
    glTranslatef(position.x, position.y, position.z);
    glRotatef(yaw, 0.0f, 1.0f, 0.0f);
    glScalef(scale.x, scale.y, scale.z);
}

void color(const Vec& rgb) {
    glColor3f(rgb.r, rgb.g, rgb.b);
}

void block(const Vec& center, const Vec& size, const Vec& rgb) {
    MatrixFrame part;
    glTranslatef(center.x, center.y, center.z);
    glScalef(size.x, size.y, size.z);
    color(rgb);
    citylab::shapes::box(1.0f, 1.0f, 1.0f);
}

void beam(const Vec& from, const Vec& to, float width, float depth, const Vec& rgb) {
    const Vec direction = to - from;
    const Vec middle = (from + to) * 0.5f;
    MatrixFrame part;
    glTranslatef(middle.x, middle.y, middle.z);
    glRotatef(glm::degrees(std::atan2(-direction.x, direction.y)), 0.0f, 0.0f, 1.0f);
    block({}, {width, glm::length(direction), depth}, rgb);
}

void surface(float x, float y, float z, float width, float depth, const Vec& rgb) {
    MatrixFrame part;
    glTranslatef(x, y, z);
    color(rgb);
    citylab::shapes::plane(width, depth);
}

void medallion(float x, float y, float z, float radius, const Vec& rgb, int slices) {
    MatrixFrame part;
    glTranslatef(x, y, z);
    color(rgb);
    citylab::shapes::disk(radius, slices);
}

// A framed study of folded paper. The surface and relief are separate geometry.
void artwork(int edition) {
    constexpr std::array<Vec, 4> grounds{teal, ink, clay, sand};
    constexpr std::array<Vec, 4> papers{amber, glaze, limestone, clay};
    block({0.0f, 0.0f, -0.08f}, {2.16f, 1.66f, 0.16f}, ink);
    block({0.0f, 0.0f, 0.02f}, {2.04f, 1.54f, 0.08f}, porcelain);
    block({0.0f, 0.0f, 0.075f}, {1.88f, 1.38f, 0.04f}, grounds[edition]);

    MatrixFrame paper;
    glTranslatef(0.0f, 0.0f, 0.14f);
    glRotatef(11.0f * edition - 13.0f, 0.0f, 0.0f, 1.0f);
    glBegin(GL_TRIANGLES);
    const Vec left{-0.74f, -0.28f, 0.0f}, top{-0.14f, 0.49f, 0.0f};
    const Vec right{0.74f, 0.24f, 0.0f}, base{0.30f, -0.48f, 0.0f};
    const Vec fold{0.02f, 0.04f, 0.15f};
    color(papers[edition]);
    triangle(left, fold, top);
    color(porcelain);
    triangle(top, fold, right);
    color(papers[(edition + 1) % papers.size()]);
    triangle(right, fold, base);
    color(bronze);
    triangle(base, fold, left);
    glEnd();
}

void seat() {
    for (const float x : {-0.96f, 0.96f}) {
        block({x, 0.22f, 0.0f}, {0.22f, 0.44f, 0.68f}, ink);
    }
    for (const float z : {-0.25f, 0.0f, 0.25f}) {
        block({0.0f, 0.48f, z}, {2.72f, 0.12f, 0.20f}, bronze);
    }
    block({0.0f, 0.14f, 0.0f}, {2.0f, 0.08f, 0.11f}, ink);
}

void bollard() {
    block({0.0f, 0.035f, 0.0f}, {0.32f, 0.07f, 0.32f}, bronze);
    block({0.0f, 0.37f, 0.0f}, {0.18f, 0.68f, 0.19f}, ink);
    block({0.0f, 0.73f, 0.0f}, {0.16f, 0.10f, 0.17f}, porcelain);
    block({0.0f, 0.81f, 0.0f}, {0.24f, 0.06f, 0.24f}, bronze);
}

void galleryDoor() {
    constexpr std::array<glm::vec2, 6> outline{{
        {-1.0f, 0.0f}, {1.0f, 0.0f}, {1.0f, 2.50f}, {0.70f, 2.80f},
        {-0.70f, 2.80f}, {-1.0f, 2.50f},
    }};
    color(teal);
    extrusion(outline, 0.075f);
    for (const float face : {-1.0f, 1.0f}) {
        const float z = face * 0.085f;
        block({0.0f, 1.44f, z}, {1.63f, 2.30f, 0.02f}, glaze);
        for (const float x : {-0.55f, 0.0f, 0.55f}) {
            block({x, 1.44f, face * 0.101f}, {0.025f, 2.30f, 0.025f}, teal);
        }
        block({0.0f, 1.12f, face * 0.125f}, {1.38f, 0.055f, 0.06f}, amber);
    }
}

void foldedRoof(const Vec& accent) {
    constexpr std::array<glm::vec2, 4> profile{{
        {-0.5f, 0.0f}, {0.5f, 0.0f}, {0.5f, 1.0f}, {-0.5f, 0.20f},
    }};
    color(porcelain);
    extrusion(profile, 0.5f);

    const auto onRoof = [](float x, float z, float clearance) {
        return Vec{x, 0.60f + 0.80f * x + clearance, z};
    };
    // Alternating standing-seam panels follow the slope of the folded roof.
    glBegin(GL_QUADS);
    for (int panel = 0; panel < 10; ++panel) {
        const float a = -0.495f + panel * 0.099f;
        const float b = a + 0.088f;
        color(panel < 2 ? accent : limestone * (0.89f + 0.04f * (panel % 3)));
        quad(onRoof(a, -0.495f, 0.006f), onRoof(a, 0.495f, 0.006f),
             onRoof(b, 0.495f, 0.006f), onRoof(b, -0.495f, 0.006f));
        color(panel < 2 ? ink : sand);
        quad(onRoof(b, -0.495f, 0.013f), onRoof(b, 0.495f, 0.013f),
             onRoof(b + 0.004f, 0.495f, 0.013f), onRoof(b + 0.004f, -0.495f, 0.013f));
    }
    glEnd();
}

void ribbon() {
    constexpr std::array<Vec, 4> faces{clay, bronze, amber, porcelain};
    glBegin(GL_QUADS);
    for (int i = 0; i < kRibbonSections; ++i) {
        const auto current = ribbonSection(i);
        const auto next = ribbonSection((i + 1) % kRibbonSections);
        for (std::size_t face = 0; face < faces.size(); ++face) {
            const auto adjacent = (face + 1) % faces.size();
            color(faces[face] * (1.0f - 0.045f * (i % 4)));
            quad(current[face], next[face], next[adjacent], current[adjacent]);
        }
    }
    glEnd();
}

void ceramicVessel() {
    // Radius and height of the stepped ceramic profile.
    constexpr std::array<glm::vec2, 9> profile{{
        {0.41f, 0.0f}, {0.55f, 0.16f}, {0.76f, 0.43f}, {0.84f, 0.80f},
        {0.63f, 1.19f}, {0.36f, 1.44f}, {0.43f, 1.60f}, {0.35f, 1.60f},
        {0.28f, 1.28f},
    }};
    constexpr int sides = 18;
    const auto rotated = [&](std::size_t row, int side) {
        const float a = side % sides * kFullTurn / sides;
        const glm::vec2 p = profile[row];
        return Vec{p.x * std::cos(a), p.y, -p.x * std::sin(a)};
    };
    glBegin(GL_QUADS);
    for (std::size_t row = 0; row + 1 < profile.size(); ++row) {
        color(row == 6 ? amber : (row % 2 == 0 ? teal : glaze));
        for (int i = 0; i < sides; ++i) {
            quad(rotated(row, i), rotated(row, i + 1),
                 rotated(row + 1, i + 1), rotated(row + 1, i));
        }
    }
    glEnd();
    glBegin(GL_TRIANGLES);
    const std::size_t interior = profile.size() - 1;
    for (int i = 0; i < sides; ++i) {
        color(teal);
        triangle({0.0f, 0.0f, 0.0f}, rotated(0, i + 1), rotated(0, i));
        color(ink);
        triangle({0.0f, profile.back().y, 0.0f}, rotated(interior, i), rotated(interior, i + 1));
    }
    glEnd();
}

void gardenTree() {
    branch(1.65f, 0.19f, kTreeDepth);
}

}  // namespace team06
