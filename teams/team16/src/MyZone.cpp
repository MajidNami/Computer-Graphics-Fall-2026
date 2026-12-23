
#include <citylab/CityLab.h>
#include "ScenePalette.h"
#include "SceneColliders.h"
#include "lake/Lake.h"
#include "waterfall/Waterfall.h"
#include "flower_park/FlowerPark.h"
#include "flower_shop/FlowerShop.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>
#include "stations/Station.h"
#include "tickets/TicketPavilion.h"
#include "souvenirs/SouvenirShop.h"
#include "cafe/Cafe.h"
#include "cafe/Robot.h"
#include "passengers/Passenger.h"
#include "cable_car/Tower.h"
#include "cable_car/Terminal.h"
#include "cable_car/Cable.h"
#include "cable_car/Cabin.h"

namespace team16 {
using namespace citylab;

namespace {

// A seamless, staggered paving texture. Each tile covers four metres.
constexpr int COBBLE_SIZE = 256;
constexpr float COBBLE_METRES = 4.0f;

std::uint32_t cobbleNoise(std::uint32_t x, std::uint32_t y) {
    std::uint32_t n = x * 374761393u + y * 668265263u + 1442695041u;
    n = (n ^ (n >> 13u)) * 1274126177u;
    return n ^ (n >> 16u);
}

GLuint makeCobblestone(Context& ctx) {
    // Periodic, jittered Voronoi stones. Missing sites create larger rocks.
    constexpr int grid = 9;
    struct Site { float x, y, tone; bool present; };
    std::array<Site, grid * grid> sites{};
    for (int j = 0; j < grid; ++j) {
        for (int i = 0; i < grid; ++i) {
            const auto h = cobbleNoise(i + 31u, j + 71u);
            const auto k = cobbleNoise(i + 109u, j + 23u);
            sites[j * grid + i] = {
                0.12f + 0.76f * float(h & 1023u) / 1023.0f,
                0.12f + 0.76f * float((h >> 10u) & 1023u) / 1023.0f,
                float(k & 255u) / 255.0f, (k % 9u) != 0u
            };
        }
    }
    std::array<unsigned char, COBBLE_SIZE * COBBLE_SIZE * 4> pixels{};
    constexpr float tau = 6.28318530718f;
    for (int y = 0; y < COBBLE_SIZE; ++y) {
        for (int x = 0; x < COBBLE_SIZE; ++x) {
            const float u = (float(x) + 0.5f) / COBBLE_SIZE;
            const float v = (float(y) + 0.5f) / COBBLE_SIZE;
            // Periodic distortion softens the straight Voronoi boundaries.
            const float px = u * grid + 0.065f * std::sin(tau * (v * 13.0f + u * 5.0f));
            const float py = v * grid + 0.065f * std::sin(tau * (u * 11.0f - v * 4.0f));
            const int cx = int(std::floor(px)), cy = int(std::floor(py));
            float first = 100.0f, second = 100.0f, tone = 0.5f, localY = 0.0f;
            for (int j = cy - 2; j <= cy + 2; ++j) {
                for (int i = cx - 2; i <= cx + 2; ++i) {
                    const Site& site = sites[((j % grid + grid) % grid) * grid
                                           + (i % grid + grid) % grid];
                    if (!site.present) continue;
                    const float dx = px - (float(i) + site.x);
                    const float dy = py - (float(j) + site.y);
                    const float d = dx * dx + dy * dy;
                    if (d < first) {
                        second = first;
                        first = d;
                        tone = site.tone;
                        localY = dy;
                    } else if (d < second) {
                        second = d;
                    }
                }
            }
            const float border = std::sqrt(second) - std::sqrt(first);
            const float bevel = std::clamp((border - 0.025f) / 0.13f, 0.0f, 1.0f);
            const float grain = float(cobbleNoise(x, y) % 17u) - 8.0f;
            const float rock = 130.0f + tone * 43.0f - localY * 12.0f + grain;
            const float value = 79.0f * (1.0f - bevel) + rock * bevel;
            const auto index = static_cast<std::size_t>((y * COBBLE_SIZE + x) * 4);
            pixels[index] = static_cast<unsigned char>(value + 5.0f);
            pixels[index + 1] = static_cast<unsigned char>(value + 2.0f);
            pixels[index + 2] = static_cast<unsigned char>(value - 5.0f);
            pixels[index + 3] = 255;
        }
    }
    return ctx.createTexture(COBBLE_SIZE, COBBLE_SIZE, pixels.data());
}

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
constexpr float CAFE_X = 18.0f;
constexpr float CAFE_Z = -40.0f;
constexpr float SHOP_X = 18.0f;
constexpr float SHOP_Z = 30.0f;

struct WaitingBench { float x, z, yaw; };
constexpr std::array<WaitingBench, 5> WAITING_BENCHES{{
    {-4.0f, 33.1f, 0.0f}, {0.0f, 33.1f, 0.0f},
    { 4.0f, 33.1f, 0.0f},
    {-8.0f, 40.8f, 180.0f}, {-4.0f, 40.8f, 180.0f}
}};
constexpr float CABIN_SPEED = 5.0f; // metres per second
constexpr float CABIN_STOP_SECONDS = 7.0f;
constexpr float MIN_CABIN_GAP = 8.0f;
constexpr std::size_t CABIN_COUNT = 6;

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
        cobblestone_ = makeCobblestone(ctx);
        // Register protected areas first, within CityLab's collider limit.
        lake_.addWaterColliders(ctx);
        waterfall_.addColliders(ctx);
        flowerPark_.addColliders(ctx);
        //pathFlowerBeds_.addColliders(ctx);
        sceneColliders::station(ctx, 0.0f, 23.0f);
        sceneColliders::station(ctx, 0.0f, -35.0f);
        Station(0.0f, 23.0f).addEmergencyStairColliders(ctx);
        Station(0.0f, -35.0f).addEmergencyStairColliders(ctx);
        sceneColliders::cafe(ctx, CAFE_X, CAFE_Z);
        sceneColliders::shop(ctx, SHOP_X, SHOP_Z);
        sceneColliders::tickets(ctx, 9.0f, 39.5f);
        for (const auto& bench : WAITING_BENCHES) {
            ctx.addCollider({bench.x - 1.0f, 0.03f, bench.z - 0.34f},
                            {bench.x + 1.0f, 0.94f, bench.z + 0.34f});
        }
        sceneColliders::lakeBridge(ctx, -30.0f, -5.0f);
        flowerShop_.addColliders(ctx);
        scenery_ = glGenLists(1);

