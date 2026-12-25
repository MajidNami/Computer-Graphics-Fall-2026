#include <citylab/CityLab.h>
#include "Animation.h"

#include <array>

namespace team28 {
namespace {

using citylab::Context;
using citylab::PlotInfo;
using citylab::Zone;
namespace shapes = citylab::shapes;

struct Color { float r, g, b; };
struct Building { glm::vec3 origin, size; };

constexpr Building Hall{{0.0f, 0.0f, -22.0f}, {30.0f, 16.0f, 28.0f}};
constexpr Building Paint{{-25.0f, 0.0f, 8.0f}, {22.0f, 10.0f, 19.0f}};
constexpr Building Office{{25.0f, 0.0f, 8.0f}, {16.0f, 6.0f, 12.0f}};
constexpr glm::vec3 DisplayOrigin{12.0f, 0.0f, 34.0f};
constexpr glm::vec3 CarOffset{0.0f, 0.86f, 1.65f};
constexpr float DisplayYaw = -12.0f;
constexpr float NearDrive = 4.0f;
constexpr float JunctionBack = 20.0f;
constexpr float JunctionFront = 24.0f;

float front(const Building& building) { return building.origin.z + building.size.z * 0.5f; }

constexpr Color Grass{0.25f, 0.39f, 0.22f};
constexpr Color GrassAlt{0.31f, 0.46f, 0.25f};
constexpr Color Road{0.20f, 0.23f, 0.25f};
constexpr Color Concrete{0.48f, 0.52f, 0.54f};
constexpr Color Steel{0.22f, 0.28f, 0.30f};
constexpr Color White{0.86f, 0.88f, 0.84f};
constexpr Color Blue{0.08f, 0.31f, 0.47f};
constexpr Color Cyan{0.10f, 0.65f, 0.72f};
constexpr Color Orange{0.92f, 0.34f, 0.08f};
constexpr Color Yellow{0.95f, 0.68f, 0.08f};
constexpr Color Glass{0.18f, 0.48f, 0.58f};
constexpr Color Dark{0.06f, 0.09f, 0.10f};
constexpr Color Gravel{0.39f, 0.38f, 0.34f};
constexpr Color Planting{0.29f, 0.24f, 0.18f};

void setColor(Color c) { glColor3f(c.r, c.g, c.b); }
void move(glm::vec3 p) { glTranslatef(p.x, p.y, p.z); }

void box(Color c, glm::vec3 position, glm::vec3 size, float yaw = 0.0f) {
    glPushMatrix();
    move(position);
    glRotatef(yaw, 0.0f, 1.0f, 0.0f);
    glScalef(size.x, size.y, size.z);
    setColor(c);
    shapes::box(1.0f, 1.0f, 1.0f);
    glPopMatrix();
}

void surface(Color c, float left, float right, float back, float front, float y = 0.025f) {
    glPushMatrix();
    glTranslatef((left + right) * 0.5f, y, (back + front) * 0.5f);
    setColor(c);
    shapes::plane(right - left, front - back);
    glPopMatrix();
}

void windowBand(float x, float y, float z, int count, float spacing) {
    for (int i = 0; i < count; ++i) {
        const float offset = (i - (count - 1.0f) * 0.5f) * spacing;
        box(Glass, {x + offset, y, z}, {1.8f, 1.4f, 0.08f});
        box(Steel, {x + offset, y, z - 0.07f}, {0.08f, 1.5f, 0.10f});
    }
}

// A closed 12-face car body, built vertex by vertex.
void carBody(Color paint) {
    constexpr std::array<glm::vec3, 8> v{{
        {-2.6f, 0.0f, -1.0f}, {2.6f, 0.0f, -1.0f}, {2.6f, 0.0f, 1.0f}, {-2.6f, 0.0f, 1.0f},
        {-1.55f, 1.0f, -0.75f}, {1.55f, 1.0f, -0.75f}, {1.55f, 1.0f, 0.75f}, {-1.55f, 1.0f, 0.75f}}};
    setColor(paint);
    glBegin(GL_TRIANGLES);
    constexpr int faces[12][3] = {{0,5,1},{0,4,5},{1,6,2},{1,5,6},{2,7,3},{2,6,7},
                                   {3,4,0},{3,7,4},{4,6,5},{4,7,6},{3,1,2},{3,0,1}};
    for (const auto& face : faces) {
        const auto n = glm::normalize(glm::cross(v[face[1]] - v[face[0]], v[face[2]] - v[face[0]]));
        glNormal3f(n.x, n.y, n.z);
        for (int i : face) glVertex3f(v[i].x, v[i].y, v[i].z);
    }
    glEnd();
    box(Dark, {0.0f, 1.02f, -0.03f}, {2.1f, 0.08f, 1.25f});
}

void carWheels(float spin = 0.0f) {
    for (float x : {-1.65f, 1.65f}) {
        for (float z : {-1.02f, 1.02f}) {
            glPushMatrix();
            glTranslatef(x, 0.0f, z);
            glRotatef(spin, 0.0f, 0.0f, 1.0f);
            glTranslatef(0.0f, 0.0f, -0.14f);
            glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
            setColor(Dark);
            shapes::cylinder(0.36f, 0.28f, 12);
            glPopMatrix();
            glPushMatrix();
            glTranslatef(x, 0.0f, z + (z > 0.0f ? 0.15f : -0.15f));
            glRotatef(spin, 0.0f, 0.0f, 1.0f);
            box(Concrete, {}, {0.09f, 0.48f, 0.035f});
            box(Concrete, {}, {0.48f, 0.09f, 0.035f});
            glPopMatrix();
        }
    }
}

// A closed asymmetric wedge with a raised back edge.
void sawRoof(float width, float depth, float height) {
    const float x = width * 0.5f, z = depth * 0.5f;
    const glm::vec3 v[] = {{-x,0,-z}, {x,0,-z}, {x,0,z}, {-x,0,z},
                           {-x,height,-z}, {x,height,-z}, {x,0.25f,z}, {-x,0.25f,z}};
    constexpr int faces[][4] = {{0,4,5,1}, {1,5,6,2}, {2,6,7,3},
                                 {3,7,4,0}, {4,7,6,5}, {0,1,2,3}};
    setColor(Blue);
    glBegin(GL_QUADS);
    for (const auto& face : faces) {
        const auto n = glm::normalize(glm::cross(v[face[1]] - v[face[0]], v[face[2]] - v[face[0]]));
        glNormal3f(n.x, n.y, n.z);
        for (int i : face) glVertex3f(v[i].x, v[i].y, v[i].z);
    }
    glEnd();
}

void tree() {
    box({0.28f, 0.16f, 0.08f}, {0.0f, 1.4f, 0.0f}, {0.45f, 2.8f, 0.45f});
    setColor({0.12f, 0.34f, 0.16f});
    glPushMatrix(); glTranslatef(0.0f, 3.2f, 0.0f); shapes::sphere(1.25f, 10, 6); glPopMatrix();
    setColor({0.18f, 0.46f, 0.20f});
    glPushMatrix(); glTranslatef(0.45f, 3.7f, 0.0f); shapes::sphere(0.75f, 8, 5); glPopMatrix();
}

void lamp() {
    box(Steel, {0.0f, 2.0f, 0.0f}, {0.14f, 4.0f, 0.14f});
    box(Yellow, {0.0f, 4.15f, 0.0f}, {0.55f, 0.18f, 0.55f});
    box(Steel, {0.0f, 4.42f, 0.0f}, {0.08f, 0.45f, 0.08f});
}

void crate() {
    box(Yellow, {}, {1.4f, 1.2f, 1.4f});
    box(Dark, {0.0f, 0.0f, 0.71f}, {1.5f, 0.12f, 0.08f});
    box(Dark, {0.0f, 0.0f, -0.71f}, {1.5f, 0.12f, 0.08f});
}

void assemblyHall() {
    glPushMatrix();
    move(Hall.origin);
    box(White, {0.0f, Hall.size.y * 0.5f, 0.0f}, Hall.size);
    box(Steel, {0.0f, 16.4f, 0.0f}, {31.0f, 0.8f, 29.0f});
    box(Dark, {0.0f, 2.4f, 14.035f}, {7.5f, 4.8f, 0.07f});
    box(Orange, {0.0f, 4.95f, 14.25f}, {8.2f, 0.35f, 0.5f});
    // Building root -> bay -> window parts and machine frames.
    for (int bay = -1; bay <= 1; ++bay) {
        glPushMatrix();
        glTranslatef(bay * 9.0f, 0.0f, 0.0f);
        windowBand(0.0f, 9.0f, 14.15f, 4, 2.15f);
        windowBand(0.0f, 9.0f, -14.15f, 4, 2.15f);
        for (int machine = -1; machine <= 1; ++machine) {
            glPushMatrix();
            glTranslatef(machine * 3.0f, 2.0f, bay * 3.0f);
            box(Blue, {}, {2.4f, 4.0f, 2.0f});
            box(Cyan, {0.0f, 2.1f, 1.05f}, {1.4f, 1.1f, 0.08f});
            glPopMatrix();
        }
        glPopMatrix();
    }
    glPopMatrix();
}

void paintShop() {
    glPushMatrix(); move(Paint.origin);
    box(Concrete, {0.0f, Paint.size.y * 0.5f, 0.0f}, Paint.size);
    box(Blue, {0.0f, 10.3f, 0.0f}, {23.0f, 0.6f, 20.0f});
    for (int x : {-7, 0, 7}) windowBand(static_cast<float>(x), 5.5f, 9.58f, 2, 2.5f);
    for (int i : {-1, 1}) {
        box(Orange, {i * 6.0f, 4.0f, 9.7f}, {1.2f, 7.0f, 0.16f});
    }
    box(Steel, {0.0f, 1.7f, 9.58f}, {4.0f, 3.4f, 0.18f});
    box(Yellow, {0.0f, 3.55f, 9.65f}, {4.2f, 0.22f, 0.22f});
    glPopMatrix();
}

void office() {
    glPushMatrix(); move(Office.origin);
    box(White, {0.0f, Office.size.y * 0.5f, 0.0f}, Office.size);
    box(Blue, {0.0f, 6.4f, 0.0f}, {17.0f, 0.6f, 13.0f});
    windowBand(0.0f, 3.0f, 6.1f, 5, 2.5f);
    box(Orange, {0.0f, 1.5f, 6.16f}, {3.0f, 3.0f, 0.2f});
    glPopMatrix();
}

void robotLandmark() {
    box(Orange, {0.0f, 4.0f, 0.0f}, {4.0f, 8.0f, 3.0f});
    box(White, {0.0f, 9.0f, 0.0f}, {5.0f, 2.0f, 4.0f});
    box(Glass, {0.0f, 9.2f, 2.05f}, {2.5f, 0.8f, 0.10f});
    glPushMatrix(); glTranslatef(-2.2f, 6.8f, 0.0f); glRotatef(-24.0f, 0.0f, 0.0f, 1.0f); box(Steel, {}, {0.8f, 5.5f, 0.8f}); glPopMatrix();
    glPushMatrix(); glTranslatef(2.2f, 6.8f, 0.0f); glRotatef(24.0f, 0.0f, 0.0f, 1.0f); box(Steel, {}, {0.8f, 5.5f, 0.8f}); glPopMatrix();
    glPushMatrix(); glTranslatef(0.0f, 1.3f, 0.0f); glRotatef(32.0f, 1.0f, 0.0f, 0.0f); box(White, {}, {1.0f, 4.0f, 1.0f}); glPopMatrix();
    box(Yellow, {-1.0f, 9.3f, 2.15f}, {0.35f, 0.35f, 0.12f});
    box(Yellow, {1.0f, 9.3f, 2.15f}, {0.35f, 0.35f, 0.12f});
}

void hingedDoor(float side, float angle) {
    const glm::vec3 hinge{DoorHingeX, DoorHingeY, side * DoorHingeZ};
    glPushMatrix();
    move(hinge); // T(p)
    glRotatef(side * angle, 0.0f, 1.0f, 0.0f); // R
    move(-hinge); // T(-p)
    box(Orange, {DoorHingeX-DoorHalfLength, DoorHingeY, side*DoorHingeZ},
        {2*DoorHalfLength, 2*DoorHalfHeight, 2*DoorHalfThickness});
    glPopMatrix();
    // The short bracket attaches the outside hinge to the tapered shell.
    box(Steel, {DoorHingeX, DoorHingeY, side*0.95f}, {0.12f,0.12f,0.18f});
}

void visitorDisplay() {
    box(Concrete, {DisplayOrigin.x, 0.25f, DisplayOrigin.z}, {10.0f, 0.5f, 9.0f});
    glPushMatrix();
    move(DisplayOrigin + CarOffset);
    glRotatef(DisplayYaw, 0.0f, 1.0f, 0.0f);
    carBody(Orange);
    carWheels();
    glPopMatrix();

    glPushMatrix();
    move(DisplayOrigin + glm::vec3{0.0f, 1.25f, -2.0f});
    box(Steel, {0.0f, -0.75f, 0.0f}, {3.8f, 1.5f, 2.8f});
    robotLandmark();
    glPopMatrix();
}

void addBuildingCollider(Context& ctx, const Building& building) {
    const glm::vec3 half{building.size.x * 0.5f, 0.0f, building.size.z * 0.5f};
    ctx.addCollider(building.origin - half,
                    building.origin + half + glm::vec3{0.0f, building.size.y, 0.0f});
}

void approach(const Building& building, float halfWidth) {
    surface(Concrete, building.origin.x - halfWidth, building.origin.x + halfWidth,
            front(building), JunctionBack, 0.035f);
}

void pedestrianNetwork(float halfDepth) {
    surface(Road, -NearDrive, NearDrive, front(Hall), halfDepth, 0.03f);
    surface(Concrete, Paint.origin.x - 3.0f, -NearDrive, JunctionBack, JunctionFront, 0.035f);
    surface(Concrete, NearDrive, Office.origin.x + 3.0f, JunctionBack, JunctionFront, 0.035f);
    approach(Paint, 3.0f);
    approach(Office, 3.0f);
    surface(Concrete, NearDrive, DisplayOrigin.x - 5.0f, 31.0f, 35.0f, 0.035f);
    surface(Concrete, -7.0f, -NearDrive, 39.5f, 44.5f, 0.035f);

    for (float z : {0.0f, 8.0f, 16.0f, 27.0f, 38.0f, 46.0f}) {
        if (z + 1.0f < halfDepth) surface(Yellow, -0.08f, 0.08f, z - 1.0f, z + 1.0f, 0.04f);
    }
    for (int stripe = -3; stripe <= 3; ++stripe) {
        const float x = static_cast<float>(stripe);
        surface(White, x - 0.26f, x + 0.26f, JunctionBack + 0.5f, JunctionFront - 0.5f, 0.04f);
    }
}

void plantedIsland(float x, float z, float size, float yaw) {
    surface(Planting, x - 2.5f, x + 2.5f, z - 2.0f, z + 2.0f, 0.04f);
    glPushMatrix();
    glTranslatef(x, 0.04f, z);
    glRotatef(yaw, 0.0f, 1.0f, 0.0f);
    glScalef(size, size, size);
    tree();
    glPopMatrix();
}

void logisticsYards(float halfWidth, float halfDepth) {
    constexpr float Inner = 17.0f;
    for (float side : {-1.0f, 1.0f}) {
        const float outer = halfWidth - 2.0f;
        const float left = side < 0.0f ? -outer : Inner;
        const float right = side < 0.0f ? -Inner : outer;
        surface(Gravel, left, right, -halfDepth + 2.0f, -4.0f);
        // Loading cross-aisle and an exterior lane back to the front junction.
        surface(Concrete, left, right, -7.0f, -4.0f, 0.03f);
        const float lane = side * (halfWidth - 3.0f);
        surface(Concrete, lane - 1.0f, lane + 1.0f, -4.0f, JunctionBack);
        if (side < 0.0f)
            surface(Concrete, lane - 1.0f, Paint.origin.x - 3.0f, JunctionBack, JunctionFront, 0.035f);
        else
            surface(Concrete, Office.origin.x + 3.0f, lane + 1.0f, JunctionBack, JunctionFront, 0.035f);
        for (float x = Inner + 5.0f; x + 3.0f < outer; x += 10.0f) {
            for (float z = -halfDepth + 7.0f; z < -8.0f; z += 10.0f) {
                const float cx = side * x;
                surface(Concrete, cx - 3.0f, cx + 3.0f, z - 3.0f, z + 3.0f, 0.035f);
                // Four powered cargo platforms replace the static crates on the inner row.
                if (side > 0 && x == 22.0f) continue;
                for (float offset : {-1.0f, 1.0f}) {
                    glPushMatrix();
                    glTranslatef(cx + offset, 0.635f, z);
                    glRotatef(offset * 12.0f * side, 0.0f, 1.0f, 0.0f);
                    crate();
                    glPopMatrix();
                }
            }
        }
    }

    const float back = -halfDepth + 4.0f;
    surface(GrassAlt, -16.0f, 16.0f, back - 2.5f, back + 2.5f);
    for (float x : {-11.0f, 0.0f, 11.0f}) plantedIsland(x, back, 0.8f, x * 4.0f);
}

void parking(float halfWidth) {
    constexpr float Inner = 8.0f;
    constexpr float Back = 28.0f;
    constexpr float Front = 38.0f;
    const float outer = halfWidth - 3.0f;
    surface(Road, -outer, -Inner, Back, Front);
    surface(Concrete, -outer, -Inner, 25.0f, Back);
    surface(Concrete, -Inner, -NearDrive, 25.0f, Back, 0.035f);
    for (float x = Inner; x <= outer; x += 4.0f) {
        surface(White, -x - 0.06f, -x + 0.06f, Back + 0.2f, Back + 5.2f, 0.04f);
    }
    for (float x : {-14.0f, -22.0f, -30.0f}) {
        glPushMatrix();
        glTranslatef(x, 0.025f + 0.36f * 0.65f, 31.0f);
        glRotatef(90.0f, 0.0f, 1.0f, 0.0f);
        glScalef(0.65f, 0.65f, 0.65f);
        carBody(x == -22.0f ? Cyan : White);
        carWheels();
        glPopMatrix();
    }
}

void landscape(float halfWidth, float halfDepth) {
    // Keep tree canopies clear of the inspection-car loop.
    plantedIsland(25.0f, 32.0f, 0.8f, 70.0f);
    plantedIsland(30.0f, 38.0f, 0.85f, 120.0f);
    for (float x = 18.0f; x + 3.0f < halfWidth; x += 9.0f)
        plantedIsland(-x, halfDepth - 5.0f, 0.9f, x * 3.0f);

    for (float x : {-11.0f, 11.0f}) {
        for (float z : {-3.0f, 9.0f, 18.0f}) {
            if (x < 0.0f && z == -3.0f) continue; // demonstration workcell
            plantedIsland(x, z, 0.68f, z * 4.0f);
        }
    }
    for (float x : {-4.7f, 4.7f}) {
        for (float z : {-4.0f, 9.0f, 18.0f, 40.0f}) {
            glPushMatrix();
            glTranslatef(x, 0.0f, z);
            glRotatef(z * 7.0f, 0.0f, 1.0f, 0.0f);
            lamp();
            glPopMatrix();
        }
    }
}

void drawTrack(const InspectionTrack& track) {
    constexpr int Steps = InspectionTrack::Count * 32;
    setColor(Road);
    glBegin(GL_QUAD_STRIP);
    glNormal3f(0, 1, 0);
    for (int i = 0; i <= Steps; ++i) {
        const float u = static_cast<float>(i) / 32.0f;
        const auto p = track.pointAt(u);
        const auto t = glm::normalize(track.tangentAt(u));
        const glm::vec3 across{-t.z, 0, t.x};
        const auto a = p - 1.65f * across;
        const auto b = p + 1.65f * across;
        glVertex3f(a.x, TrackSurface, a.z);
        glVertex3f(b.x, TrackSurface, b.z);
    }
    glEnd();
    // A small paved spur joins the track area to the existing cross-path.
    surface(Concrete, 22.0f, 26.0f, JunctionFront, 25.0f, 0.035f);
}

void trackOverlay(const InspectionTrack& track) {
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_LINE_BIT);
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glLineWidth(3.0f);
    setColor(Cyan);
    glBegin(GL_LINE_STRIP);
    for (int i = 0; i <= InspectionTrack::Count * 48; ++i) {
        const auto p = track.pointAt(static_cast<float>(i)/48.0f);
        glVertex3f(p.x, p.y, p.z);
    }
    glEnd();
    for (const auto& curve : track.segments) {
        setColor(Yellow);
        glBegin(GL_LINE_STRIP);
        for (auto p : {curve.p0, curve.p1, curve.p2, curve.p3}) glVertex3f(p.x, p.y+0.25f, p.z);
        glEnd();
        for (auto p : {curve.p0, curve.p1, curve.p2}) {
            box(p == curve.p0 ? Cyan : Yellow, p + glm::vec3{0,0.25f,0}, {0.32f,0.32f,0.32f});
        }
    }
    glPushMatrix();
    // Independently calculated de Casteljau midpoint of segment zero.
    glTranslatef(26.9375f, 0.15f, 25.375f);
    setColor(White);
    shapes::sphere(0.32f, 12, 8);
    glPopMatrix();
    glPopAttrib();
}

void inspectionCar(const InspectionTrack& track, float distance, float spin) {
    const float u = track.parameterAt(distance);
    const auto p = track.pointAt(u);
    const auto tangent = track.tangentAt(u);
    glPushMatrix();
    move({p.x,TrackSurface + WheelRadius*VehicleScale,p.z});
    // Car local +X is its forward direction.
    glRotatef(std::atan2(-tangent.z, tangent.x) * 180.0f/Pi, 0,1,0);
    glScalef(VehicleScale, VehicleScale, VehicleScale);
    carBody(Cyan);
    carWheels(spin);
    for (float z : {-0.65f,0.65f}) box(White, {2.28f,0.12f,z}, {0.12f,0.16f,0.25f});
    glPopMatrix();
}

void inspectionBarrier(const InspectionTrack& track, float angle) {
    const auto p = track.segments[0].p3;
    const auto t = track.segments[0].tangent(1.0f);
    glPushMatrix();
    move({p.x,TrackSurface,p.z});
    glRotatef(std::atan2(-t.z,t.x)*180.0f/Pi,0,1,0);
    box(Steel, {0,0.65f,2.0f}, {0.45f,1.3f,0.45f});
    const glm::vec3 hinge{0,1.3f,2.0f};
    glPushMatrix();
    move(hinge); // T(p)
    glRotatef(angle,1,0,0); // R
    move(-hinge); // T(-p)
    for (int i=0; i<10; ++i)
        box(i%2 ? White : Orange, {0,1.3f,1.81f-i*0.38f}, {0.15f,0.18f,0.38f});
    glPopMatrix();
    glPopMatrix();
}

void animatedDoors(float angle) {
    glPushMatrix();
    move(DisplayOrigin + CarOffset);
    glRotatef(DisplayYaw,0,1,0);
    for (float side : {-1.0f,1.0f}) hingedDoor(side,angle);
    glPopMatrix();
}

void rollupShutter(float opening) {
    glPushMatrix();
    move(Hall.origin);
    // Slats disappear into the overhead housing rather than crossing the roof.
    for (int i=0; i<12; ++i) {
        const float bottom = i*0.4f + 4.8f*opening;
        const float height = std::clamp(4.8f-bottom,0.0f,0.4f);
        if (height > 0.0f) box(Concrete, {0,bottom+height*0.5f,14.19f}, {7.3f,height-std::min(0.025f,height*0.25f),0.12f});
    }
    glPopMatrix();
}

void cargoLifts(float time, float halfDepth) {
    for (int i=0; i<4; ++i) {
        glPushMatrix();
        glTranslatef(22.0f,0.035f,-halfDepth+7.0f+i*10.0f);
        const float h = liftHeight(time,i);
        box(Steel, {0,0.13f,0}, {4.8f,0.26f,3.8f});
        for (float x : {-1.4f,1.4f}) {
            box(Steel,{x,h*0.5f,0},{0.26f,h,0.26f});
            box(Concrete,{x,h*0.75f,0},{0.15f,h*0.5f+0.1f,0.15f});
        }
        box(Orange,{0,h+0.18f,0},{4.4f,0.24f,3.4f});
        for (float x : {-1.0f,1.0f}) {
            glPushMatrix();
            glTranslatef(x,h+0.9f,0);
            crate();
            glPopMatrix();
        }
        glPopMatrix();
    }
}

void weldingCell() {
    surface(Concrete,-14.5f,-7.0f,-6.0f,0.5f,0.035f);
    box(Steel,{WeldOrigin.x,0.7f,WeldOrigin.z},{2.1f,1.4f,1.4f});
    box(Concrete,{WeldOrigin.x,1.52f,WeldOrigin.z},{1.6f,0.24f,0.9f});
    box(Orange,{WeldOrigin.x,2.25f,WeldOrigin.z-1.0f},{0.28f,1.5f,0.28f});
    box(Steel,{WeldOrigin.x,2.8f,WeldOrigin.z-0.65f},{0.22f,0.22f,0.9f});
    box(Blue,{WeldOrigin.x,2.25f,WeldOrigin.z-0.3f},{0.24f,1.0f,0.24f});
    box(Steel,{WeldOrigin.x,1.75f,WeldOrigin.z-0.15f},{0.16f,0.20f,0.30f});
}

void industrialArm(float shoulder, float elbow) {
    // A separate loading demonstration beside the assembly hall. All links
    // are relative to their parent's joint, never to precomputed world points.
    glPushMatrix();
    glTranslatef(-12.5f,0.0f,4.0f);
    box(Steel,{0,0.25f,0},{2.1f,0.5f,2.1f});
    box(Orange,{0,1.05f,0},{1.1f,1.6f,1.1f});
    glPushMatrix();
    glTranslatef(0,1.9f,0);
    glRotatef(shoulder,0,0,1);
    box(Steel,{}, {0.85f,0.85f,0.95f});
    box(Orange,{0,1.25f,0},{0.65f,2.5f,0.65f});
    glPushMatrix();
    glTranslatef(0,2.5f,0);
    glRotatef(elbow,0,0,1);
    box(Steel,{}, {0.7f,0.7f,0.8f});
    box(Yellow,{0,1.0f,0},{0.45f,2.0f,0.45f});
    glTranslatef(0,2.0f,0);
    box(Steel,{}, {0.8f,0.35f,0.8f});
    for (float side : {-1.0f,1.0f}) box(Steel,{side*0.28f,0.35f,0},{0.18f,0.7f,0.5f});
    // The gripper carries a small stamped panel through the inspection stroke.
    box(Cyan, {0,0.58f,0}, {0.38f,0.30f,0.55f});
    glPopMatrix();
    glPopMatrix();
    glPopMatrix();
}

void drawSparks(const WeldingSparks& sparks) {
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_LINE_BIT);
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glLineWidth(2.0f);
    glBegin(GL_LINES);
    for (const auto& spark : sparks.particles) {
        const float young = 1.0f - spark.age / spark.life;
        const auto p = spark.position;
        const auto tail = p - spark.velocity*(0.012f+0.022f*young);
        glColor3f(1,0.25f+0.75f*young,0.45f*young);
        glVertex3f(p.x,p.y,p.z);
        glColor3f(0.8f,0.12f,0.02f);
        glVertex3f(tail.x,tail.y,tail.z);
    }
    glEnd();
    glPopAttrib();
}

