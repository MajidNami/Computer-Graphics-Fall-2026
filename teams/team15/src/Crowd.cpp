#include "PlazaMotion.h"
#include "Easing.h"

namespace team15 {
namespace {
constexpr float strideMeters = 1.5f;       // one full leg cycle (two steps) of an adult
constexpr float legSwingDeg = 28.0f;
constexpr float armSwingDeg = 22.0f;
constexpr float bobMeters = 0.03f;
constexpr float childScale = 0.7f;
constexpr float hiddenSeconds = 28.0f;     // in the train or on the street before the next trip
constexpr float guardScanDeg = 35.0f;      // a guard turns the head from side to side
constexpr float guardScanSeconds = 7.0f;
constexpr float swayDeg = 6.0f;            // a waiting person turns slowly now and then
constexpr float swaySeconds = 6.0f;
constexpr float patrolMetersPerSecond = 0.9f;
// Heights in plot space (Station.cpp and Railway.cpp): plaza, entrance steps, hall floor, platform.
constexpr float plazaY = 0.04f, lowerStepY = 0.17f, hallY = 0.35f;
constexpr float entranceDoorLocalZ = 13.97f, rearOpeningLocalZ = -14.0f;  // in the terminal frame
constexpr float departLane = 1.2f, arriveLane = -0.8f;                    // two lanes through the door and hall
constexpr float gateEdgeZ = 49.8f;
constexpr Color skin{0.86f, 0.66f, 0.50f};
constexpr Color vest{0.95f, 0.78f, 0.10f};
constexpr Color jackets[] = {{0.80f, 0.20f, 0.16f}, {0.20f, 0.42f, 0.72f}, {0.93f, 0.72f, 0.16f},
                             {0.25f, 0.55f, 0.35f}, {0.62f, 0.30f, 0.62f}, {0.90f, 0.90f, 0.88f}};
constexpr Color jeans{0.16f, 0.20f, 0.30f}, khaki{0.45f, 0.40f, 0.30f}, charcoal{0.22f, 0.22f, 0.24f};
constexpr Color bagRed{0.72f, 0.14f, 0.14f}, bagBlue{0.15f, 0.30f, 0.62f}, bagGrey{0.45f, 0.47f, 0.50f},
    bagGreen{0.18f, 0.45f, 0.28f};

BezierPath route(const std::vector<glm::vec3>& points, bool closed) {
    BezierPath p = BezierPath::fromCatmullRom(points, closed);
    p.buildLengthTable();
    return p;
}
}  // namespace

void Crowd::init(const Layout& l) {
    using V = glm::vec3;
    const float tz = l.terminalZ(), s = Layout::terminalDepthScale;
    const float doorZ = tz + entranceDoorLocalZ * s;   // front door of the hall
    const float rearZ = tz + rearOpeningLocalZ * s;    // rear opening of the hall
    const float pz = l.platformZ(), top = Layout::platformTop;
    const float stairBottomZ = pz + Layout::halfPlatformDepth + Layout::stairCount * Layout::stairDepth;
    const float stairTopZ = pz + Layout::halfPlatformDepth;
    const float door = l.boardingDoorX(), doorEdgeZ = l.trackZ() + 1.6f;

    // Path 0: departing, gate -> train door. Path 1: arriving, the same way back in the other lane.
    const float a = departLane, b = arriveLane;
    paths_.push_back(route({V(a, plazaY, gateEdgeZ), V(a, plazaY, 40), V(a, plazaY, 30), V(a, plazaY, doorZ + 4.2f),
                            V(a, lowerStepY, doorZ + 2.5f), V(a, hallY, doorZ + 1.4f), V(a, hallY, doorZ),
                            V(a, hallY, 8), V(a, hallY, 0), V(a, hallY, rearZ + 0.4f), V(a, plazaY, rearZ - 1.3f),
                            V(a, plazaY, rearZ - 5), V(a, plazaY, stairBottomZ + 1.0f), V(a, plazaY, stairBottomZ),
                            V(a, top, stairTopZ), V(a, top, stairTopZ - 1.8f), V(a + 1.6f, top, pz - 1.2f),
                            V(door - 5.0f, top, pz - 4.3f), V(door - 1.3f, top, doorEdgeZ + 1.3f), V(door, top, doorEdgeZ)},
                           false));
    paths_.push_back(route({V(door, top, doorEdgeZ), V(door - 1.0f, top, doorEdgeZ + 1.3f), V(door - 5.0f, top, pz - 3.6f),
                            V(b + 2.0f, top, pz - 0.6f), V(b, top, stairTopZ - 1.8f), V(b, top, stairTopZ),
                            V(b, plazaY, stairBottomZ), V(b, plazaY, stairBottomZ + 1.0f), V(b, plazaY, rearZ - 5),
                            V(b, plazaY, rearZ - 1.3f), V(b, hallY, rearZ + 0.4f), V(b, hallY, 0), V(b, hallY, 8),
                            V(b, hallY, doorZ), V(b, hallY, doorZ + 1.4f), V(b, lowerStepY, doorZ + 2.5f),
                            V(b, plazaY, doorZ + 4.2f), V(b, plazaY, 30), V(b, plazaY, 40), V(b, plazaY, gateEdgeZ)},
                           false));
    // Path 2: the platform guard's patrol, out along one side of the aisle and back along the other.
    paths_.push_back(route({V(l.x(-0.47f), top, pz - 1.7f), V(0, top, pz - 1.9f), V(l.x(0.47f), top, pz - 1.7f),
                            V(l.x(0.50f), top, pz), V(l.x(0.47f), top, pz + 1.2f), V(0, top, pz + 1.4f),
                            V(l.x(-0.47f), top, pz + 1.2f), V(l.x(-0.50f), top, pz)},
                           true));
    pathLengthMeters_[0] = paths_[0].length();
    pathLengthMeters_[1] = paths_[1].length();

    auto look = [](int jacket, Color trousers, Bag bag, Color bagColor, float scale = 1.0f) {
        return Look{jackets[jacket % 6], trousers, scale, bag, bagColor, false};
    };
    const Look guard{{0.12f, 0.22f, 0.34f}, {0.12f, 0.22f, 0.34f}, 1.0f, Bag::None, bagGrey, true};

    // Departing: a couple, one traveller, a family with a child, one with a backpack.
    groups_ = {
        {0, 0.0f, 1.30f, hiddenSeconds, {{-0.4f, 0, look(1, jeans, Bag::Roller, bagRed)}, {0.4f, 0, look(0, khaki, Bag::Backpack, bagGreen)}}},
        {0, 24.0f, 1.40f, hiddenSeconds, {{0.0f, 0, look(2, charcoal, Bag::Roller, bagGrey)}}},
        {0, 47.0f, 1.10f, hiddenSeconds,
         {{-0.55f, 0, look(3, jeans, Bag::Roller, bagBlue)}, {0.0f, 0.1f, look(0, jeans, Bag::Backpack, bagRed, childScale)},
          {0.55f, 0, look(4, khaki, Bag::None, bagGrey)}}},
        {0, 70.0f, 1.35f, hiddenSeconds, {{0.0f, 0, look(5, charcoal, Bag::Backpack, bagBlue)}}},
        // Arriving: a couple with luggage, a traveller with a duffel bag, two friends, one with a case.
        {1, 12.0f, 1.25f, hiddenSeconds, {{-0.4f, 0, look(4, jeans, Bag::Roller, bagBlue)}, {0.4f, 0, look(2, khaki, Bag::Duffel, bagGreen)}}},
        {1, 37.0f, 1.35f, hiddenSeconds, {{0.0f, 0, look(0, charcoal, Bag::Duffel, bagRed)}}},
        {1, 58.0f, 1.30f, hiddenSeconds, {{-0.4f, 0, look(3, jeans, Bag::None, bagGrey)}, {0.4f, 0, look(5, jeans, Bag::None, bagGrey)}}},
        {1, 80.0f, 1.30f, hiddenSeconds, {{0.0f, 0, look(1, khaki, Bag::Roller, bagRed)}}},
        // The platform guard.
        {2, 0.0f, patrolMetersPerSecond, 0.0f, {{0.0f, 0, guard}}}};

    // People who stay in one place.
    idles_ = {
        {V(door - 1.0f, top, pz - 3.5f), 90.0f, look(1, jeans, Bag::Roller, bagBlue), false, 0.0f},
        {V(door + 0.3f, top, pz - 3.5f), 90.0f, look(4, khaki, Bag::None, bagGrey), false, 1.3f},
        {V(4.5f, top, pz - 3.1f), 90.0f, look(0, charcoal, Bag::Backpack, bagGreen), false, 2.1f},
        {V(l.x(0.35f) - 0.7f, plazaY, l.z(0.62f) + 4.4f), 0.0f, look(5, jeans, Bag::None, bagGrey), false, 0.7f},
        {V(l.x(0.35f) + 0.7f, plazaY, l.z(0.62f) + 4.4f), 180.0f, look(0, khaki, Bag::None, bagGrey), false, 2.7f},
        {V(6.2f, plazaY, l.z(0.72f)), 180.0f, look(2, jeans, Bag::Backpack, bagBlue), true, 0.0f},
        // Guards: one at the gate booth, one at the station door.
        {V(6.0f, plazaY, l.z(0.94f)), 180.0f, guard, false, 0.0f},
        {V(-5.8f, plazaY, tz + 15.4f), 0.0f, guard, false, 3.0f}};
}

void Crowd::drawPerson(const Look& look, float swingDeg, float headYawDeg, bool seated) const {
    glScalef(look.scale, look.scale, look.scale);
    const float hip = seated ? 0.5f : 0.9f;
    box(0, hip + 0.3f, 0, 0.22f, 0.6f, 0.36f, look.jacket);  // torso
    if (look.uniform) box(0, hip + 0.18f, 0, 0.235f, 0.2f, 0.375f, vest);
    place(0, hip + 0.62f, 0);  // head turns about the neck
    glRotatef(headYawDeg, 0, 1, 0);
    box(0, 0.1f, 0, 0.2f, 0.2f, 0.2f, skin);
    if (look.uniform) {
        box(0, 0.23f, 0, 0.23f, 0.07f, 0.23f, navy);  // cap
        box(0.13f, 0.2f, 0, 0.1f, 0.03f, 0.2f, navy);  // peak
    }
    endPlace();
    for (const float side : {-1.0f, 1.0f}) {
        if (seated) {
            box(0.22f, 0.5f, side * 0.11f, 0.44f, 0.14f, 0.16f, look.trousers);  // thigh on the seat
            box(0.42f, 0.25f, side * 0.11f, 0.14f, 0.5f, 0.16f, look.trousers);  // shin
            place(0, 1.0f, side * 0.24f);
            glRotatef(60.0f, 0, 0, 1);  // forearm raised to a phone
            box(0, -0.28f, 0, 0.1f, 0.56f, 0.12f, look.jacket);
            endPlace();
        } else {
            place(0, hip, side * 0.11f);  // hip joint
            glRotatef(side * swingDeg, 0, 0, 1);
            box(0, -0.4f, 0, 0.14f, 0.8f, 0.16f, look.trousers);
            endPlace();
            place(0, 1.45f, side * 0.24f);  // shoulder joint swings against the leg on its side
            glRotatef(-side * swingDeg * (armSwingDeg / legSwingDeg), 0, 0, 1);
            box(0, -0.28f, 0, 0.1f, 0.56f, 0.12f, look.jacket);
            endPlace();
        }
    }
    switch (look.bag) {
    case Bag::Roller:  // pulled behind on its handle
        box(-0.78f, 0.33f, 0.3f, 0.2f, 0.62f, 0.38f, look.bagColor);
        box(-0.39f, 0.93f, 0.3f, 0.78f, 0.025f, 0.025f, steel);
        break;
    case Bag::Backpack: box(-0.17f, 1.28f, 0, 0.16f, 0.46f, 0.3f, look.bagColor); break;
    case Bag::Duffel: box(0.02f, 0.58f, 0.33f, 0.5f, 0.28f, 0.2f, look.bagColor); break;
    case Bag::None: break;
    }
}

void Crowd::draw() const {
    const float t = static_cast<float>(timeSeconds_);
    for (const Group& g : groups_) {
        const BezierPath& path = paths_[static_cast<size_t>(g.path)];
        const float tripSeconds = path.length() / g.metersPerSecond;
        const float cycle = std::fmod(t + g.phaseSeconds, tripSeconds + g.hiddenSeconds);
        if (cycle > tripSeconds) continue;  // not on the plot right now
        const float distance = cycle * g.metersPerSecond;
        for (const Member& m : g.members) {
            const PathSample s = path.atDistance(distance - m.behind);
            const float yaw = std::atan2(-s.tangent.z, s.tangent.x) * kDegPerRad;  // model front is +x
            // Children take shorter steps, so their legs turn faster for the same distance.
            const float phase = distance / (strideMeters * m.look.scale) * 2.0f * kPi;
            const float swing = legSwingDeg * std::sin(phase);
            const float bob = bobMeters * std::fabs(std::sin(phase));
            place(s.position.x, s.position.y + bob, s.position.z, yaw);
            glTranslatef(0, 0, m.side);  // to the right of the lane (local z is the person's right)
            drawPerson(m.look, swing, 0.0f, false);
            endPlace();
        }
    }
    for (const Idle& p : idles_) {
        const float sway = swayDeg * std::sin(2.0f * kPi * t / swaySeconds + p.phase);
        const float scan = guardScanDeg * std::sin(2.0f * kPi * t / guardScanSeconds + p.phase);
        place(p.position.x, p.position.y, p.position.z, p.yawDeg + (p.look.uniform || p.seated ? 0.0f : sway));
        drawPerson(p.look, 0.0f, p.look.uniform ? scan : 0.0f, p.seated);
        endPlace();
    }
}

}  // namespace team15
