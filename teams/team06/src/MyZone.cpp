#include "GalleryGeometry.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace team06 {
namespace {

using namespace citylab;
using namespace palette;

constexpr Placement kHall{{0.0f, 0.0f, -25.0f}};
constexpr Placement kPrintRoom{{-25.5f, 0.0f, 5.0f}};
constexpr Placement kStudio{{25.5f, 0.0f, 5.0f}};
constexpr Placement kRibbonCourt{{0.0f, 0.0f, 24.0f}};
constexpr Vec kLeftDoor{-2.0f, 0.18f, 12.2f};
constexpr Vec kRightDoor{2.0f, 0.18f, 12.2f};

constexpr float kPath = 0.036f;
constexpr float kTerrace = 0.060f;
constexpr float kFloor = 0.18f;
constexpr float kDoorSwing = 65.0f;

// Geometry uses the OpenGL stack. Only init needs the matching CPU transforms
// to register plot-local collision boxes with the city.
class Colliders {
public:
    explicit Colliders(Context* context) : context_(context) {}

    Colliders inside(const Placement& pose) const {
        Colliders child = *this;
        if (context_) {
            child.transform_ = glm::translate(transform_, pose.position);
            child.transform_ = glm::rotate(child.transform_, glm::radians(pose.yaw), Vec{0, 1, 0});
            child.transform_ = glm::scale(child.transform_, pose.scale);
        }
        return child;
    }

