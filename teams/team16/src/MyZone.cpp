
#include <citylab/CityLab.h>
#include <array>
#include <cmath>
#include <vector>
#include "stations/Station.h"
#include "cable_car/Tower.h"
#include "cable_car/Terminal.h"
#include "cable_car/Cable.h"
#include "cable_car/Cabin.h"

namespace team16 {
using namespace citylab;

namespace {

struct Point3 {
    float x;
    float y;
    float z;
};

struct CubicBezier {
    Point3 p0;
    Point3 p1;
    Point3 p2;
    Point3 p3;
};

constexpr float CABLE_X = 5.2f;
constexpr float LOWER_Z = 21.0f;
constexpr float UPPER_Z = -33.0f;
constexpr float TOWER_1_Z = 4.0f;
constexpr float TOWER_2_Z = -16.0f;
constexpr float LOWER_Y = 13.25f;
constexpr float TOWER_Y = 15.65f;
constexpr float TURN_CONTROL = 0.55228475f * CABLE_X;
constexpr float CONTROL_STEP = TURN_CONTROL;
constexpr int ARC_SAMPLES = 64;
constexpr float CABIN_SPEED = 5.0f; // metres per second

Point3 bezierPoint(const CubicBezier& curve, float t) {
    const float u = 1.0f - t;
    const float uu = u * u;
    const float tt = t * t;
    return {
        uu * u * curve.p0.x + 3.0f * uu * t * curve.p1.x
            + 3.0f * u * tt * curve.p2.x + tt * t * curve.p3.x,
        uu * u * curve.p0.y + 3.0f * uu * t * curve.p1.y
            + 3.0f * u * tt * curve.p2.y + tt * t * curve.p3.y,
        uu * u * curve.p0.z + 3.0f * uu * t * curve.p1.z
            + 3.0f * u * tt * curve.p2.z + tt * t * curve.p3.z
    };
}

Point3 bezierTangent(const CubicBezier& curve, float t) {
    const float u = 1.0f - t;
    return {
        3.0f * u * u * (curve.p1.x - curve.p0.x)
            + 6.0f * u * t * (curve.p2.x - curve.p1.x)
            + 3.0f * t * t * (curve.p3.x - curve.p2.x),
        3.0f * u * u * (curve.p1.y - curve.p0.y)
            + 6.0f * u * t * (curve.p2.y - curve.p1.y)
            + 3.0f * t * t * (curve.p3.y - curve.p2.y),
        3.0f * u * u * (curve.p1.z - curve.p0.z)
            + 6.0f * u * t * (curve.p2.z - curve.p1.z)
            + 3.0f * t * t * (curve.p3.z - curve.p2.z)
    };
}

CubicBezier straightSpan(float x, float y0, float z0,
                         float y1, float z1) {
    const float direction = (z1 >= z0) ? 1.0f : -1.0f;
    return {
        {x, y0, z0},
        {x, y0, z0 + direction * CONTROL_STEP},
        {x, y1, z1 - direction * CONTROL_STEP},
        {x, y1, z1}
    };
}

const std::array<CubicBezier, 10>& cableRoute() {
    static const std::array<CubicBezier, 10> route = {{
        straightSpan(-CABLE_X, LOWER_Y, LOWER_Z, TOWER_Y, TOWER_1_Z),
        straightSpan(-CABLE_X, TOWER_Y, TOWER_1_Z, TOWER_Y, TOWER_2_Z),
        straightSpan(-CABLE_X, TOWER_Y, TOWER_2_Z, LOWER_Y, UPPER_Z),
        // Upper terminal: two cubic quarter-turns along the -Z semicircle.
        {{-CABLE_X, LOWER_Y, UPPER_Z},
         {-CABLE_X, LOWER_Y, UPPER_Z - TURN_CONTROL},
         {-TURN_CONTROL, LOWER_Y, UPPER_Z - CABLE_X},
         {0.0f, LOWER_Y, UPPER_Z - CABLE_X}},
        {{0.0f, LOWER_Y, UPPER_Z - CABLE_X},
         {TURN_CONTROL, LOWER_Y, UPPER_Z - CABLE_X},
         {CABLE_X, LOWER_Y, UPPER_Z - TURN_CONTROL},
         {CABLE_X, LOWER_Y, UPPER_Z}},
        straightSpan(CABLE_X, LOWER_Y, UPPER_Z, TOWER_Y, TOWER_2_Z),
        straightSpan(CABLE_X, TOWER_Y, TOWER_2_Z, TOWER_Y, TOWER_1_Z),
        straightSpan(CABLE_X, TOWER_Y, TOWER_1_Z, LOWER_Y, LOWER_Z),
        // Lower terminal: return along the +Z semicircle and close the loop.
        {{CABLE_X, LOWER_Y, LOWER_Z},
         {CABLE_X, LOWER_Y, LOWER_Z + TURN_CONTROL},
         {TURN_CONTROL, LOWER_Y, LOWER_Z + CABLE_X},
         {0.0f, LOWER_Y, LOWER_Z + CABLE_X}},
        {{0.0f, LOWER_Y, LOWER_Z + CABLE_X},
         {-TURN_CONTROL, LOWER_Y, LOWER_Z + CABLE_X},
         {-CABLE_X, LOWER_Y, LOWER_Z + TURN_CONTROL},
         {-CABLE_X, LOWER_Y, LOWER_Z}}
    }};
    return route;
}

struct ArcSample {
    float t;
    float distance;
};

struct SegmentTable {
    std::vector<ArcSample> samples;
    float startDistance = 0.0f;
    float length = 0.0f;
};

struct RouteTable {
    std::array<SegmentTable, 10> segments;
    float length = 0.0f;
};

const RouteTable& cableRouteTable() {
    static const RouteTable table = [] {
        RouteTable result;
        const auto& route = cableRoute();
        for (std::size_t segment = 0; segment < route.size(); ++segment) {
            SegmentTable& part = result.segments[segment];
            part.startDistance = result.length;
            Point3 previous = bezierPoint(route[segment], 0.0f);
            part.samples.push_back({0.0f, 0.0f});
            for (int i = 1; i <= ARC_SAMPLES; ++i) {
                const float t = static_cast<float>(i) / ARC_SAMPLES;
                const Point3 point = bezierPoint(route[segment], t);
                const float dx = point.x - previous.x;
                const float dy = point.y - previous.y;
                const float dz = point.z - previous.z;
                part.length += std::sqrt(dx * dx + dy * dy + dz * dz);
                part.samples.push_back({t, part.length});
                previous = point;
            }
            result.length += part.length;
        }
        return result;
    }();
    return table;
}

struct RoutePosition {
    Point3 point;
    Point3 tangent;
};

RoutePosition sampleCableRoute(float distance) {
    const RouteTable& table = cableRouteTable();
    distance = std::fmod(distance, table.length);
    if (distance < 0.0f) {
        distance += table.length;
    }

    std::size_t segment = 0;
    while (segment + 1 < table.segments.size()
           && distance >= table.segments[segment].startDistance
               + table.segments[segment].length) {
        ++segment;
    }

    const SegmentTable& part = table.segments[segment];
    const float localDistance = distance - part.startDistance;
    std::size_t sample = 1;
    while (sample < part.samples.size()
           && part.samples[sample].distance < localDistance) {
        ++sample;
    }
    if (sample >= part.samples.size()) {
        sample = part.samples.size() - 1;
    }
    const ArcSample& before = part.samples[sample - 1];
    const ArcSample& after = part.samples[sample];
    const float span = after.distance - before.distance;
    const float fraction = (span > 0.0f)
        ? (localDistance - before.distance) / span : 0.0f;
    const float t = before.t + (after.t - before.t) * fraction;
    const CubicBezier& curve = cableRoute()[segment];
    return {bezierPoint(curve, t), bezierTangent(curve, t)};
}

float cableRouteLength() {
    return cableRouteTable().length;
}

void drawCableRouteAndControls() {
    glPushAttrib(GL_ENABLE_BIT | GL_LINE_BIT | GL_POINT_BIT | GL_CURRENT_BIT);
    glDisable(GL_LIGHTING);
    glLineWidth(2.0f);
    glColor3f(0.95f, 0.86f, 0.25f);
    for (const CubicBezier& curve : cableRoute()) {
        glBegin(GL_LINE_STRIP);
        for (int i = 0; i <= 32; ++i) {
            const Point3 p = bezierPoint(curve, static_cast<float>(i) / 32.0f);
            glVertex3f(p.x, p.y, p.z);
        }
        glEnd();

        glColor3f(0.3f, 0.85f, 1.0f);
        glBegin(GL_LINE_STRIP);
        glVertex3f(curve.p0.x, curve.p0.y, curve.p0.z);
        glVertex3f(curve.p1.x, curve.p1.y, curve.p1.z);
        glVertex3f(curve.p2.x, curve.p2.y, curve.p2.z);
        glVertex3f(curve.p3.x, curve.p3.y, curve.p3.z);
        glEnd();
        glColor3f(0.95f, 0.86f, 0.25f);
    }
    glPointSize(7.0f);
    glColor3f(1.0f, 0.35f, 0.2f);
    glBegin(GL_POINTS);
    for (const CubicBezier& curve : cableRoute()) {
        for (const Point3 p : {curve.p0, curve.p1, curve.p2, curve.p3}) {
            glVertex3f(p.x, p.y, p.z);
        }
    }
    glEnd();
    glPopAttrib();
}

} // namespace

class MyZone : public Zone {
public:
    void init(Context& ctx) override {
        scenery_ = glGenLists(1);

        glNewList(scenery_, GL_COMPILE);
        drawScenery(ctx.plot());
        glEndList();

        ctx.log("Cable car station layout initialized on plot " + ctx.plot().id);
    }