        glNewList(scenery_, GL_COMPILE);
        drawScenery(ctx.plot());
        glEndList();

        ctx.log("Cable car station layout initialized on plot " + ctx.plot().id);
    }

    void update(const Frame& frame) override {
        if (!cabinPositionsReady_) {
            reset();
        }
        cafeRobot_.update(frame.dt);
        souvenirShop_.update(frame.dt);
        lake_.update(frame.dt);
        waterfall_.update(frame.dt);
        const RouteTable& route = cableRouteTable();
        const float upperStop = route.segments[3].startDistance
            + route.segments[3].length;
        const float lowerStop = route.segments[8].startDistance
            + route.segments[8].length;
        std::array<bool, CABIN_COUNT> lowerStopDoorsOpen{};
        const auto oldCabinDistances = cabinDistances_;
        for (std::size_t i = 0; i < CABIN_COUNT; ++i) {
            if (cabinDwells_[i] > 0.0f) {
                lowerStopDoorsOpen[i] =
                    std::fabs(cabinDistances_[i] - lowerStop) < 0.01f;
                cabinDwells_[i] = std::max(0.0f, cabinDwells_[i] - frame.dt);
                continue;
            }
            const float previous = oldCabinDistances[i];
            float gapAhead = route.length;
            for (std::size_t j = 0; j < CABIN_COUNT; ++j) {
                if (j == i) continue;
                float gap = std::fmod(oldCabinDistances[j] - previous
                                      + route.length, route.length);
                if (gap < 0.001f) gap = route.length;
                gapAhead = std::min(gapAhead, gap);
            }
            const float allowedAdvance = std::max(0.0f, gapAhead - MIN_CABIN_GAP);
            const float advance = std::min(CABIN_SPEED * frame.dt, allowedAdvance);
            float next = previous + advance;
            if (next >= route.length) {
                next = std::fmod(next, route.length);
            }
            const auto crossed = [previous, next](float stop) {
                return (next >= previous)
                    ? (previous < stop && next >= stop)
                    : (stop > previous || stop <= next);
            };
            if (crossed(upperStop) || crossed(lowerStop)) {
                cabinDistances_[i] = crossed(upperStop) ? upperStop : lowerStop;
                cabinDwells_[i] = CABIN_STOP_SECONDS;
                lowerStopDoorsOpen[i] = crossed(lowerStop);
            } else {
                cabinDistances_[i] = next;
            }
        }

        int availableCabin = -1;
        for (std::size_t i = 0; i < CABIN_COUNT; ++i) {
            if (lowerStopDoorsOpen[i]) {
                availableCabin = static_cast<int>(i);
                break;
            }
        }
        const int selected = passenger_.cabinIndex();
        const bool validSelection = selected >= 0
            && static_cast<std::size_t>(selected) < CABIN_COUNT;
        const bool selectedAtStop = validSelection
            && std::fabs(cabinDistances_[selected] - lowerStop) < 0.01f;
        const bool selectedDoorsOpen = validSelection && lowerStopDoorsOpen[selected];
        passenger_.update(frame.dt, availableCabin, selectedAtStop, selectedDoorsOpen);
    }