class CarFactoryZone final : public Zone {
public:
    void init(Context& ctx) override {
        const auto& plot = ctx.plot();
        halfDepth_ = plot.depth * 0.5f;
        track_.build();
        if (!arm_.load(ctx.assetPath("assets/arm-keyframes.txt"))) ctx.log("Using built-in arm keyframes");
        reset();
        scenery_ = glGenLists(1);
        glNewList(scenery_, GL_COMPILE);
        drawScene(plot);
        drawTrack(track_);
        weldingCell();
        glEndList();
        for (const auto& building : {Hall, Paint, Office}) addBuildingCollider(ctx, building);
        ctx.addCollider(DisplayOrigin + glm::vec3{-5.0f, 0.0f, -4.5f},
                        DisplayOrigin + glm::vec3{5.0f, 0.5f, 4.5f});
        ctx.log("Car factory assembly campus on " + plot.id);
    }

    void reset() override {
        time_ = distance_ = spin_ = 0.0f;
        doors_ = DoorMotion{};
        showTrack_ = false;
        sparks_.reset();
    }

    void onKey(int key) override {
        if (key == 'o') doors_.toggle();
        if (key == 'p') showTrack_ = !showTrack_;
    }

    void update(const citylab::Frame& frame) override {
        time_ = static_cast<float>(frame.time);
        distance_ = std::fmod(distance_ + TrackSpeed*frame.dt,track_.length());
        spin_ = std::fmod(spin_ - TrackSpeed*frame.dt/(WheelRadius*VehicleScale)*180.0f/Pi,360.0f);
        doors_.update(frame.dt);
        sparks_.update(frame.dt);
    }