    void update(const Frame& frame) override {
        // Advance the continuous cable loop in metres, independent of frame rate.
        cabinDistance_ = std::fmod(
            cabinDistance_ + CABIN_SPEED * frame.dt, cableRouteLength());
        if (cabinDistance_ < 0.0f) {
            cabinDistance_ += cableRouteLength();
        }
    }

    void draw(const Context&) const override {
        if (scenery_ != 0) {
            glCallList(scenery_);
        }

        const float spacing = cableRouteLength() / 6.0f;
        for (int i = 0; i < 6; ++i) {
            const RoutePosition position = sampleCableRoute(
                cabinDistance_ + spacing * i);
            const float yaw = std::atan2(position.tangent.x,
                                         position.tangent.z)
                * 180.0f / 3.14159265f;
            Cabin cabin(position.point.x, position.point.z,
                        position.point.y, yaw);
            cabin.draw();
        }

        if (showCableRoute_) {
            drawCableRouteAndControls();
        }
    }

    void reset() override {
        cabinDistance_ = 0.0f;
        showCableRoute_ = false;
    }

    void onKey(int key) override {
        if (key == 'c') {
            showCableRoute_ = !showCableRoute_;
        }
    }

private:
    // Draw a horizontal rectangular surface.
    void drawRect(float x, float z, float width, float depth, float y = 0.02f) const {
        glPushMatrix();
        glTranslatef(x, y, z);
        shapes::plane(width, depth);
        glPopMatrix();
    }

