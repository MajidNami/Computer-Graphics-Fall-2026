#include "BookDelivery.h"

#include "common/Colors.h"
#include "common/Drawing.h"

#include <citylab/CityLab.h>

#include <cmath>
#include <stdexcept>

namespace team03 {
namespace {

constexpr double Pi = 3.14159265358979323846;
constexpr double SpeedMetresPerSecond = 1.4;
constexpr float WheelRadius = 0.19f;
constexpr float WheelWidth = 0.105f;
constexpr float WheelOffsetX = 0.40f;
constexpr float WheelOffsetZ = 0.45f;
constexpr float CourtWest = -8.25f;
constexpr float CourtEast = 8.50f;
constexpr float CourtHalfDepth = 6.85f;
constexpr float FenceThickness = 0.11f;
constexpr float FenceHeight = 0.76f;
constexpr float BaseHeight = 0.018f;
constexpr float LaneHeight = 0.027f;
constexpr float OverlayHeight = 0.19f;
constexpr float LaneHalfWidth = 0.68f;
constexpr int RenderIntervals = 16;

constexpr Color CourtColor{0.65f, 0.63f, 0.59f};
constexpr Color LaneColor{0.44f, 0.48f, 0.47f};
constexpr Color CartTeal{0.14f, 0.49f, 0.47f};
constexpr Color Gold{0.90f, 0.72f, 0.31f};
constexpr Color Rubber{0.16f, 0.18f, 0.20f};

void box(const Vec3& center, const Vec3& size, const Color& color) {
    Transform transform;
    transform.position = center;
    transform.scale = size;
    drawing::drawBox(transform, color);
}

void vertex(const glm::vec2& point, float height) {
    glVertex3f(point.x, height, point.y);
}

void relocateGardenBeds(const Vec3& court, std::vector<GardenBed>& gardens) {
    for (auto& bed : gardens) {
        const float localX = bed.position.x - court.x;
        const float localZ = bed.position.z - court.z;
        if (localX + GardenBedHalfSize >= CourtWest && localX - GardenBedHalfSize <= CourtEast &&
            std::abs(localZ) <= CourtHalfDepth + GardenBedHalfSize) {
            // Retain every tree and its scale in the two lawn rows beside the court.
            bed.position.z = court.z + (localZ < 0.0f ? -17.0f : 13.0f);
        }
    }
}

void registerFence(citylab::Context& context, const Vec3& court) {
    constexpr float HalfThickness = FenceThickness * 0.5f;
    for (float x : {CourtWest, CourtEast}) {
        context.addCollider({court.x + x - HalfThickness, 0.0f, court.z - CourtHalfDepth},
                            {court.x + x + HalfThickness, FenceHeight, court.z + CourtHalfDepth});
    }
    for (float z : {-CourtHalfDepth, CourtHalfDepth}) {
        context.addCollider({court.x + CourtWest, 0.0f, court.z + z - HalfThickness},
                            {court.x + CourtEast, FenceHeight, court.z + z + HalfThickness});
    }
}

void drawFence() {
    constexpr float LengthX = CourtEast - CourtWest;
    constexpr float CenterX = (CourtEast + CourtWest) * 0.5f;
    constexpr float RailY = FenceHeight - 0.07f;
    for (float x : {CourtWest, CourtEast}) {
        box({x, RailY, 0.0f}, {FenceThickness, 0.12f, CourtHalfDepth * 2.0f}, colors::DarkWood);
        for (float z : {-CourtHalfDepth, 0.0f, CourtHalfDepth}) {
            box({x, FenceHeight * 0.5f, z}, {0.17f, FenceHeight, 0.17f}, colors::Metal);
        }
    }
    for (float z : {-CourtHalfDepth, CourtHalfDepth}) {
        box({CenterX, RailY, z}, {LengthX, 0.12f, FenceThickness}, colors::DarkWood);
        box({CenterX, FenceHeight * 0.5f, z}, {0.17f, FenceHeight, 0.17f}, colors::Metal);
    }
}

void drawCartBody() {
    box({0.0f, 0.32f, 0.0f}, {0.76f, 0.25f, 1.28f}, CartTeal);
    box({0.0f, 0.485f, -0.02f}, {0.76f, 0.08f, 1.12f}, colors::LightWood);
    box({0.0f, 0.575f, 0.56f}, {0.63f, 0.18f, 0.13f}, colors::Metal);
    box({0.0f, 0.295f, -0.665f}, {0.60f, 0.11f, 0.06f}, colors::Metal);
    for (float side : {-1.0f, 1.0f}) {
        box({side * 0.365f, 0.555f, -0.02f}, {0.043f, 0.10f, 1.06f}, colors::DarkWood);
        box({side * 0.235f, 0.585f, 0.635f}, {0.12f, 0.075f, 0.020f}, Gold);
    }
    // Each stack exposes its paper block and a differently sized cover.
    box({-0.18f, 0.575f, -0.22f}, {0.24f, 0.10f, 0.31f}, colors::Paper);
    box({-0.18f, 0.63f, -0.22f}, {0.255f, 0.02f, 0.324f}, Gold);
    box({0.09f, 0.59f, 0.07f}, {0.28f, 0.13f, 0.35f}, colors::Paper);
    box({0.09f, 0.66f, 0.07f}, {0.294f, 0.02f, 0.365f}, CartTeal);
}

void drawWheelMesh() {
    drawing::setColor(Rubber);
    glTranslatef(0.0f, -WheelWidth * 0.5f, 0.0f);
    citylab::shapes::cylinder(WheelRadius, WheelWidth, 10);
    drawing::setColor(Gold);
    glTranslatef(0.0f, WheelWidth + 0.002f, 0.0f);
    citylab::shapes::disk(0.09f, 10);
}

}  // namespace

BookDelivery::~BookDelivery() {
    if (meshes_ != 0) {
        glDeleteLists(meshes_, 2);
    }
}

void BookDelivery::init(const SceneLayout& layout, citylab::Context& context, std::vector<GardenBed>& gardens) {
    court_ = {-layout.halfWidth + 10.0f, 0.0f, -0.23f * layout.depth};
    relocateGardenBeds(court_, gardens);
    registerFence(context, court_);
    route_.init();

    meshes_ = glGenLists(2);
    if (meshes_ == 0) {
        throw std::runtime_error("Failed to create book delivery model lists");
    }
    glNewList(meshes_, GL_COMPILE);
    drawCartBody();
    glEndList();
    glNewList(meshes_ + 1, GL_COMPILE);
    drawWheelMesh();
    glEndList();
    reset();
}

void BookDelivery::queueOverlayToggle() {
    overlayToggleQueued_ = !overlayToggleQueued_;
}

void BookDelivery::update(double seconds) {
    const double distance = SpeedMetresPerSecond * seconds;
    pose_ = route_.sampleAtDistance(distance);
    yawDegrees_ = static_cast<float>(std::atan2(pose_.tangent.x, pose_.tangent.y) * 180.0 / Pi);
    wheelDegrees_ = static_cast<float>(std::fmod(distance * 180.0 / (Pi * WheelRadius), 360.0));
    if (overlayToggleQueued_) {
        overlayVisible_ = !overlayVisible_;
        overlayToggleQueued_ = false;
    }
}

void BookDelivery::reset() {
    overlayVisible_ = false;
    overlayToggleQueued_ = false;
    update(0.0);
}

void BookDelivery::drawStatic() const {
    glPushMatrix();
    glTranslatef(court_.x, court_.y, court_.z);
    glPushMatrix();
    glTranslatef((CourtWest + CourtEast) * 0.5f, BaseHeight, 0.0f);
    drawing::setColor(CourtColor);
    citylab::shapes::plane(CourtEast - CourtWest, CourtHalfDepth * 2.0f);
    glPopMatrix();

    drawing::setColor(LaneColor);
    glNormal3f(0.0f, 1.0f, 0.0f);
    glBegin(GL_QUAD_STRIP);
    for (const auto& segment : route_.segments()) {
        for (int step = 0; step < RenderIntervals; ++step) {
            const float u = static_cast<float>(step) / RenderIntervals;
            const glm::vec2 center = segment.point(u);
            const glm::vec2 direction = glm::normalize(segment.derivative(u));
            const glm::vec2 side = LaneHalfWidth * glm::vec2{direction.y, -direction.x};
            vertex(center + side, LaneHeight);
            vertex(center - side, LaneHeight);
        }
    }
    const auto& first = route_.segments().front();
    const auto direction = glm::normalize(first.derivative(0.0f));
    const glm::vec2 side = LaneHalfWidth * glm::vec2{direction.y, -direction.x};
    vertex(first.control.front() + side, LaneHeight);
    vertex(first.control.front() - side, LaneHeight);
    glEnd();
    drawFence();
    glPopMatrix();
}

void BookDelivery::drawDynamic() const {
    glPushMatrix();
    glTranslatef(court_.x + pose_.point.x, LaneHeight, court_.z + pose_.point.y);
    glRotatef(yawDegrees_, 0.0f, 1.0f, 0.0f);
    glCallList(meshes_);
    for (float side : {-1.0f, 1.0f}) {
        for (float axle : {-WheelOffsetZ, WheelOffsetZ}) {
            glPushMatrix();
            glTranslatef(side * WheelOffsetX, WheelRadius, axle);
            glRotatef(wheelDegrees_, 1.0f, 0.0f, 0.0f);
            glRotatef(-side * 90.0f, 0.0f, 0.0f, 1.0f);
            glCallList(meshes_ + 1);
            glPopMatrix();
        }
    }
    glPopMatrix();
}

void BookDelivery::drawOverlay() const {
    if (!overlayVisible_) {
        return;
    }
    glPushMatrix();
    glTranslatef(court_.x, 0.0f, court_.z);
    glPushAttrib(GL_CURRENT_BIT | GL_LINE_BIT | GL_POINT_BIT);
    glNormal3f(0.0f, 1.0f, 0.0f);
    glLineWidth(2.0f);
    drawing::setColor(colors::White);
    glBegin(GL_LINE_STRIP);
    for (const auto& segment : route_.segments()) {
        for (int step = 0; step < RenderIntervals; ++step) {
            vertex(segment.point(static_cast<float>(step) / RenderIntervals), OverlayHeight);
        }
    }
    vertex(route_.segments().front().control.front(), OverlayHeight);
    glEnd();

    drawing::setColor(Gold);
    for (const auto& segment : route_.segments()) {
        glBegin(GL_LINE_STRIP);
        for (const auto& point : segment.control) {
            vertex(point, OverlayHeight);
        }
        glEnd();
    }
    glPointSize(7.0f);
    glBegin(GL_POINTS);
    for (const auto& segment : route_.segments()) {
        for (const auto& point : segment.control) {
            vertex(point, OverlayHeight);
        }
    }
    glEnd();

    const glm::vec2 midpoint = route_.segments().front().point(0.5f);
    glTranslatef(midpoint.x, OverlayHeight, midpoint.y);
    drawing::setColor({0.92f, 0.36f, 0.24f});
    drawing::drawSphere(0.12f, 8, 4);
    glPopAttrib();
    glPopMatrix();
}

}  // namespace team03