    void draw(const Context&) const override {
        if (scenery_ != 0) {
            glCallList(scenery_);
        }

        const auto elevator = passenger_.elevatorState();
        Station lowerStation(0.0f, 23.0f);
        lowerStation.drawEntranceElevator(elevator.carFloorY, elevator.groundStructureDoor,
            elevator.groundCabinDoor, elevator.platformStructureDoor, elevator.platformCabinDoor);
        passenger_.draw();
        cafeRobot_.draw();
        souvenirShop_.drawDisplay();
        lake_.drawFish();
        waterfall_.drawFlow();

        for (std::size_t i = 0; i < CABIN_COUNT; ++i) {
            const RoutePosition position = sampleCableRoute(cabinDistances_[i]);
            const float yaw = std::atan2(position.tangent.x,
                                         position.tangent.z)
                * 180.0f / 3.14159265f;
            Cabin cabin(position.point.x, position.point.z,
                        position.point.y, yaw,
                        doorOpening(cabinDwells_[i]),
                        passenger_.onCableCar()
                            && passenger_.cabinIndex() == static_cast<int>(i));
            cabin.draw();
        }

        if (showCableRoute_) {
            drawCableRouteAndControls();
        }
    }

    void reset() override {
        const float spacing = cableRouteLength() / static_cast<float>(CABIN_COUNT);
        for (std::size_t i = 0; i < CABIN_COUNT; ++i) {
            cabinDistances_[i] = spacing * static_cast<float>(i);
            cabinDwells_[i] = 0.0f;
        }
        cabinPositionsReady_ = true;
        showCableRoute_ = false;
        passenger_.reset();
        cafeRobot_.reset();
        souvenirShop_.reset();
        lake_.reset();
        waterfall_.reset();
    }

    void onKey(int key) override {
        if (key == 'g') cafeRobot_.start();
        if (key == 'c') {
            showCableRoute_ = !showCableRoute_;
        }
    }

private:
    static float doorOpening(float dwell) {
        if (dwell <= 0.0f) return 0.0f;
        const float elapsed = CABIN_STOP_SECONDS - dwell;
        constexpr float DOOR_TIME = 0.55f;
        if (elapsed < DOOR_TIME) return elapsed / DOOR_TIME;
        if (dwell < DOOR_TIME) return dwell / DOOR_TIME;
        return 1.0f;
    }

    // Draw a horizontal rectangular surface.
    void drawRect(float x, float z, float width, float depth, float y = 0.02f) const {
        glPushMatrix();
        glTranslatef(x, y, z);
        shapes::plane(width, depth);
        glPopMatrix();
    }

    void drawPathRect(float x, float z, float width, float depth, float y = 0.04f) const {
        const float x0 = x - width / 2.0f, x1 = x + width / 2.0f;
        const float z0 = z - depth / 2.0f, z1 = z + depth / 2.0f;
        glBegin(GL_QUADS);
        glNormal3f(0.0f, 1.0f, 0.0f);
        glTexCoord2f(x0 / COBBLE_METRES, z1 / COBBLE_METRES); glVertex3f(x0, y, z1);
        glTexCoord2f(x1 / COBBLE_METRES, z1 / COBBLE_METRES); glVertex3f(x1, y, z1);
        glTexCoord2f(x1 / COBBLE_METRES, z0 / COBBLE_METRES); glVertex3f(x1, y, z0);
        glTexCoord2f(x0 / COBBLE_METRES, z0 / COBBLE_METRES); glVertex3f(x0, y, z0);
        glEnd();
    }