    // Draw a curved pedestrian path (circular arc).
    void drawCurvedPath(float cx, float cz, float radius, float width, float startAngle, float endAngle) const {
        const int segments = 24;

        glBegin(GL_QUAD_STRIP);

        for (int i = 0; i <= segments; ++i) {
            float t = static_cast<float>(i) / segments;
            float angle = (startAngle + t * (endAngle - startAngle)) * 3.14159265f / 180.0f;

            float cosA = cosf(angle);
            float sinA = sinf(angle);

            float outerRadius = radius + width / 2.0f;
            float innerRadius = radius - width / 2.0f;

            glVertex3f(cx + outerRadius * cosA, 0.045f, cz + outerRadius * sinA);

            glVertex3f(cx + innerRadius * cosA, 0.045f, cz + innerRadius * sinA);
        }

        glEnd();
    }

    

    // Draw all building footprints.
    void drawStructures() const {
        // Lower station - right: Control and maintenance
        // Center: (18, 23)
        // Size: 12 x 10
        glColor3f(0.25f, 0.43f, 0.62f);
        drawRect(18.0f, 23.0f, 12.0f, 10.0f, 0.06f);

        // Lower station - left: Restrooms
        // Center: (-17, 23)
        // Size: 8 x 8
        glColor3f(0.35f, 0.59f, 0.68f);
        drawRect(-17.0f, 23.0f, 8.0f, 8.0f, 0.06f);

        // Upper station - left: Control and maintenance
        // Center: (-18, -30)
        // Size: 12 x 10
        glColor3f(0.25f, 0.43f, 0.62f);
        drawRect(-18.0f, -35.0f, 12.0f, 10.0f, 0.06f);

        // Upper station - right: Restaurant
        // Center: (18, -30)
        // Size: 12 x 10
        glColor3f(0.72f, 0.48f, 0.25f);
        drawRect(18.0f, -35.0f, 12.0f, 10.0f, 0.06f);
    }