    void draw(const Context&) const override {
        glCallList(scenery_);
        inspectionCar(track_,distance_,spin_);
        inspectionBarrier(track_,barrierAngle(track_,distance_));
        animatedDoors(doors_.angle);
        rollupShutter(shutterOpening(time_));
        cargoLifts(time_,halfDepth_);
        industrialArm(arm_.shoulderAt(time_),ElbowCenter+ElbowAmplitude*std::sin(2.0f*Pi*time_/ArmPeriod));
        drawSparks(sparks_);
        if (showTrack_) trackOverlay(track_);
    }

private:
    static void drawScene(const PlotInfo& plot) {
        const float halfWidth = plot.width * 0.5f;
        const float halfDepth = plot.depth * 0.5f;
        surface(Grass, -halfWidth, halfWidth, -halfDepth, halfDepth, 0.0f);
        pedestrianNetwork(halfDepth);
        logisticsYards(halfWidth, halfDepth);
        parking(halfWidth);
        landscape(halfWidth, halfDepth);

        assemblyHall();
        paintShop();
        office();
        visitorDisplay();

        surface(Concrete, -17.0f, -7.0f, 39.5f, 44.5f, 0.035f);
        for (float x : {-16.0f, -8.0f})
            for (float z : {40.0f, 44.0f}) box(Orange, {x, 1.65f, z}, {0.32f, 3.3f, 0.32f});
        glPushMatrix();
        glTranslatef(-12.0f, 3.3f, 42.0f);
        sawRoof(9.0f, 5.0f, 1.4f);
        glPopMatrix();
    }

    GLuint scenery_ = 0;
    InspectionTrack track_;
    ArmCycle arm_;
    DoorMotion doors_;
    WeldingSparks sparks_;
    float time_ = 0.0f, distance_ = 0.0f, spin_ = 0.0f, halfDepth_ = 50.0f;
    bool showTrack_ = false;
};

}  // namespace
}  // namespace team28

CITYLAB_REGISTER_ZONE(team28::CarFactoryZone);