    void drawRoundedWaitingArea() const {
        constexpr float halfWidth = 12.0f, halfDepth = 5.0f;
        constexpr float radius = 2.0f, centerZ = 37.0f, y = 0.03f;
        constexpr float radians = 3.14159265f / 180.0f;
        auto vertex = [](float x, float z) {
            glTexCoord2f(x / COBBLE_METRES, z / COBBLE_METRES);
            glVertex3f(x, y, z);
        };
        glBegin(GL_TRIANGLE_FAN);
        glNormal3f(0.0f, 1.0f, 0.0f);
        vertex(0.0f, centerZ);
        // Clockwise in X/Z, so the top faces upward.
        for (int corner = 0; corner < 4; ++corner) {
            const float cx = (corner < 2 ? 1.0f : -1.0f) * (halfWidth - radius);
            const float cz = centerZ + ((corner == 0 || corner == 3) ? 1.0f : -1.0f)
                * (halfDepth - radius);
            for (int step = 0; step <= 12; ++step) {
                const float angle = (90.0f - corner * 90.0f - step * 7.5f) * radians;
                vertex(cx + radius * std::cos(angle), cz + radius * std::sin(angle));
            }
        }
        vertex(halfWidth - radius, centerZ + halfDepth);
        glEnd();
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

            const float ox = cx + outerRadius * cosA, oz = cz + outerRadius * sinA;
            const float ix = cx + innerRadius * cosA, iz = cz + innerRadius * sinA;
            glNormal3f(0.0f, 1.0f, 0.0f);
            glTexCoord2f(ox / COBBLE_METRES, oz / COBBLE_METRES);
            glVertex3f(ox, 0.045f, oz);
            glTexCoord2f(ix / COBBLE_METRES, iz / COBBLE_METRES);
            glVertex3f(ix, 0.045f, iz);
        }

