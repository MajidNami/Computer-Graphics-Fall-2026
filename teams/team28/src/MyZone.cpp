#include <citylab/CityLab.h>

#include <array>
#include <cmath>
#include <string>

namespace team28 {
namespace {

using citylab::Context;
using citylab::PlotInfo;
using citylab::Zone;
namespace shapes = citylab::shapes;

struct Color { float r, g, b; };
struct Part { glm::vec3 position, scale; float yaw; };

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

void floorPatch(Color c, float x, float z, float width, float depth) {
    glPushMatrix();
    glTranslatef(x, 0.01f, z);
    setColor(c);
    shapes::plane(width, depth);
    glPopMatrix();
}

void roadBetween(glm::vec2 a, glm::vec2 b, float width) {
    const glm::vec2 d = b - a;
    glPushMatrix();
    glTranslatef((a.x + b.x) * 0.5f, 0.025f, (a.y + b.y) * 0.5f);
    glRotatef(std::atan2(d.x, d.y) * 57.29578f, 0.0f, 1.0f, 0.0f);
    setColor(Road);
    shapes::plane(width, glm::length(d));
    glPopMatrix();
}

void windowBand(float x, float y, float z, float count, float spacing) {
    for (int i = 0; i < count; ++i) {
        const float offset = (i - (count - 1.0f) * 0.5f) * spacing;
        box(Glass, {x + offset, y, z}, {1.8f, 1.4f, 0.08f});
        box(Steel, {x + offset, y, z - 0.07f}, {0.08f, 1.5f, 0.10f});
    }
}

// A closed 12-face car body, built vertex by vertex.
void carBody() {
    const std::array<glm::vec3, 8> v{{
        {-2.6f, 0.0f, -1.0f}, {2.6f, 0.0f, -1.0f}, {2.6f, 0.0f, 1.0f}, {-2.6f, 0.0f, 1.0f},
        {-1.55f, 1.0f, -0.75f}, {1.55f, 1.0f, -0.75f}, {1.55f, 1.0f, 0.75f}, {-1.55f, 1.0f, 0.75f}}};
    setColor(Orange);
    glNormal3f(0.0f, 1.0f, 0.0f);
    glBegin(GL_TRIANGLES);
    const int faces[12][3] = {{0,1,5},{0,5,4},{1,2,6},{1,6,5},{2,3,7},{2,7,6},
                              {3,0,4},{3,4,7},{4,5,6},{4,6,7},{3,2,1},{3,1,0}};
    for (const auto& face : faces) for (int i : face) glVertex3f(v[i].x, v[i].y, v[i].z);
    glEnd();
    box(Dark, {0.0f, 1.02f, -0.03f}, {2.1f, 0.08f, 1.25f});
}

// A closed 10-face sloped roof used by the visitor building.
void sawRoof(float width, float depth, float height) {
    const float x = width * 0.5f, z = depth * 0.5f;
    setColor(Blue);
    glNormal3f(0.0f, 1.0f, 0.0f);
    glBegin(GL_QUADS);
    for (int side : {-1, 1}) {
        const float sx = side * x;
        glVertex3f(sx, 0.0f, -z); glVertex3f(sx, height, -z);
        glVertex3f(sx, height, z); glVertex3f(sx, 0.0f, z);
    }
    glVertex3f(-x, height, -z); glVertex3f(x, height, -z); glVertex3f(x, 0.0f, -z); glVertex3f(-x, 0.0f, -z);
    glVertex3f(-x, 0.0f, z); glVertex3f(x, 0.0f, z); glVertex3f(x, height, z); glVertex3f(-x, height, z);
    glVertex3f(-x, 0.0f, -z); glVertex3f(-x, 0.0f, z); glVertex3f(x, 0.0f, z); glVertex3f(x, 0.0f, -z);
    glVertex3f(-x, height, -z); glVertex3f(-x, height, z); glVertex3f(x, height, z); glVertex3f(x, height, -z);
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

void assemblyHall(glm::vec3 origin) {
    glPushMatrix();
    move(origin);
    // Root -> level 2 bay -> level 3 windows and machines.
    glPushMatrix();
    box(White, {0.0f, 8.0f, 0.0f}, {30.0f, 16.0f, 28.0f});
    box(Steel, {0.0f, 16.4f, 0.0f}, {31.0f, 0.8f, 29.0f});
    for (int bay = -1; bay <= 1; ++bay) {
        glPushMatrix();
        glTranslatef(bay * 9.0f, 0.0f, 0.0f);
        windowBand(0.0f, 9.0f, 14.15f, 4, 3.5f);
        windowBand(0.0f, 9.0f, -14.15f, 4, 3.5f);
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
    glPopMatrix();
}

void paintShop(glm::vec3 origin) {
    glPushMatrix(); move(origin);
    box(Concrete, {0.0f, 5.0f, 0.0f}, {22.0f, 10.0f, 19.0f});
    box(Blue, {0.0f, 10.3f, 0.0f}, {23.0f, 0.6f, 20.0f});
    for (int x : {-7, 0, 7}) windowBand(static_cast<float>(x), 5.5f, 9.58f, 2, 2.5f);
    for (int i = -1; i <= 1; ++i) {
        box(Orange, {i * 6.0f, 4.0f, 9.7f}, {1.2f, 7.0f, 0.16f});
    }
    glPopMatrix();
}

void office(glm::vec3 origin) {
    glPushMatrix(); move(origin);
    box(White, {0.0f, 3.0f, 0.0f}, {16.0f, 6.0f, 12.0f});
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

class CarFactoryZone final : public Zone {
public:
    void init(Context& ctx) override {
        plot_ = ctx.plot();
        halfWidth_ = plot_.width * 0.5f;
        halfDepth_ = plot_.depth * 0.5f;
        scenery_ = glGenLists(1);
        glNewList(scenery_, GL_COMPILE);
        drawScene();
        glEndList();
        ctx.addCollider({-15.0f, 0.0f, -34.0f}, {15.0f, 16.0f, -6.0f});
        ctx.addCollider({-11.0f, 0.0f, -3.0f}, {11.0f, 10.0f, 15.0f});
        ctx.addCollider({-8.0f, 0.0f, 20.0f}, {8.0f, 6.0f, 30.0f});
        ctx.log("Car factory assembly campus on " + plot_.id);
    }

    void draw(const Context&) const override { glCallList(scenery_); }

private:
    void drawScene() const {
        floorPatch(Grass, 0.0f, 0.0f, plot_.width, plot_.depth);
        floorPatch(GrassAlt, -28.0f, -30.0f, 18.0f, 28.0f);
        floorPatch(GrassAlt, 28.0f, -30.0f, 18.0f, 28.0f);
        floorPatch(Concrete, 0.0f, 43.0f, 10.0f, 12.0f);
        roadBetween({0.0f, halfDepth_}, {0.0f, -35.0f}, 6.0f);
        roadBetween({0.0f, 8.0f}, {-29.0f, 8.0f}, 5.0f);
        roadBetween({0.0f, 8.0f}, {29.0f, 8.0f}, 5.0f);
        roadBetween({-29.0f, 8.0f}, {-29.0f, -31.0f}, 5.0f);
        roadBetween({29.0f, 8.0f}, {29.0f, -31.0f}, 5.0f);

        assemblyHall({0.0f, 0.0f, -22.0f});
        paintShop({-25.0f, 0.0f, 8.0f});
        office({25.0f, 0.0f, 8.0f});

        glPushMatrix();
        glTranslatef(0.0f, 0.0f, 31.0f);
        box(Concrete, {0.0f, 0.25f, 0.0f}, {12.0f, 0.5f, 8.0f});
        // T(-p), R, T(p): the car door rotates around its hinge.
        glPushMatrix(); glTranslatef(-2.6f, 1.0f, 0.0f); // T(-p), p is the hinge
        glRotatef(-28.0f, 0.0f, 1.0f, 0.0f); // R
        glTranslatef(2.6f, -1.0f, 0.0f); // T(p)
        box(Orange, {2.6f, 1.0f, 0.0f}, {0.25f, 2.0f, 3.0f}); glPopMatrix();
        glPushMatrix(); glTranslatef(2.6f, 1.0f, 0.0f); // T(-p), p is the hinge
        glRotatef(28.0f, 0.0f, 1.0f, 0.0f); // R
        glTranslatef(-2.6f, -1.0f, 0.0f); // T(p)
        box(Orange, {-2.6f, 1.0f, 0.0f}, {0.25f, 2.0f, 3.0f}); glPopMatrix();
        carBody();
        glPopMatrix();

        // Reusable geometry. All placement data is stored as instances.
        const std::array<Part, 6> trees{{{{-34,0,-37},{1,1,1},0},{{-27,0,-37},{0.9f,1.1f,0.9f},12},{{34,0,-37},{1.2f,1,1.2f},0},{{27,0,-37},{0.8f,1.2f,0.8f},-10},{{-34,0,22},{1,1,1},0},{{34,0,22},{1,1,1},0}}};
        for (const auto& item : trees) { glPushMatrix(); move(item.position); glScalef(item.scale.x,item.scale.y,item.scale.z); glRotatef(item.yaw,0,1,0); tree(); glPopMatrix(); }
        const std::array<Part, 6> lamps{{{{-18,0,38},{1,1,1},0},{{18,0,38},{1,1,1},0},{{-18,0,18},{1,1,1},0},{{18,0,18},{1,1,1},0},{{-18,0,-2},{1,1,1},0},{{18,0,-2},{1,1,1},0}}};
        for (const auto& item : lamps) { glPushMatrix(); move(item.position); glScalef(item.scale.x,item.scale.y,item.scale.z); lamp(); glPopMatrix(); }
        for (int x : {-28, -24, 24, 28}) for (int z : {-31, -27}) { glPushMatrix(); glTranslatef(static_cast<float>(x), 1.0f, static_cast<float>(z)); glRotatef((x+z)*2.0f,0,1,0); crate(); glPopMatrix(); }
        glPushMatrix(); glTranslatef(0.0f, 0.0f, 43.0f); sawRoof(9.0f, 5.0f, 1.5f); glPopMatrix();
        for (int x : {-4, 4}) box(Orange, {static_cast<float>(x), 2.5f, 45.0f}, {0.5f, 5.0f, 0.5f});
        glPushMatrix(); glTranslatef(0.0f, 0.0f, 31.0f); glScalef(1.2f,1.2f,1.2f); robotLandmark(); glPopMatrix();
    }

    PlotInfo plot_{};
    float halfWidth_ = 40.0f;
    float halfDepth_ = 50.0f;
    GLuint scenery_ = 0;
};

}  // namespace
}  // namespace team28

CITYLAB_REGISTER_ZONE(team28::CarFactoryZone);