    // Draw tower base markers.
    void drawTowerBases() const {
        glColor3f(0.78f, 0.22f, 0.18f);

        // Tower 1
        drawRect(0.0f, 4.0f, 3.0f, 3.0f, 0.07f);

        // Tower 2
        drawRect(0.0f, -16.0f, 3.0f, 3.0f, 0.07f);
    }

    // Draw waiting area and entrance marker.
    void drawPublicAreas() const {
        // Waiting area
        glColor3f(0.82f, 0.76f, 0.62f);
        drawRect(0.0f, 37.0f, 24.0f, 10.0f, 0.03f);

        // Entrance landmark marker
        glColor3f(0.95f, 0.75f, 0.15f);
        drawRect(12.0f, 42.0f, 3.0f, 3.0f, 0.07f);
    }

    // Draw pedestrian paths.

    void drawPaths() const {
        glColor3f(0.68f, 0.68f, 0.65f);

        // =====================================
        // 1. MAIN ENTRANCE PATH
        // =====================================

        // Entrance to waiting area
        drawRect(0.0f, 43.0f, 4.0f, 14.0f, 0.04f);

        // Waiting area to lower station
        drawRect(0.0f, 30.75f, 3.0f, 3.5f, 0.04f);

        // 2. SIDE PERIMETER WALKWAYS

        // Left perimeter walkway
        drawRect(-30.0f, 5.75f, 2.0f, 58.5f, 0.04f);

        // Right perimeter walkway
        drawRect(30.0f, 5.75f, 2.0f, 58.5f, 0.04f);

        // =====================================
        // 3. WAITING AREA SIDE CONNECTIONS
        // =====================================

        // Left and right horizontal paths
        drawRect(-19.0f, 37.0f, 18.0f, 2.0f, 0.04f);
        drawRect(19.0f, 37.0f, 18.0f, 2.0f, 0.04f);

        // Existing curved corners - unchanged
        drawCurvedPath(-28.0f, 35.0f, 2.0f, 2.0f, 90.0f, 180.0f);

        drawCurvedPath(28.0f, 35.0f, 2.0f, 2.0f, 90.0f, 0.0f);

        // =====================================
        // 4. LOWER STATION BUILDING BRANCHES
        // =====================================

        // Left restroom: branch from left entrance-side path
        // Reaches the front entrance at z = 27
        drawRect(-17.0f, 32.0f, 2.0f, 10.0f, 0.04f);

        // Right control building: branch from right entrance-side path
        // Reaches the front entrance at z = 28
        drawRect(18.0f, 32.5f, 2.0f, 9.0f, 0.04f);

        // =====================================
        // 5. UPPER STATION ELEVATOR ACCESS
        // =====================================

        // Rear-side paths meet the relocated elevator entrances at z = -45.75.
        drawRect(-18.0f, -45.75f, 24.0f, 2.0f, 0.04f);
        drawRect(18.0f, -45.75f, 24.0f, 2.0f, 0.04f);

        // Connect the rear paths to both perimeter walkways.
        drawRect(-30.0f, -34.625f, 2.0f, 22.25f, 0.04f);
        drawRect(30.0f, -34.625f, 2.0f, 22.25f, 0.04f);

        // Connect the rear paths to the backs of the two upper building plots.
        drawRect(-18.0f, -42.875f, 2.0f, 5.75f, 0.04f);
        drawRect(18.0f, -42.875f, 2.0f, 5.75f, 0.04f);

        // Upper building plots are reached by the new rear-side branches above.
    }

    void drawScenery(const PlotInfo& plot) const {
        // Main terrain
        glColor3f(0.58f, 0.66f, 0.48f);
        drawRect(0.0f, 0.0f, plot.width, plot.depth, 0.01f);

        // Public areas
        drawPublicAreas();

        // Cable car stations
        Station lowerStation(0.0f, 23.0f);
        Station upperStation(0.0f, -35.0f);

        lowerStation.draw();
        upperStation.draw();

        // Buildings
        drawStructures();


// Cable car towers
Tower tower1(0.0f, 4.0f);
Tower tower2(0.0f, -16.0f);

tower1.draw();
tower2.draw();



lowerStation.draw();
upperStation.draw();


Cable cable;

cable.draw();


// Pedestrian paths
drawPaths();

    }

    GLuint scenery_ = 0;
    float cabinDistance_ = 0.0f;
    bool showCableRoute_ = false;
};

}  // namespace team16

CITYLAB_REGISTER_ZONE(team16::MyZone);