        glEnd();
    }

    

    // Draw all building footprints.
    void drawStructures() const {
        // Lower station souvenir shop
        souvenirShop_.drawBuilding();

        // Upper station cafe, connected to the rear pedestrian path.
        Cafe cafe(CAFE_X, CAFE_Z);
        cafe.draw();
    }

    // Draw tower base markers.
    void drawTowerBases() const {
        palette::apply(palette::steel);

        // Tower 1
        drawRect(0.0f, 4.0f, 3.0f, 3.0f, 0.07f);

        // Tower 2
        drawRect(0.0f, -16.0f, 3.0f, 3.0f, 0.07f);
    }

    // Draw waiting area and entrance marker.
    void drawPublicAreas() const {
        // Match the waiting area to the surrounding stone paths.
        glPushAttrib(GL_ENABLE_BIT | GL_TEXTURE_BIT | GL_CURRENT_BIT);
        if (cobblestone_ != 0) {
            glEnable(GL_TEXTURE_2D);
            glBindTexture(GL_TEXTURE_2D, cobblestone_);
            glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
            glColor3f(1.0f, 1.0f, 1.0f);
        } else {
            palette::apply(palette::lightStone);
        }
        drawRoundedWaitingArea();
        glPopAttrib();

        for (const auto& bench : WAITING_BENCHES) {
            glPushMatrix();
            glTranslatef(bench.x, 0.03f, bench.z);
            glRotatef(bench.yaw, 0.0f, 1.0f, 0.0f);
            palette::apply(palette::wood);
            auto part = [](float x, float y, float z, float w, float h, float d) {
                glPushMatrix();
                glTranslatef(x, y, z);
                shapes::box(w, h, d);
                glPopMatrix();
            };
            for (float x : {-0.8f, 0.8f}) part(x, 0.21f, 0, 0.18f, 0.42f, 0.55f);
            for (int i = 0; i < 4; ++i)
                part(0, 0.445f, -0.2f + 0.13f*i, 2.0f, 0.05f, 0.10f);
            glPushMatrix();
            glTranslatef(0, 0.75f, -0.27f);
            glRotatef(-12.0f, 1, 0, 0);
            shapes::box(2.0f, 0.36f, 0.05f);
            glPopMatrix();
            glPopMatrix();
        }

        TicketPavilion tickets(9.0f, 39.5f);
        tickets.draw();

    }

    // Draw pedestrian paths.

    void drawPaths() const {
        glPushAttrib(GL_ENABLE_BIT | GL_TEXTURE_BIT | GL_CURRENT_BIT);
        if (cobblestone_ != 0) {
            glEnable(GL_TEXTURE_2D);
            glBindTexture(GL_TEXTURE_2D, cobblestone_);
            glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
            glColor3f(1.0f, 1.0f, 1.0f);
        } else {
            palette::apply(palette::stone);
        }

        // =====================================
        // 1. MAIN ENTRANCE PATH
        // =====================================

        // Entrance to waiting area
        drawPathRect(0.0f, 46.0f, 4.0f, 8.0f, 0.04f);

        // 2. SIDE PERIMETER WALKWAYS

        // Left perimeter walkway
        drawPathRect(-30.0f, 5.75f, 2.0f, 58.5f, 0.04f);

        // Right perimeter walkway
        drawPathRect(30.0f, 5.75f, 2.0f, 58.5f, 0.04f);

        // =====================================
        // 3. WAITING AREA SIDE CONNECTIONS
        // =====================================

        // Left and right horizontal paths
        drawPathRect(-19.0f, 37.0f, 18.0f, 2.0f, 0.04f);
        drawPathRect(19.0f, 37.0f, 18.0f, 2.0f, 0.04f);

        // Existing curved corners - unchanged
        drawCurvedPath(-28.0f, 35.0f, 2.0f, 2.0f, 90.0f, 180.0f);

        drawCurvedPath(28.0f, 35.0f, 2.0f, 2.0f, 90.0f, 0.0f);

        // =====================================
        // 4. LOWER STATION BUILDING BRANCHES
        // =====================================

        // Short branches from the side paths to the relocated plots.
        drawPathRect(SHOP_X, 35.5f, 2.0f, 1.0f, 0.04f);

        // Connect the lower emergency stair foot to the waiting area edge.
        drawPathRect(-11.0f, 32.3f, 1.8f, 3.4f, 0.04f);

        // Rear paths meet the upper elevator entrances and nearby plots.
        drawPathRect(-16.5f, -45.75f, 21.0f, 2.0f, 0.04f);
        drawPathRect(16.5f, -45.75f, 21.0f, 2.0f, 0.04f);
        // Join the two upper elevator approaches behind the station.
        drawPathRect(0.0f, -45.75f, 12.0f, 2.0f, 0.04f);
        // Short spurs reach the relocated upper elevator entrances.
        for (float x : {-7.2f, 7.2f})
            drawPathRect(x, -45.0f, 2.5f, 1.5f, 0.04f);
        drawPathRect(-30.0f, -33.125f, 2.0f, 19.25f, 0.04f);
        drawPathRect(30.0f, -33.125f, 2.0f, 19.25f, 0.04f);
        drawCurvedPath(-27.0f, -42.75f, 3.0f, 2.0f, 180.0f, 270.0f);
        drawCurvedPath(27.0f, -42.75f, 3.0f, 2.0f, 270.0f, 360.0f);

        // The upper stair foot is at z = -42.65.
        drawPathRect(-11.0f, -43.7f, 1.8f, 2.2f, 0.04f);
        // Flower shop entrance connects to the right promenade.
        drawPathRect(28.5f, -20.5f, 3.0f, 1.8f, 0.04f);
        // Both upper plots now meet the rear path directly.
        glPopAttrib();
    }

    void drawScenery(const PlotInfo& plot) const {
        // Main terrain
        palette::apply(palette::moss);
        drawRect(0.0f, 0.0f, plot.width, plot.depth, 0.01f);

        // The left perimeter walkway crosses the lake on a bridge.
        lake_.draw();
        // Waterfall left of the upper station; its stream runs into the lake.
        waterfall_.draw();
        flowerPark_.draw(cobblestone_);
        pathFlowerBeds_.draw();
        flowerShop_.draw();

        // Public areas
        drawPublicAreas();

        // Cable car stations
        Station lowerStation(0.0f, 23.0f);
        Station upperStation(0.0f, -35.0f);

        lowerStation.draw(true);
        upperStation.draw();

        // Buildings
        drawStructures();


// Cable car towers
Tower tower1(0.0f, 4.0f);
Tower tower2(0.0f, -16.0f);

tower1.draw();
tower2.draw();


Cable cable;

cable.draw();


// Pedestrian paths
drawPaths();

    }

    GLuint scenery_ = 0;
    GLuint cobblestone_ = 0;
    std::array<float, CABIN_COUNT> cabinDistances_{};
    std::array<float, CABIN_COUNT> cabinDwells_{};
    bool cabinPositionsReady_ = false;
    bool showCableRoute_ = false;
    Passenger passenger_;
    Robot cafeRobot_{CAFE_X, CAFE_Z};
    SouvenirShop souvenirShop_{SHOP_X, SHOP_Z};
    Lake lake_{-30.0f, -5.0f};
    // Plunge pool left of the upper station; the stream enters the lake's
    // north shore at (-26.6, -16.3).
    Waterfall waterfall_{-21.0f, -34.0f, -26.6f, -16.3f};
    FlowerPark flowerPark_;
    PathFlowerBeds pathFlowerBeds_;
    FlowerShop flowerShop_;
};

}  // namespace team16

CITYLAB_REGISTER_ZONE(team16::MyZone);