    void box(const Vec& center, const Vec& size) const {
        if (!context_) return;
        const Vec half = size * 0.5f;
        const Vec world = Vec(transform_ * glm::vec4(center, 1.0f));
        const Vec extent = glm::abs(Vec(transform_[0])) * half.x
            + glm::abs(Vec(transform_[1])) * half.y + glm::abs(Vec(transform_[2])) * half.z;
        context_->addCollider(world - extent, world + extent);
    }

private:
    Context* context_;
    glm::mat4 transform_{1.0f};
};

void solid(const Colliders& colliders, const Vec& center, const Vec& size, const Vec& rgb) {
    block(center, size, rgb);
    colliders.box(center, size);
}

void pavers(float x, float z, float width, float depth, int columns, int rows) {
    const float w = width / columns;
    const float d = depth / rows;
    surface(x, kPath, z, width, depth, sand * 0.84f);
    for (int row = 0; row < rows; ++row) {
        for (int column = 0; column < columns; ++column) {
            const float shade = 0.84f + 0.029f * ((column * 7 + row * 3) % 5);
            surface(x - width * 0.5f + (column + 0.5f) * w, kPath + 0.008f,
                    z - depth * 0.5f + (row + 0.5f) * d, w - 0.042f, d - 0.042f, sand * shade);
        }
    }
}

void grounds(const PlotInfo& plot) {
    surface(0, 0, 0, plot.width, plot.depth, olive * 0.78f);
    const int columns = static_cast<int>(std::ceil(plot.width / 9.5f));
    const int rows = static_cast<int>(std::ceil(plot.depth / 9.5f));
    const float cellWidth = plot.width / columns;
    const float cellDepth = plot.depth / rows;
    for (int i = 0; i < columns; ++i) {
        for (int j = 0; j < rows; ++j) {
            const float x = (i + 0.5f) * cellWidth - plot.width * 0.5f;
            const float z = (j + 0.5f) * cellDepth - plot.depth * 0.5f;
            surface(x, 0.009f, z, cellWidth - 0.10f, cellDepth - 0.10f,
                    olive * (0.87f + 0.047f * ((i * 5 + j * 7) % 6)));
        }
    }

    // The forecourt is continuous. Cross-paths connect the two pavilions
    // and a second loop reaches the rear gardens around the hall.
    pavers(0, 13, 33.5f, 66.0f, 13, 26);
    for (const float side : {-1.0f, 1.0f}) {
        pavers(26.67f * side, 16.0f, 19.84f, 8.0f, 7, 3);
        pavers(34.5f * side, -13.325f, 4.2f, 50.65f, 2, 20);
        surface(15.6f * side, 0.054f, 13.0f, 0.13f, 65.8f, bronze);
        for (int panel = 0; panel < 13; ++panel) {
            MatrixFrame inlay;
            glTranslatef(side * 14.75f, 0.055f, 43.4f - panel * 4.6f);
            glRotatef(side * 45.0f, 0, 1, 0);
            surface(0, 0, 0, 0.74f, 0.74f, panel % 3 == 0 ? clay : teal);
            surface(0, 0.004f, 0, 0.43f, 0.43f, porcelain);
        }
    }
    pavers(0.0f, -41.0f, 73.2f, 4.7f, 30, 2);
    pavers(0.0f, -45.35f, 13.6f, 4.0f, 6, 2);

    const float front = plot.depth * 0.5f;
    surface(0, 0.052f, (front + 42.0f) * 0.5f, plot.gateWidth - 0.4f, front - 42.0f, limestone);
    for (const float side : {-1.0f, 1.0f}) {
        surface(side * (plot.gateWidth * 0.5f - 0.32f), 0.062f, (front + 41.5f) * 0.5f,
                0.12f, front - 41.5f, bronze);
    }
}

void wordmark() {
    // Letter centerlines use metres in the sign's local XY plane.
    const auto stroke = [](float x0, float y0, float x1, float y1) {
        beam({x0, y0, 0.0f}, {x1, y1, 0.0f}, 0.13f, 0.08f, porcelain);
    };
    stroke(-2.20f, -0.55f, -2.20f, 0.55f);
    stroke(-2.20f, 0.52f, -1.47f, 0.52f);
    stroke(-2.20f, 0.03f, -1.60f, 0.03f);
    stroke(-1.03f, -0.35f, -1.03f, 0.35f);
    stroke(-1.03f, 0.35f, -0.78f, 0.55f);
    stroke(-0.78f, 0.55f, -0.43f, 0.55f);
    stroke(-0.43f, 0.55f, -0.21f, 0.35f);
    stroke(-0.21f, 0.35f, -0.21f, -0.35f);
    stroke(-0.21f, -0.35f, -0.43f, -0.55f);
    stroke(-0.43f, -0.55f, -0.78f, -0.55f);
    stroke(-0.78f, -0.55f, -1.03f, -0.35f);
    stroke(0.26f, 0.55f, 0.26f, -0.52f);
    stroke(0.26f, -0.52f, 0.93f, -0.52f);
    stroke(1.41f, -0.53f, 1.41f, 0.53f);
    stroke(1.41f, 0.53f, 1.84f, 0.53f);
    stroke(1.84f, 0.53f, 2.19f, 0.23f);
    stroke(2.19f, 0.23f, 2.19f, -0.23f);
    stroke(2.19f, -0.23f, 1.84f, -0.53f);
    stroke(1.84f, -0.53f, 1.41f, -0.53f);
    MatrixFrame emblem;
    glTranslatef(2.69f, -0.34f, 0.0f);
    glRotatef(45.0f, 0, 0, 1);
    block({}, {0.28f, 0.28f, 0.08f}, amber);
}

void display(const Placement& pose, int edition) {
    MatrixFrame frame;
    pose.apply();
    artwork(edition);
}

void openDoor(const Vec& center, float hingeX, float degrees) {
    MatrixFrame leaf;
    glTranslatef(center.x, center.y, center.z);
    // The hinge is on the outer jamb in the door leaf's local coordinates.
    glTranslatef(hingeX, 0.0f, 0.0f);                // T(p)
    glRotatef(degrees, 0.0f, 1.0f, 0.0f);           // R
    glTranslatef(-hingeX, 0.0f, 0.0f);              // T(-p)
    galleryDoor();
}

void hallRoof() {
    MatrixFrame roof;
    glTranslatef(0, 8.35f, -0.65f);
    for (int bay = 0; bay < 3; ++bay) {
        // Hall -> roof assembly -> roof bay -> roof leaf and 14 clerestory mullions.
        MatrixFrame roofBay;
        glTranslatef((bay - 1) * 18.0f, 0, 0);
        {
            MatrixFrame leaf;
            glScalef(17.7f, 3.25f, 24.8f);
            foldedRoof(bay == 0 ? clay : teal);
        }
        block({8.90f, 1.42f, 0}, {0.32f, 2.74f, 24.8f}, ink);
        block({9.08f, 1.42f, 0}, {0.12f, 2.30f, 24.2f}, glaze);
        for (int mullion = 0; mullion < 14; ++mullion) {
            block({9.17f, 1.42f, (mullion - 6.5f) * 1.78f}, {0.15f, 2.48f, 0.13f}, teal);
        }
        block({8.86f, 3.09f, 0}, {0.45f, 0.19f, 25.2f}, bronze);
        block({0.0f, 0.12f, 12.48f}, {17.86f, 0.17f, 0.18f}, bronze);
    }
}

void exhibitionHall(const Colliders& site) {
    MatrixFrame hall;
    kHall.apply();
    const Colliders walls = site.inside(kHall);

    solid(walls, {0, kFloor * 0.5f, 0.85f}, {55.4f, kFloor, 29.6f}, limestone);
    solid(walls, {0, 4.2f, -12.4f}, {54.5f, 8.4f, 0.52f}, sand);
    for (const float side : {-1.0f, 1.0f}) {
        solid(walls, {side * 26.95f, 4.2f, -0.15f}, {0.52f, 8.4f, 24.5f}, limestone);
        solid(walls, {side * 15.0f, 2.27f, 12.15f}, {24.0f, 4.55f, 0.54f}, limestone);
        block({side * 15.0f, 1.98f, 12.43f}, {22.7f, 2.9f, 0.07f}, side < 0 ? teal : glaze);

        for (int panel = 0; panel < 11; ++panel) {
            const float x = side * (6.05f + 1.81f * panel);
            const float y = 2.20f + 0.27f * std::sin(panel * 0.53f);
            block({x, y, 12.73f}, {0.19f, 3.8f, 0.52f}, panel % 3 == 0 ? amber : bronze);
        }
        for (int pier = 0; pier < 3; ++pier) {
            const float x = side * (5.2f + pier * 9.0f);
            solid(walls, {x, 2.62f, 14.9f}, {0.35f, 4.88f, 0.38f}, ink);
        }
    }
    block({0, 5.05f, 13.66f}, {55.0f, 0.39f, 4.68f}, porcelain);
    block({0, 4.89f, 15.95f}, {55.0f, 0.13f, 0.12f}, bronze);
    block({0, 6.54f, 12.16f}, {54.8f, 2.98f, 0.65f}, teal);
    block({0, 8.14f, 12.18f}, {55.3f, 0.34f, 0.85f}, porcelain);
    for (int pane = -13; pane <= 13; ++pane) {
        if (std::abs(pane) < 3) continue;
        block({pane * 1.94f, 6.60f, 12.52f}, {1.67f, 2.47f, 0.16f}, pane % 3 == 0 ? glaze : ink);
    }
    {
        MatrixFrame sign;
        glTranslatef(0, 6.56f, 12.58f);
        wordmark();
    }
    block({0, 3.55f, 12.19f}, {6.0f, 1.47f, 0.64f}, ink);
    block({0, 2.94f, 12.56f}, {6.0f, 0.095f, 0.11f}, bronze);
    openDoor(kLeftDoor, -1.0f, -kDoorSwing);
    openDoor(kRightDoor, 1.0f, kDoorSwing);

    // Narrow strips of AABBs follow each open leaf while leaving the entry clear.
    const float swing = glm::radians(kDoorSwing);
    for (const float side : {-1.0f, 1.0f}) {
        for (int i = 0; i < 6; ++i) {
            const float distance = (i + 0.5f) / 3.0f;
            walls.box({side * (3.0f - distance * std::cos(swing)), 1.48f,
                       kLeftDoor.z + distance * std::sin(swing)},
                      {0.30f, 2.60f, 0.41f});
        }
    }
    hallRoof();

    surface(0, kFloor + 0.007f, -0.1f, 52.6f, 23.65f, sand);
    surface(0, kFloor + 0.010f, -0.1f, 9.1f, 23.65f, limestone);
    for (int row = -3; row <= 3; ++row) {
        surface(0, kFloor + 0.017f, row * 3.2f, 52.5f, 0.045f, bronze);
    }
    for (int truss = -2; truss <= 2; ++truss) {
        block({0, 8.23f, truss * 4.8f}, {53.5f, 0.39f, 0.15f}, ink);
    }
    for (int index = 0; index < 10; ++index) {
        const float x = (index - 4.5f) * 4.8f;
        block({x, 2.05f, -12.13f}, {3.51f, 3.46f, 0.15f}, porcelain);
        display({{x, 1.8f, -12.01f}, 0, Vec{1.09f}}, index % 4);
    }
    for (const float side : {-1.0f, 1.0f}) {
        block({side * 9.0f, 8.33f, 0}, {0.27f, 0.45f, 24.4f}, bronze);
        solid(walls, {side * 11.0f, 1.65f, 1.0f}, {0.30f, 3.0f, 9.5f}, sand);
        for (int row = -1; row <= 1; ++row) {
            display({{side * 10.82f, 1.70f, 1.0f + row * 2.85f}, -side * 90.0f,
                     {0.96f, 0.95f, 1.0f}}, (row + 2) % 4);
        }
        solid(walls, {side * 4.1f, 0.58f, -4.95f}, {1.8f, 0.8f, 1.8f}, teal);
        {
            const Placement rest{{side * 17.6f, kFloor, -5.10f}, 180.0f, Vec{1.12f}};
            MatrixFrame bench;
            rest.apply();
            seat();
            walls.inside(rest).box({0, 0.30f, 0}, {2.72f, 0.58f, 0.72f});
        }
        MatrixFrame sculpture;
        glTranslatef(side * 4.1f, 0.98f, -4.95f);
        ceramicVessel();
    }
}

void pavilionCanopy(const Vec& accent, float skew) {
    MatrixFrame canopy;
    // Column-major Sxz: x' = x + skew*z, y' = y, z' = z.
    const GLfloat shear[16] = {1, 0, 0, 0, 0, 1, 0, 0, skew, 0, 1, 0, 0, 0, 0, 1};
    glMultMatrixf(shear);
    block({0, 4.68f, 8.47f}, {17.7f, 0.32f, 3.26f}, accent);
    block({0, 4.86f, 8.47f}, {17.7f, 0.075f, 3.26f}, porcelain);
    for (int rafter = -5; rafter <= 5; ++rafter) {
        block({rafter * 1.56f, 4.47f, 8.47f}, {0.11f, 0.13f, 3.25f}, bronze);
    }
}

void workbench(const Colliders& colliders, bool studio) {
    constexpr float z = 1.6f;
    constexpr float x = 3.6f;
    for (const float end : {-1.0f, 1.0f}) {
        solid(colliders, {x + end * 1.50f, 0.56f, z}, {0.16f, 0.76f, 1.30f}, ink);
    }
    solid(colliders, {x, 0.99f, z}, {3.45f, 0.14f, 1.53f}, bronze);
    if (studio) {
        for (int piece = 0; piece < 3; ++piece) {
            MatrixFrame sample;
            glTranslatef(x + (piece - 1) * 0.83f, 1.06f, z);
            glScalef(0.37f, 0.26f + piece * 0.12f, 0.37f);
            ceramicVessel();
        }
    } else {
        for (int print = 0; print < 3; ++print) {
            MatrixFrame proof;
            glTranslatef(x + (print - 1) * 0.91f, 1.09f, z);
            glRotatef((print - 1) * 16.0f, 0, 1, 0);
            block({}, {0.72f, 0.06f, 1.02f}, porcelain);
            block({0.11f, 0.035f, 0.16f}, {0.36f, 0.015f, 0.62f}, print == 1 ? clay : teal);
            block({-0.14f, 0.052f, -0.09f}, {0.29f, 0.012f, 0.48f}, amber);
        }
    }
}

void pavilion(const Colliders& site, const Placement& pose, bool studio) {
    MatrixFrame building;
    pose.apply();
    const Colliders walls = site.inside(pose);
    const Vec accent = studio ? teal : clay;
    const float skew = studio ? -0.23f : 0.23f;

    solid(walls, {0, kFloor * 0.5f, 1.00f}, {18.0f, kFloor, 18.2f}, limestone);
    solid(walls, {0, 2.34f, -7.15f}, {17.3f, 4.58f, 0.36f}, accent);
    for (const float side : {-1.0f, 1.0f}) {
        solid(walls, {side * 8.50f, 2.34f, 0.0f}, {0.42f, 4.58f, 14.5f}, accent);
        solid(walls, {side * 5.40f, 2.18f, 7.18f}, {6.20f, 4.26f, 0.40f}, accent);
        solid(walls, {side * 6.0f + skew * 9.2f, 2.33f, 9.2f}, {0.24f, 4.30f, 0.24f}, ink);
        block({side * 5.40f, 2.0f, 7.40f}, {5.38f, 2.83f, 0.08f}, studio ? glaze : bronze);
        for (int upright = 0; upright < 5; ++upright) {
            block({side * (3.05f + upright * 1.18f), 2.0f, 7.53f}, {0.12f, 2.97f, 0.23f}, porcelain);
        }
    }

    block({0, 3.89f, 7.20f}, {5.0f, 1.02f, 0.50f}, ink);
    block({0, 3.54f, 7.46f}, {4.5f, 0.08f, 0.11f}, amber);
    for (const float offset : {-0.58f, 0.0f, 0.58f}) {
        MatrixFrame emblem;
        glTranslatef(offset, 3.95f, 7.5f);
        glRotatef(studio ? 45.0f : -24.0f, 0, 0, 1);
        block({}, {0.21f, studio ? 0.21f : 0.36f, 0.10f}, porcelain);
    }
    block({0, 4.62f, -0.12f}, {17.62f, 0.30f, 15.08f}, porcelain);
    if (studio) {
        MatrixFrame roof;
        glTranslatef(0, 4.77f, -0.10f);
        glScalef(17.40f, 1.32f, 14.73f);
        foldedRoof(glaze);
    } else {
        for (int fin = 0; fin < 11; ++fin) {
            block({(fin - 5) * 1.48f, 4.92f + 0.045f * (fin % 3), 0.0f},
                  {0.39f, 0.37f, 14.7f}, clay);
        }
    }
    pavilionCanopy(accent, skew);

    for (int art = -2; art <= 2; ++art) {
        display({{art * 2.90f, 1.75f, -6.95f}, 0, Vec{0.91f}}, (art + 6 + studio) % 4);
    }
    for (const float side : {-1.0f, 1.0f}) {
        for (int row = -1; row <= 1; ++row) {
            display({{side * 8.27f, 1.68f, row * 3.45f}, -side * 90.0f, {0.93f, 0.98f, 0.95f}},
                    (row + 3 + studio) % 4);
        }
        solid(walls, {side * 3.6f, 0.48f, -2.65f}, {2.0f, 0.60f, 2.38f}, accent);
        MatrixFrame object;
        glTranslatef(side * 3.6f, 0.78f, -2.65f);
        glScalef(0.64f, 0.66f, 0.64f);
        ceramicVessel();
    }
    workbench(walls, studio);
}

void ribbonCourt(const Colliders& site) {
    MatrixFrame court;
    kRibbonCourt.apply();
    const Colliders plinth = site.inside(kRibbonCourt);

    medallion(0, 0.066f, 0, 12.3f, sand, 56);
    medallion(0, 0.072f, 0, 12.16f, porcelain, 56);
    medallion(0, 0.078f, 0, 11.83f, bronze, 56);
    medallion(0, 0.084f, 0, 11.74f, limestone * 0.91f, 56);
    for (int spoke = 0; spoke < 12; ++spoke) {
        MatrixFrame grout;
        glRotatef(spoke * 30.0f, 0, 1, 0);
        surface(0, 0.089f, 8.12f, 0.085f, 7.14f, bronze);
    }

    solid(plinth, {0, 0.26f, 0}, {12.3f, 0.35f, 4.95f}, ink);
    solid(plinth, {0, 0.52f, 0}, {11.8f, 0.23f, 4.48f}, limestone);
    block({0, 0.66f, 0}, {11.6f, 0.055f, 4.29f}, bronze);
    block({0, 0.37f, 2.49f}, {2.0f, 0.21f, 0.063f}, bronze);
    block({0, 0.37f, 2.53f}, {1.65f, 0.04f, 0.036f}, ink);
    for (const float side : {-1.0f, 1.0f}) {
        block({side * 1.9f, 0.96f, 0.11f}, {0.49f, 0.58f, 0.90f}, ink);
    }
    MatrixFrame sculpture;
    glTranslatef(0.0f, 0.82f, 0.0f);
    glRotatef(-12.0f, 0, 1, 0);
    ribbon();
}

void basin(const Colliders& site, float x, float z) {
    constexpr float width = 13.0f;
    constexpr float depth = 15.0f;
    solid(site, {x, 0.21f, z}, {width, 0.42f, depth}, teal);
    surface(x, 0.432f, z, width - 0.50f, depth - 0.50f, glaze);
    for (const float side : {-1.0f, 1.0f}) {
        block({x + side * (width - 0.25f) * 0.5f, 0.455f, z}, {0.25f, 0.14f, depth}, porcelain);
        block({x, 0.455f, z + side * (depth - 0.25f) * 0.5f}, {width - 0.50f, 0.14f, 0.25f}, porcelain);
    }
    for (int stripe = -3; stripe <= 3; ++stripe) {
        surface(x + 0.32f * stripe, 0.438f, z + 1.76f * stripe, 9.2f - 0.42f * std::abs(stripe),
                0.035f, porcelain * 0.76f);
    }
    for (const float side : {-1.0f, 1.0f}) {
        medallion(x + side * 2.80f, 0.445f, z - side * 3.7f, 1.15f, ink, 18);
        MatrixFrame vessel;
        glTranslatef(x + side * 2.80f, 0.445f, z - side * 3.7f);
        glScalef(0.92f, 1.28f, 0.92f);
        ceramicVessel();
    }
}

void outdoorExhibits(const Colliders& site) {
    constexpr std::array<Placement, 6> displays{{
        {{-12.9f, 0.06f, 35.0f}, 17, {1.17f, 1.10f, 1}},
        {{12.9f, 0.06f, 35.0f}, -17, {1.17f, 1.10f, 1}},
        {{-12.9f, 0.06f, 12.0f}, 32, {1, 1, 1}},
        {{12.9f, 0.06f, 12.0f}, -32, {1, 1, 1}},
        {{-10.2f, 0.06f, -1.0f}, 11, {1.06f, 1.0f, 1}},
        {{10.2f, 0.06f, -1.0f}, -11, {1.06f, 1.0f, 1}},
    }};
    for (std::size_t i = 0; i < displays.size(); ++i) {
        MatrixFrame frame;
        displays[i].apply();
        const Colliders stand = site.inside(displays[i]);
        solid(stand, {0, 0.53f, -0.14f}, {2.33f, 1.06f, 0.43f}, teal);
        block({0, 1.22f, -0.14f}, {2.32f, 1.71f, 0.30f}, ink);
        display({{0, 1.44f, 0.025f}, 0, Vec{0.98f}}, static_cast<int>(i % 4));
        block({0.70f, 0.49f, 0.084f}, {0.34f, 0.13f, 0.027f}, amber);
    }
}

void furniture(const PlotInfo& plot, const Colliders& site) {
    constexpr std::array<Placement, 8> seats{{
        {{-15.0f, kTerrace, 28.7f}, 70, Vec{1.0f}}, {{15.0f, kTerrace, 28.7f}, -70, Vec{1.0f}},
        {{-19.4f, kTerrace, 18.8f}, 0, Vec{1.08f}}, {{19.4f, kTerrace, 18.8f}, 0, Vec{1.08f}},
        {{-18.9f, kTerrace, -5.1f}, 14, Vec{1.12f}}, {{18.9f, kTerrace, -5.1f}, -14, Vec{1.12f}},
        {{-12.1f, kTerrace, -43.2f}, 170, Vec{1.15f}}, {{12.1f, kTerrace, -43.2f}, 190, Vec{1.15f}},
    }};
    for (const Placement& pose : seats) {
        MatrixFrame frame;
        pose.apply();
        seat();
        site.inside(pose).box({0, 0.30f, 0}, {2.72f, 0.58f, 0.72f});
    }
    for (const float side : {-1.0f, 1.0f}) {
        for (int row = 0; row < 7; ++row) {
            const float z = plot.depth * 0.5f - 4.3f - row * 8.3f;
            const float x = side * (row < 2 ? 6.30f : 16.10f);
            const Placement pose{{x, 0.055f, z}, side * row * 12.0f, {1, 1.0f + 0.14f * (row % 3), 1}};
            MatrixFrame frame;
            pose.apply();
            bollard();
            site.inside(pose).box({0, 0.41f, 0}, {0.26f, 0.82f, 0.26f});
        }
    }
}

void gardens(const PlotInfo& plot, const Colliders& site) {
    const float edge = std::min(plot.width * 0.5f - 4.4f, 35.6f);
    struct TreeBed {
        float inset;
        float z;
    };
    constexpr std::array<TreeBed, 6> treeBeds{{
        {0.0f, 41.7f}, {0.0f, 22.33f}, {0.0f, -5.55f},
        {9.7f, -6.8f},  // Lawn between the hall terrace and the pavilions.
        {0.0f, -31.3f}, {10.0f, -45.8f},
    }};
    for (const float side : {-1.0f, 1.0f}) {
        for (std::size_t i = 0; i < treeBeds.size(); ++i) {
            const float x = side * (edge - treeBeds[i].inset);
            const float z = treeBeds[i].z;
            const float skew = side * (13.0f + 24.0f * static_cast<float>(i));
            solid(site, {x, 0.24f, z}, {5.2f, 0.48f, 4.1f}, i % 2 ? limestone : clay);
            surface(x, 0.487f, z, 4.93f, 3.83f, olive * 0.75f);
            for (const float plant : {-1.15f, 1.15f}) {
                const bool taller = plant * side > 0;
                const float scale = (taller ? 1.0f : 0.89f) - 0.04f * (i % 3);
                const Placement pose{{x + plant, 0.49f, z + 0.26f * plant}, skew + 41.0f * plant,
                                     Vec{scale}};
                medallion(pose.position.x, 0.489f, pose.position.z, 0.51f * scale,
                          {0.34f, 0.28f, 0.19f}, 12);
                MatrixFrame tree;
                pose.apply();
                const auto foliage = taller == (i % 2 == 0) ? Foliage::Copper : Foliage::Sage;
                gardenTree(foliage, taller ? 0.88f : -0.72f);
            }
        }
        constexpr std::array<glm::vec2, 6> beds{{
            {9.0f, 44.0f}, {19.8f, 44.9f}, {30.6f, 45.8f},
            {24.7f, 39.9f}, {29.0f, 21.25f}, {14.9f, -45.5f},
        }};
        for (const auto& bed : beds) {
            const float x = side * bed.x;
            const float z = bed.y;
            solid(site, {x, 0.18f, z}, {5.8f, 0.36f, 2.3f}, clay);
            surface(x, 0.366f, z, 5.54f, 2.03f, olive * 0.78f);
            for (int blade = 0; blade < 9; ++blade) {
                MatrixFrame grass;
                glTranslatef(x + (blade - 4) * 0.54f, 0.36f, z + (blade % 2 ? 0.32f : -0.29f));
                glRotatef(static_cast<float>(blade * 41), 0, 1, 0);
                glRotatef(17.0f, 0, 0, 1);
                color(blade % 3 == 0 ? amber : olive);
                shapes::cone(0.12f, 0.54f + 0.12f * (blade % 3), 4);
            }
        }
    }
}

void drawSite(const PlotInfo& plot, Context* context) {
    const Colliders colliders(context);
    grounds(plot);
    exhibitionHall(colliders);
    pavilion(colliders, kPrintRoom, false);
    pavilion(colliders, kStudio, true);
    ribbonCourt(colliders);
    basin(colliders, -25.7f, 30.8f);
    basin(colliders, 25.7f, 30.8f);
    outdoorExhibits(colliders);
    furniture(plot, colliders);
    gardens(plot, colliders);
}

}  // namespace

class FoldGallery final : public Zone {
public:
    ~FoldGallery() override {
        if (scenery_) glDeleteLists(scenery_, 1);
    }

    void init(Context& context) override {
        scenery_ = glGenLists(1);
        if (scenery_) glNewList(scenery_, GL_COMPILE);
        drawSite(context.plot(), &context);
        if (scenery_) glEndList();
    }

    void draw(const Context& context) const override {
        if (scenery_) glCallList(scenery_);
        else drawSite(context.plot(), nullptr);
    }

private:
    GLuint scenery_ = 0;
};

}  // namespace team06

CITYLAB_REGISTER_ZONE(team06::FoldGallery);
