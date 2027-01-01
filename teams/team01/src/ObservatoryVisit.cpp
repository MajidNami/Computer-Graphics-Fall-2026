#include "ObservatoryVisit.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace team01::observatory {
namespace {

using namespace mesh;
using namespace citylab;

constexpr Color steel{0.25f, 0.34f, 0.41f};
constexpr Color ivory{0.79f, 0.80f, 0.75f};
constexpr Color timber{0.52f, 0.35f, 0.22f};
constexpr Color amber{0.93f, 0.69f, 0.31f};
constexpr Color graphite{0.095f, 0.14f, 0.21f};

constexpr float back = -3.45f;
constexpr float front = 4.95f;
constexpr float stairLeft = 9.40f;
constexpr float centerLeft = 12.54f;
constexpr float centerRight = 12.80f;
constexpr float stairRight = 15.90f;
constexpr float upperFlightLeft = 13.88f;
constexpr float landingBack = -6.00f;
constexpr float terraceHalf = 8.90f;
constexpr float terraceFront = 22.20f;
constexpr float terraceBack = 12.65f;
constexpr float roof = levels.back();
constexpr float orbitersZ = 19.55f;
constexpr float viewerZ = 17.50f;
constexpr std::array<float, 4> scopeXs{-6.35f, -2.13f, 2.13f, 6.35f};
constexpr float roofRadius = 18.55f;
constexpr float deckGap = .501f;
constexpr float slabRadius = innerRadius + .14f;
constexpr float receptionPortal = 2.64f;
constexpr float clerestoryHalf = 6.35f;
constexpr float pendulumZ = -1.65f;
constexpr float imagingWallZ = -5.23f;
constexpr float imagingX = -2.85f;
constexpr float highRoofBottom = receptionCrown - .40f;

struct Opening { float left, right, back, front; };
constexpr Opening atrium{stairLeft, stairRight, landingBack, front};
constexpr Opening roofOpening{upperFlightLeft, stairRight, -2.27f, front};

float rightFlightStart(std::size_t level) {
    return level + 2 == levels.size() ? upperFlightLeft : centerRight;
}

struct Block {
    float x0, x1, z0, z1, bottom, top;
    void draw() const {
        box((x0 + x1) / 2, (bottom + top) / 2, (z0 + z1) / 2,
            x1 - x0, top - bottom, z1 - z0);
    }
    void collide(Context& ctx, const PlotLayout& plot) const {
        ctx.addCollider({plot.observatoryX + x0, bottom, plot.observatoryZ + z0},
                        {plot.observatoryX + x1, top, plot.observatoryZ + z1});
    }
};

constexpr Block receptionFloor{-receptionHalfWidth, receptionHalfWidth, receptionBack,
                               receptionFront + .67f, 0, levels[0]};
constexpr Block pendulumBase{-2.15f, 2.15f, pendulumZ - 2.15f, pendulumZ + 2.15f, levels[0], .64f};

constexpr std::array<Block, 5> partitions{{
    {-11.35f, -7.05f, 3.44f, 3.65f, levels[1], levels[1]+3.76f},
    {-2.70f, 3.58f, 3.44f, 3.65f, levels[1], levels[1]+3.76f},
    {-11.35f, -5.70f, 4.12f, 4.36f, levels[2], levels[2]+3.85f},
    {1.45f, 7.30f, 4.12f, 4.36f, levels[2], levels[2]+3.85f},
    {-5.65f, -.05f, imagingWallZ-.22f, imagingWallZ, levels[2], levels[2]+4.02f},
}};

constexpr float queueRailX = ticketDeskX - 2.48f;
constexpr float queueRailBack = 22.56f;
constexpr float queueRailFront = 24.91f;
constexpr float waitingBenchX = 7.30f;
constexpr float waitingBenchZ = 20.45f;
constexpr float waitingBenchWidth = 3.86f;

template<class Emit>
void receptionWallBounds(const Emit& emit, bool frontage) {
    const float z0 = frontage ? receptionFront - .30f : receptionBack;
    for (const float side : {-1.f, 1.f}) {
        const float x0 = side < 0.f ? -receptionHalfWidth : receptionPortal;
        const float x1 = side < 0.f ? -receptionPortal : receptionHalfWidth;
        emit(Block{x0, x1, z0, z0 + .30f, levels[0], receptionRoof});
    }
}

template<class Emit>
void receptionSideWalls(const Emit& emit) {
    emit(Block{-receptionHalfWidth, -receptionHalfWidth + .30f, receptionBack, receptionFront, levels[0], receptionRoof});
    emit(Block{receptionHalfWidth - .30f, receptionHalfWidth, receptionBack, receptionFront, levels[0], receptionRoof});
}

template<class Emit>
void receptionRoofs(const Emit& emit) {
    emit(Block{-receptionHalfWidth-.38f, -clerestoryHalf, receptionBack-.18f, receptionFront+.44f, receptionRoof-.30f, receptionRoof});
    emit(Block{clerestoryHalf, receptionHalfWidth+.38f, receptionBack-.18f, receptionFront+.44f, receptionRoof-.30f, receptionRoof});
    emit(Block{-clerestoryHalf-.32f, clerestoryHalf+.32f, receptionBack-.18f, receptionFront+.74f, highRoofBottom, receptionCrown});
}

void drawPartition(const Block& p) {
    tint(ivory);
    p.draw();
    const bool across = p.x1 - p.x0 > p.z1 - p.z0;
    const float x = (p.x1 + p.x0) * .5f;
    const float z = (p.z1 + p.z0) * .5f;
    const float w = p.x1 - p.x0;
    const float d = p.z1 - p.z0;
    tint(navy);
    box(x, p.bottom + .16f, z, w + .034f, .32f, d + .034f);
    tint(bronze);
    box(x, p.top - .04f, z, w + .045f, .08f, d + .045f);
    tint(timber);
    if (across) box(p.x1-.12f, (p.top+p.bottom)*.5f, z, .28f, p.top-p.bottom, d+.062f);
    else box(x, (p.top+p.bottom)*.5f, p.z1-.12f, w+.062f, p.top-p.bottom, .28f);
}

// The same tread extents are sent to the renderer and the walking collision engine.
template<class Emit>
void stairGeometry(const Emit& emit) {
    constexpr int steps = stairTreads;
    for (std::size_t level = 0; level + 1 < levels.size(); ++level) {
        const float y = levels[level], top = levels[level + 1];
        const float mid = (y + top) / 2;
        emit(Block{stairLeft, stairRight, landingBack, back, mid - .22f, mid}, false);
        for (const int flight : {0, 1}) {
            const float x0 = flight == 0 ? stairLeft : rightFlightStart(level);
            const float x1 = flight == 0 ? centerLeft : stairRight;
            const float base = flight == 0 ? y : mid;
            for (int step = 0; step < steps; ++step) {
                const float a = static_cast<float>(step) / steps;
                const float b = static_cast<float>(step + 1) / steps;
                const float topY = base + (top - y) * .5f * b;
                const float z0 = flight == 0 ? front + (back - front) * b : back + (front - back) * a;
                const float z1 = flight == 0 ? front + (back - front) * a : back + (front - back) * b;
                emit(Block{x0, x1, z0, z1, topY - .24f, topY}, true);
            }
        }
    }
}

void drawTread(const Block& step, bool firstFlight) {
    const float z = firstFlight ? step.z1 : step.z0;
    const float direction = firstFlight ? 1.f : -1.f;
    tint(ivory);
    glBegin(GL_QUADS);
    glNormal3f(0, 1, 0);
    glVertex3f(step.x0, step.top, step.z1);
    glVertex3f(step.x1, step.top, step.z1);
    glVertex3f(step.x1, step.top, step.z0);
    glVertex3f(step.x0, step.top, step.z0);
    tint(timber);
    glNormal3f(0, 0, direction);
    const float left = firstFlight ? step.x0 : step.x1;
    const float right = firstFlight ? step.x1 : step.x0;
    glVertex3f(left, step.bottom, z);
    glVertex3f(right, step.bottom, z);
    glVertex3f(right, step.top, z);
    glVertex3f(left, step.top, z);
    tint(bronze);
    glNormal3f(0, 1, 0);
    const float inset = z - .048f * direction;
    const float near = std::max(z, inset), far = std::min(z, inset);
    glVertex3f(step.x0 + .07f, step.top + .003f, near);
    glVertex3f(step.x1 - .07f, step.top + .003f, near);
    glVertex3f(step.x1 - .07f, step.top + .003f, far);
    glVertex3f(step.x0 + .07f, step.top + .003f, far);
    glEnd();
}

void rail(glm::vec3 a, glm::vec3 b, float thickness) {
    const glm::vec3 delta = b - a;
    const auto middle = (a + b) * .5f;
    glPushMatrix();
    glTranslatef(middle.x, middle.y, middle.z);
    glRotatef(-std::atan2(delta.z, delta.x) * 180.f / pi, 0, 1, 0);
    glRotatef(std::atan2(delta.y, std::hypot(delta.x, delta.z)) * 180.f / pi, 0, 0, 1);
    shapes::box(glm::length(delta), thickness, thickness);
    glPopMatrix();
}

void drawTicketCounter() {
    const float y = levels[0];
    const float left = ticketDeskX - ticketDeskWidth / 2.f;
    constexpr float lowWidth = 1.10f;
    const float lowX = left + lowWidth * .5f;
    const float highX = ticketDeskX + lowWidth * .5f;
    const float highWidth = ticketDeskWidth - lowWidth;
    const float frontZ = ticketDeskZ + ticketDeskDepth * .5f;

    tint(graphite);
    box(ticketDeskX, y + .09f, ticketDeskZ, ticketDeskWidth - .10f, .18f, ticketDeskDepth - .14f);
    tint(navy);
    box(highX, y + .57f, ticketDeskZ, highWidth - .06f, 1.14f, ticketDeskDepth - .16f);
    box(lowX, y + .40f, ticketDeskZ, lowWidth - .05f, .80f, ticketDeskDepth - .16f);
    tint(timber);
    box(highX, y + .61f, frontZ - .077f, highWidth - .28f, .87f, .06f);
    box(lowX, y + .45f, frontZ - .077f, lowWidth - .18f, .57f, .06f);
    tint({.66f,.49f,.31f});
    for (int panel = 1; panel < 12; ++panel)
        box(highX + (static_cast<float>(panel)/12.f-.5f)*(highWidth-.28f), y + .61f,
            frontZ - .039f, .018f, .82f, .022f);
    tint(ivory);
    box(highX, y + 1.11f, ticketDeskZ, highWidth, .14f, ticketDeskDepth);
    box(lowX, y + .82f, ticketDeskZ, lowWidth, .12f, ticketDeskDepth);
    tint(bronze);
    box(highX, y + 1.025f, frontZ - .009f, highWidth - .06f, .024f, .028f);

    for (const float side : {-1.f, 1.f}) {
        const float serviceX = ticketDeskX + side * .82f;
        const float terminalX = serviceX + .36f;
        tint(graphite);
        box(terminalX, y + 1.205f, ticketDeskZ - .30f, .42f, .05f, .28f);
        box(terminalX, y + 1.35f, ticketDeskZ - .34f, .088f, .24f, .083f);
        glPushMatrix();
        glTranslatef(terminalX, y + 1.56f, ticketDeskZ - .34f);
        glRotatef(11.f, 1, 0, 0);
        box(0, 0, 0, .48f, .30f, .065f);
        tint(teal);
        box(0, .004f, -.035f, .424f, .247f, .009f);
        glPopMatrix();
        tint(steel);
        box(terminalX, y + 1.228f, frontZ - .22f, .145f, .095f, .22f);
        tint(teal);
        box(terminalX, y + 1.277f, frontZ - .25f, .102f, .008f, .072f);
    }

    tint(bronze);
    for (const float z : {queueRailBack, queueRailFront}) {
        box(queueRailX, y + .38f, z, .065f, .74f, .065f);
        box(queueRailX, y + .77f, z, .093f, .075f, .093f);
        tint(graphite);
        box(queueRailX, y + .024f, z, .26f, .048f, .26f);
        tint(bronze);
    }
    tint(navy);
    box(queueRailX, y + .75f, (queueRailBack + queueRailFront) * .5f,
        .036f, .065f, queueRailFront - queueRailBack);
}

void stairSoffit(float left, float right, float backY, float frontY) {
    // A continuous timber lining finishes the underside of each stone flight.
    const auto normal = glm::normalize(glm::vec3{0, back - front, frontY - backY});
    tint(timber);
    glBegin(GL_QUADS);
    glNormal3f(normal.x, normal.y, normal.z);
    glVertex3f(left, backY - .16f, back);
    glVertex3f(right, backY - .16f, back);
    glVertex3f(right, frontY - .16f, front);
    glVertex3f(left, frontY - .16f, front);
    glEnd();
}

template<class Emit>
void flatGuards(const Emit& emit) {
    for (const float y : {levels[1], levels[2]}) {
        for (const float x : {atrium.left - .10f, atrium.right})
            emit(Block{x, x + .10f, atrium.back, atrium.front, y, y + 1.12f});
        emit(Block{atrium.left, atrium.right, atrium.back - .10f, atrium.back, y, y + 1.12f});
    }
    for (std::size_t level = 0; level + 1 < levels.size(); ++level) {
        const float mid = (levels[level] + levels[level + 1]) / 2;
        emit(Block{stairLeft, stairRight, landingBack, landingBack + .12f, mid, mid + 1.12f});
        for (const float x : {stairLeft, stairRight - .10f})
            emit(Block{x, x + .10f, landingBack, back, mid, mid + 1.12f});
    }
    constexpr float deckTop = roof + .025f;
    for (const float x : {-terraceHalf, terraceHalf - .12f})
        emit(Block{x, x + .12f, 16.22f, terraceFront, deckTop, deckTop + 1.19f});
    emit(Block{-terraceHalf, terraceHalf, terraceFront - .12f, terraceFront, deckTop, deckTop + 1.19f});
}

// Recessed roof lobby around the last flight. Its south-facing opening leads onto the terrace.
template<class Emit>
void rooftopLobby(const Emit& emit) {
    constexpr float wallTop = roof + 2.95f;
    constexpr float end = front + .37f;
    constexpr float rear = roofOpening.back - .20f;
    emit(Block{roofOpening.left - .16f, roofOpening.left, rear, end, roof - .06f, wallTop});
    emit(Block{roofOpening.right, roofOpening.right + .16f, rear, end, roof - .06f, wallTop});
    emit(Block{roofOpening.left, roofOpening.right, rear, roofOpening.back, roof - .06f, wallTop});
    emit(Block{roofOpening.left - .22f, roofOpening.right + .22f, rear - .06f, end + .16f, wallTop, wallTop + .21f});
}

void drawFlatGuard(const Block& guard) {
    const bool across = guard.x1 - guard.x0 > guard.z1 - guard.z0;
    const float top = guard.top;
    const float start = across ? guard.x0 : guard.z0;
    const float end = across ? guard.x1 : guard.z1;
    const float mid = across ? (guard.z0 + guard.z1) / 2 : (guard.x0 + guard.x1) / 2;
    tint(bronze);
    if (across) rail({start, top, mid}, {end, top, mid}, .096f);
    else rail({mid, top, start}, {mid, top, end}, .096f);
    tint(steel);
    if (across) rail({start, top - .52f, mid}, {end, top - .52f, mid}, .067f);
    else rail({mid, top - .52f, start}, {mid, top - .52f, end}, .067f);
    for (const float at : {start + .075f, (start + end) / 2, end - .075f}) {
        if (across) box(at, (guard.bottom + top) / 2, mid, .115f, top - guard.bottom, .13f);
        else box(mid, (guard.bottom + top) / 2, at, .13f, top - guard.bottom, .115f);
    }
}

template<class Emit>
void roofGuards(const Emit& emit) {
    emit(wallSpan(deckGap, 2 * pi - deckGap, roofRadius - .21f, roofRadius, roof, roof + 1.16f, 28));
}

// Clip the circular slab into four convex pieces around each stair opening.
using Outline = std::vector<glm::vec2>;

Outline clip(const Outline& polygon, int axis, float limit, bool above) {
    Outline outline;
    const auto inside = [=](glm::vec2 p) { return above ? p[axis] >= limit : p[axis] <= limit; };
    for (std::size_t i = 0; i < polygon.size(); ++i) {
        const auto a = polygon[i], b = polygon[(i + 1) % polygon.size()];
        if (inside(a)) outline.push_back(a);
        if (inside(a) != inside(b)) outline.push_back(a + (b - a) * ((limit - a[axis]) / (b[axis] - a[axis])));
    }
    return outline;
}

void slab(float radius, float height, const Opening* opening) {
    constexpr int sides = 48;
    const float base = std::max(0.f, height - .24f);
    glPushMatrix();
    glTranslatef(0, base, 0);
    shapes::cylinder(radius, height - base, sides, opening == nullptr);
    glPopMatrix();
    if (!opening) return;

    Outline circle;
    for (int i = 0; i < sides; ++i) {
        const float angle = 2 * pi * i / sides;
        circle.emplace_back(radius * std::cos(angle), -radius * std::sin(angle));
    }
    const auto band = clip(clip(circle, 1, opening->back, true), 1, opening->front, false);
    const auto surface = [&](const Outline& polygon) {
        glBegin(GL_TRIANGLE_FAN);
        glNormal3f(0, 1, 0);
        for (const auto p : polygon) glVertex3f(p.x, height, p.y);
        glEnd();
        glBegin(GL_TRIANGLE_FAN);
        glNormal3f(0, -1, 0);
        for (auto v = polygon.rbegin(); v != polygon.rend(); ++v) glVertex3f(v->x, base, v->y);
        glEnd();
    };
    surface(clip(circle, 1, opening->back, false));
    surface(clip(circle, 1, opening->front, true));
    surface(clip(band, 0, opening->left, false));
    surface(clip(band, 0, opening->right, true));
}

void deckColliders(Context& ctx, const PlotLayout& plot, float y, float radius, const Opening* hole) {
    const float bottom = std::max(0.f, y - .24f);
    std::vector<float> bands{-radius, -11.5f, -6.7f, 0.f, 7.6f, 12.f, radius};
    if (hole) {
        bands.push_back(hole->back);
        bands.push_back(hole->front);
        std::sort(bands.begin(), bands.end());
    }
    for (std::size_t i = 1; i < bands.size(); ++i) {
        const float z0 = bands[i - 1], z1 = bands[i];
        const float nearest = std::clamp(0.f, z0, z1);
        const float width = std::sqrt(radius * radius - nearest * nearest);
        if (hole && z0 >= hole->back && z1 <= hole->front) {
            Block{-width, hole->left, z0, z1, bottom, y}.collide(ctx, plot);
            if (width > hole->right) Block{hole->right, width, z0, z1, bottom, y}.collide(ctx, plot);
        } else {
            Block{-width, width, z0, z1, bottom, y}.collide(ctx, plot);
        }
    }
}

const Opening* floorOpening(std::size_t level) {
    if (level == 0) return nullptr;
    return level + 1 == levels.size() ? &roofOpening : &atrium;
}

struct UV { float u0, v0, u1, v1; };

UV tile(int index, int rows) {
    const float dv = 1.f / rows;
    constexpr float gap = 2.f / 1024;
    const float u = (index % 2) * .5f;
    const float v = 1.f - ((index / 2) + 1) * dv;
    return {u + gap, v + gap, u + .5f - gap, v + dv - gap};
}

UV guideTitle(int index) {
    auto uv = tile(index,4);
    const float height = uv.v1-uv.v0;
    uv.v0 = uv.v1-.377f*height;
    uv.v1 -= .211f*height;
    return uv;
}

void panel(GLuint texture, float width, float height, UV uv = {0, 0, 1, 1}) {
    tint(graphite);
    box(0, 0, 0, width + .13f, height + .13f, .10f);
    if (!texture) return;
    glPushAttrib(GL_ENABLE_BIT | GL_TEXTURE_BIT | GL_CURRENT_BIT);
    glDisable(GL_LIGHTING);
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, texture);
    glColor3f(1, 1, 1);
    glBegin(GL_QUADS);
    glNormal3f(0,0,1);
    glTexCoord2f(uv.u0, uv.v0); glVertex3f(-width / 2, -height / 2, .055f);
    glTexCoord2f(uv.u1, uv.v0); glVertex3f( width / 2, -height / 2, .055f);
    glTexCoord2f(uv.u1, uv.v1); glVertex3f( width / 2,  height / 2, .055f);
    glTexCoord2f(uv.u0, uv.v1); glVertex3f(-width / 2,  height / 2, .055f);
    glEnd();
    glPopAttrib();
}

void mountedPanel(GLuint image, glm::vec3 position, float angle, float w, float h,
                  UV uv = {0, 0, 1, 1}) {
    glPushMatrix();
    glTranslatef(position.x, position.y, position.z);
    glRotatef(angle, 0, 1, 0);
    panel(image, w, h, uv);
    glPopMatrix();
}

void exhibit(GLuint image, float y, float angle) {
    glPushMatrix();
    glRotatef(angle, 0, 1, 0);
    glTranslatef(0, y + 2.62f, innerRadius - .74f);
    glRotatef(180, 0, 1, 0);
    tint(timber);
    box(0, 0, -.17f, 5.36f, 4.28f, .31f);
    panel(image, 4.95f, 3.50f);
    tint(amber);
    box(0, 1.94f, .07f, 4.82f, .045f, .09f);
    glPopMatrix();
}

void bench(float x, float y, float z) {
    tint(timber);
    box(x, y + .48f, z, 2.12f, .12f, .60f);
    tint(steel);
    for (const float dx : {-.77f, .77f})
        box(x + dx, y + .21f, z, .13f, .43f, .50f);
}

void worktable(float x, float y, float z, float w, float d) {
    tint(timber);
    box(x, y + .92f, z, w, .14f, d);
    tint(steel);
    for (const float dx : {-1.f, 1.f})
        box(x + dx * (w / 2 - .18f), y + .46f, z, .13f, .86f, d - .30f);
}

void opticsBench(float y) {
    worktable(-4.4f, y, -.4f, 7.4f, 1.55f);
    tint(steel);
    box(-7.3f, y + 1.22f, -.4f, .72f, .46f, .63f);
    glPushMatrix();
    glTranslatef(-4.9f, y + 1.29f, -.4f);
    glRotatef(23.f, 0, 1, 0);
    tint({.37f, .74f, .80f});
    shapes::cylinder(.40f, .56f, 3, true);
    glPopMatrix();
    tint(ivory);
    box(-1.3f, y + 1.46f, -.4f, .08f, .89f, 1.24f);
}

void traceSpectrum(float y) {
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT);
    glDisable(GL_LIGHTING);
    glBegin(GL_LINES);
    glColor3f(.91f, .93f, .99f);
    glVertex3f(-6.92f, y + 1.52f, -.40f);
    glVertex3f(-4.90f, y + 1.52f, -.40f);
    constexpr std::array<Color, 6> spectrum{{{.97f,.24f,.18f},{1,.64f,.18f},{1,.91f,.22f},
                                           {.32f,.92f,.44f},{.28f,.61f,1},{.73f,.39f,.91f}}};
    for (std::size_t i = 0; i < spectrum.size(); ++i) {
        tint(spectrum[i]);
        glVertex3f(-4.57f, y + 1.52f, -.40f);
        glVertex3f(-1.36f, y + 1.52f, -.87f + .18f * i);
    }
    glEnd();
    glPopAttrib();
}

void scope(int index) {
    const float x = scopeXs[index];
    const std::array<Color, 4> colors{ivory, navy, teal, {0.75f, .25f, .19f}};
    const std::array<float, 4> lengths{1.84f, 1.65f, .81f, 1.08f};
    const std::array<float, 4> radii{.17f, .34f, .14f, .19f};
    const std::array<float, 4> elevations{37.f, 48.f, 24.f, 53.f};
    glPushMatrix();
    glTranslatef(x, roof + .025f, orbitersZ);
    tint(steel);
    if (index == 1) {
        box(0, .13f, 0, .96f, .25f, 1.18f);
        for (const float side : {-1.f, 1.f}) box(side * .41f, .71f, 0, .15f, 1.05f, .9f);
    } else {
        for (const float shift : {0.f, 2 * pi / 3, 4 * pi / 3})
            rail({0, 1.18f, 0}, {.58f * std::cos(shift), .08f, .58f * std::sin(shift)}, .105f);
    }
    tint(bronze);
    box(0, 1.22f, 0, .43f, .24f, .37f);
    glTranslatef(0, 1.39f, 0);
    glRotatef(-elevations[index], 1, 0, 0);
    const int barrels = index == 2 ? 2 : 1;
    for (int barrel = 0; barrel < barrels; ++barrel) {
        glPushMatrix();
        const float length = lengths[index], radius = radii[index];
        glTranslatef(barrels == 2 ? .17f * (2 * barrel - 1) : 0.f, 0, -length * .5f);
        glRotatef(90, 1, 0, 0);
        tint(colors[index]);
        shapes::cylinder(radius, length, 12, true);
        glTranslatef(0, length, 0);
        tint(graphite);
        shapes::cylinder(radius * 1.09f, .13f, 12, true);
        glTranslatef(0, .133f, 0);
        tint({.19f,.44f,.56f});
        shapes::disk(radius * .77f, 12);
        glTranslatef(0, -length - .29f, 0);
        tint(graphite);
        shapes::cylinder(radius * .52f, .21f, 8, true);
        glPopMatrix();
    }
    glPopMatrix();
}

void scopeStation(GLuint atlas, int index, bool viewing) {
    const float x = scopeXs[index] + .94f;
    if (!viewing) {
        tint(steel);
        box(x, roof + .76f, 18.45f, .13f, 1.45f, .23f);
        UV label = tile(index, 2);
        // The label occupies the top quarter of this atlas cell.
        label.v0 = label.v1 - (label.v1 - label.v0) * .25f;
        mountedPanel(atlas, {x, roof + 1.53f, 18.45f}, 180, 1.40f, .36f, label);
    } else {
        mountedPanel(atlas, {x, roof + 2.44f, 18.45f}, 180, 1.44f, 1.44f, tile(index, 2));
    }
}

void drawPendulum(double elapsed) {
    constexpr float pivotY = 5.53f;
    constexpr float length = 4.45f;
    const double period = 2.0 * pi * std::sqrt(length / 9.81);
    const float sweep = .33f * std::sin(2.0 * pi * std::fmod(elapsed, period) / period);
    const float bearing = .24f + 2.0f * pi * std::fmod(elapsed, 95.0) / 95.0;
    const float displacement = length * std::sin(sweep);
    const glm::vec3 pivot{0, pivotY, pendulumZ};
    const glm::vec3 bob{displacement * std::cos(bearing), pivotY - length * std::cos(sweep),
                        pendulumZ + displacement * std::sin(bearing)};
    tint(ivory);
    rail(pivot, bob, .022f);
    glPushMatrix();
    glTranslatef(bob.x, bob.y, bob.z);
    const GLfloat specular[] = {.82f, .68f, .43f, 1};
    glPushAttrib(GL_LIGHTING_BIT);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, specular);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 46.f);
    tint(amber);
    shapes::sphere(.27f, 16, 10);
    glPopAttrib();
    glPopMatrix();
}

}  // namespace

bool inReception(const glm::vec3& eye) {
    return std::abs(eye.x) < receptionHalfWidth + 1.1f &&
           eye.z > receptionBack - 1.f && eye.z < receptionFront + 4.2f &&
           eye.y < highRoofBottom;
}

void drawReceptionShell() {
    tint(limestone);
    receptionFloor.draw();
    receptionWallBounds([](const Block& wall) { wall.draw(); }, false);
    receptionSideWalls([](const Block& wall) { wall.draw(); });
    const float paneZ = receptionFront - .15f;
    receptionWallBounds([&](const Block& bay) {
        const float width = bay.x1-bay.x0;
        const float x = (bay.x0+bay.x1)*.5f;
        tint(limestone);
        box(x, .54f, paneZ, width, .88f, .30f);
        box(x, 4.74f, paneZ, width, 1.24f, .30f);
        tint({.28f,.47f,.54f});
        box(x, 2.55f, paneZ, width, 3.17f, .17f);
        tint(navy);
        for (int mullion = 0; mullion <= 5; ++mullion)
            box(bay.x0+.09f+mullion*(width-.18f)/5.f, 2.55f, paneZ, .16f, 3.25f, .32f);
        tint(bronze);
        box(x, 1.98f, paneZ+.082f, width, .09f, .16f);
        box(x, 3.55f, paneZ+.082f, width, .09f, .16f);
    }, true);

    tint(navy);
    receptionRoofs([](const Block& slab) { slab.draw(); });
    for (const float side : {-1.f,1.f}) {
        const float x = side*clerestoryHalf;
        tint({.26f,.43f,.52f});
        box(x, 6.29f, (receptionFront+receptionBack)*.5f, .20f, 1.96f, receptionFront-receptionBack);
        box(side*clerestoryHalf*.5f, 6.29f, receptionFront-.12f, clerestoryHalf, 1.96f, .20f);
        box(side*clerestoryHalf*.5f, 6.29f, receptionBack+.12f, clerestoryHalf, 1.96f, .20f);
        tint(limestone);
        box(side*(receptionPortal+.17f), 2.62f, receptionFront+.07f, .34f, 5.04f, .46f);
        box(side*(receptionHalfWidth-.22f), 2.62f, receptionFront+.02f, .43f, 5.04f, .45f);
        tint(bronze);
        for (int bay = 0; bay < 5; ++bay) {
            const float dx = -clerestoryHalf + 2.f*clerestoryHalf*(bay+.5f)/5.f;
            box(dx, 6.29f, receptionFront+.01f, .10f, 1.96f, .17f);
            box(x, 6.29f, receptionBack + (receptionFront-receptionBack)*(bay+.5f)/5.f, .28f, 1.96f, .09f);
        }
    }
    tint(navy);
    box(0, 4.59f, receptionFront+.12f, 2.f*receptionPortal+.62f, 1.50f, .66f);
    tint(bronze);
    box(0, 3.88f, receptionFront+.49f, 2.f*receptionPortal+.56f, .082f, .06f);
    box(0, receptionCrown-.16f, receptionFront+.77f, 2.f*clerestoryHalf+.54f, .12f, .08f);
}

std::array<glm::vec3, 8> stairWalk(std::size_t level) {
    const float lowerLane = (stairLeft + centerLeft) * .5f;
    const float upperLane = (rightFlightStart(level) + stairRight) * .5f;
    const float landing = (landingBack + back) * .5f;
    const float y = levels[level], top = levels[level + 1], mid = (y + top) * .5f;
    return {{{lowerLane, y, front + 1.4f}, {lowerLane, y, front},
             {lowerLane, mid, back}, {lowerLane, mid, landing},
             {upperLane, mid, landing}, {upperLane, mid, back},
             {upperLane, top, front}, {upperLane, top, front + 1.4f}}};
}

glm::vec3 telescopeVisitorSpot() {
    // Look through the right-hand eyepiece on the twin-barrel refractor.
    return {scopeXs[2] + .17f, roof + .025f, orbitersZ - 1.18f};
}


void drawAccessStructure() {
    tint({.52f,.56f,.57f});
    slab(slabRadius,levels[0],nullptr);
    tint(steel);
    slab(roofRadius,roof,&roofOpening);
    tint(ivory);
    rooftopLobby([](const Block& wall) { wall.draw(); });
    tint(navy);
    box((roofOpening.left + roofOpening.right) / 2, roof + 2.64f, front + .42f, 2.40f, .41f, .26f);
    tint(bronze);
    box((roofOpening.left + roofOpening.right) / 2, roof + 2.50f, front + .56f, 2.29f, .047f, .04f);
    tint(steel);
    Block{-terraceHalf, terraceHalf, terraceBack, terraceFront, roof - .43f, roof + .025f}.draw();
    tint(navy);
    for (const float x : {-8.65f, 8.65f}) {
        box(x, (receptionRoof+roof)/2, 21.76f, .52f, roof-receptionRoof, .55f);
        rail({x, roof - 4.35f, 21.76f}, {x, roof - .41f, 16.03f}, .26f);
    }
    flatGuards([](const Block& block) {
        if (block.bottom >= roof) drawFlatGuard(block);
    });
    tint(steel);
    roofGuards([](const ArcWall& wall) { wall.draw(); });
}

void drawAtrium() {
    tint({.52f,.56f,.57f});
    for (int level : {1,2}) slab(slabRadius,levels[level],floorOpening(level));
    stairGeometry([](const Block& block, bool step) {
        if (step) drawTread(block, block.x0 == stairLeft);
        else {
            tint(steel);
            block.draw();
        }
    });
    for (std::size_t level = 0; level + 1 < levels.size(); ++level) {
        const float y = levels[level], top = levels[level + 1], mid = (y + top) / 2;
        stairSoffit(stairLeft, centerLeft, mid, y);
        stairSoffit(rightFlightStart(level), stairRight, mid, top);
        for (const float x : {stairLeft, centerLeft, rightFlightStart(level), stairRight}) {
            const bool innerFlight = x <= centerLeft;
            const float lo = mid;
            const float hi = innerFlight ? y : top;
            tint(bronze);
            rail({x, lo + 1.06f, back}, {x, hi + 1.06f, front}, .095f);
            tint(navy);
            rail({x, lo + .48f, back}, {x, hi + .48f, front}, .062f);
            tint(timber);
            rail({x, lo - .09f, back}, {x, hi - .09f, front}, .27f);
            for (const float t : {.045f, .36f, .67f, .955f})
                box(x, lo + (hi - lo) * t + .60f, back + (front - back) * t, .085f, .89f, .085f);
        }
    }
    flatGuards([](const Block& block) {
        if (block.bottom < roof) drawFlatGuard(block);
    });
}

void addAccessColliders(Context& ctx, const PlotLayout& plot) {
    for (std::size_t i = 0; i < levels.size(); ++i)
        deckColliders(ctx, plot, levels[i], i == 3 ? roofRadius : slabRadius, floorOpening(i));
    rooftopLobby([&](const Block& block) { block.collide(ctx, plot); });
    Block{-terraceHalf, terraceHalf, terraceBack, terraceFront, roof - .43f, roof + .025f}.collide(ctx, plot);
    stairGeometry([&](const Block& block, bool) { block.collide(ctx, plot); });
    flatGuards([&](const Block& block) { block.collide(ctx, plot); });
    roofGuards([&](const ArcWall& wall) { wall.addColliders(ctx, plot.observatoryX, plot.observatoryZ); });
    // Keep fine collision bands on both sides of the narrow route from the
    // stair hatch to the front terrace. The remaining roof is wider.
    wallSpan(0.f, .5f*pi, 13.f, 13.82f, roof, roof+1.9f, 6)
        .addColliders(ctx, plot.observatoryX, plot.observatoryZ);
    wallSpan(.5f*pi, 2.f*pi, 13.f, 13.82f, roof, roof+1.9f, 8)
        .addColliders(ctx, plot.observatoryX, plot.observatoryZ);
    for (std::size_t i = 0; i + 1 < levels.size(); ++i) {
        const float y = levels[i], top = levels[i + 1], mid = (y + top) / 2;
        Block{stairRight, stairRight + .09f, back, front, mid, top + .92f}.collide(ctx, plot);
        Block{stairLeft - .09f, stairLeft, back, front, y, mid + .92f}.collide(ctx, plot);
        Block{centerLeft, rightFlightStart(i), back, front, y, top + .92f}.collide(ctx, plot);
    }
    const auto solid = [&](float x, float y, float z, float w, float d, float h) {
        collider(ctx, plot.observatoryX + x, plot.observatoryZ + z, w, d, y + h, y);
    };
    const auto add = [&](const Block& block) { block.collide(ctx, plot); };
    add(receptionFloor);
    receptionWallBounds(add, false);
    receptionWallBounds(add, true);
    receptionSideWalls(add);
    receptionRoofs(add);
    for (const auto& partition : partitions) add(partition);
    add(pendulumBase);
    solid(-3.75f, levels[0], pendulumZ + 1.02f, .22f, .24f, 1.09f);
    solid(-6.30f, roof + .025f, 14.86f, 3.43f, .19f, 1.97f);
    solid(waitingBenchX, levels[0], waitingBenchZ, waitingBenchWidth, .93f, .94f);
    solid(queueRailX, levels[0], (queueRailBack + queueRailFront) * .5f, .16f,
          queueRailFront - queueRailBack + .16f, .82f);
    solid(ticketDeskX, levels[0], ticketDeskZ, ticketDeskWidth, ticketDeskDepth, 1.18f);
    solid(9.8f, levels[0], -8.42f, 2.45f, 1.75f, 1.18f);
    for (const float x : {-8.65f, 8.65f}) solid(x, receptionRoof, 21.76f, .52f, .55f, roof-receptionRoof);
    for (const auto& seat : {glm::vec2{0, -10.6f}, glm::vec2{6.5f, -8.5f}})
        solid(seat.x, levels[0], seat.y, 2.12f, .60f, .54f);
    solid(-4.4f, levels[1], -.4f, 7.4f, 1.55f, .99f);
    solid(5.3f, levels[1], -4.8f, 3.4f, 1.3f, .99f);
    for (const float z : {-6.2f, -3.2f, -.2f}) solid(-5.5f, levels[2], z, 3.5f, 1.28f, 1.0f);
    solid(4.5f, levels[2], -5.4f, 4.f, 1.32f, 1.f);
    for (const float x : scopeXs) solid(x, roof + .025f, orbitersZ, 1.04f, 1.34f, 1.30f);
}

Visit::~Visit() {
    if (rooms_) glDeleteLists(rooms_, 6);
}

void Visit::init(Context& ctx) {
    constexpr std::array<const char*, 8> filenames{
        "saturn", "trappist", "andromeda", "whirlpool", "optics", "spectra", "carina", "pillars"};
    const TextureOptions posterOptions{false, true, false};
    for (std::size_t i = 0; i < filenames.size(); ++i)
        exhibitions_[i] = ctx.loadTexture(std::string("assets/observatory/") + filenames[i] + ".jpg", posterOptions);
    signage_ = ctx.loadTexture("assets/observatory/signs.jpg", posterOptions);
    views_ = ctx.loadTexture("assets/observatory/eyepieces.jpg", posterOptions);
    guide_ = ctx.loadTexture("assets/observatory/visitor-guide.png", posterOptions);
    rooms_ = glGenLists(6);
    if (!rooms_) return;
    for (int i = 0; i < 6; ++i) {
        glNewList(rooms_ + i, GL_COMPILE);
        if (i == 5) drawReception();
        else if (i == 4) drawAtrium();
        else if (i == 3) drawRoof();
        else drawLevel(i);
        glEndList();
    }
}

void Visit::drawReception() const {
    const float y = levels[0];
    tint(navy);
    box(0, y+.018f, (receptionBack+receptionFront)*.5f, 4.25f, .036f, receptionFront-receptionBack);
    tint(bronze);
    for (const float x : {-2.15f, 2.15f})
        stroke(x, receptionFront-.05f, x, receptionBack+.12f, y+.047f, .07f);

    tint({.52f,.49f,.43f});
    box(ticketDeskX, y+.008f, 22.92f, 4.76f, .016f, 4.42f);
    tint(bronze);
    stroke(-2.15f, 24.5f, ticketDeskX, 24.5f, y+.047f, .09f);
    stroke(ticketDeskX, 24.5f, ticketDeskX, 23.40f, y+.047f, .09f);
    stroke(ticketDeskX, 23.40f, ticketDeskX-.27f, 23.71f, y+.047f, .082f);
    stroke(ticketDeskX, 23.40f, ticketDeskX+.27f, 23.71f, y+.047f, .082f);
    for (const float x : {ticketDeskX-.82f,ticketDeskX+.82f})
        stroke(x-.31f, ticketCustomerZ+.24f, x+.31f, ticketCustomerZ+.24f, y+.047f, .054f);
    drawTicketCounter();

    // Keep the visitor guide visible from the entrance above three seats.
    tint(timber);
    box(waitingBenchX, y+.24f, waitingBenchZ, waitingBenchWidth, .48f, .93f);
    tint(navy);
    for (const float offset : {-1.25f, 0.f, 1.25f}) {
        const float x = waitingBenchX + offset;
        box(x, y+.50f, waitingBenchZ+.018f, 1.17f, .12f, .80f);
        box(x, y+.72f, waitingBenchZ-.374f, 1.17f, .44f, .18f);
    }
    mountedPanel(signage_, {ticketDeskX, y+2.94f, receptionBack+.40f}, 0, 5.06f, 2.34f, tile(1,4));
    mountedPanel(guide_, {0, 4.58f, receptionBack+1.12f}, 0, 4.72f, .46f, guideTitle(0));
    mountedPanel(guide_, {waitingBenchX, y+2.70f, receptionBack+.37f}, 0, 5.45f, 2.54f, tile(1,4));

    const float pendantZ = ticketDeskZ+.14f;
    const float ceiling = receptionRoof-.30f;
    tint(bronze);
    for (const float x : {ticketDeskX-1.48f,ticketDeskX+1.48f}) {
        // The inner suspension is under the edge of the raised central roof.
        const float mountY = std::abs(x) < clerestoryHalf ? highRoofBottom : ceiling;
        box(x, (mountY+3.82f)*.5f, pendantZ, .033f, mountY-3.82f, .033f);
    }
    tint(graphite);
    box(ticketDeskX, 3.81f, pendantZ, 3.52f, .105f, .19f);
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT);
    glDisable(GL_LIGHTING);
    tint({.94f,.83f,.60f});
    box(ticketDeskX, 3.754f, pendantZ, 3.34f, .012f, .135f);
    tint({.83f,.68f,.44f});
    for (const float x : {-9.8f,-6.04f,6.04f,9.8f})
        box(x, receptionRoof-.38f, 22.95f, .086f, .038f, 9.84f);
    tint({.55f,.83f,.86f});
    for (const float x : {-1.85f,1.85f})
        box(x, highRoofBottom-.04f, 23.03f, .085f, .036f, 9.95f);
    glPopAttrib();
}

void Visit::drawLevel(int level) const {
    const float y = levels[level];
    tint(level == 2 ? graphite : navy);
    disk(0, y + .014f, 0, level == 0 ? 6.0f : 8.9f, 40);
    tint(bronze);
    ring(5.78f, 5.85f, y + .021f, 40);
    tint(amber);
    stroke(10.98f, 5.83f, 5.0f, 5.83f, y + .025f, .09f);
    stroke(10.98f, 5.83f, 10.98f, 5.07f, y + .025f, .09f);
    constexpr float signZ = 5.29f;
    const float ceilingBottom = levels[level + 1] - .24f;
    const float signTop = y + 3.37f + .68f;
    tint(bronze);
    for (const float x : {9.82f, 11.98f})
        box(x, (ceilingBottom + signTop) / 2, signZ, .047f, ceilingBottom - signTop, .047f);
    mountedPanel(signage_, {10.90f, y + 3.37f, signZ}, 0, 3.10f, 1.26f, tile(6, 4));
    if (level == 0) {
        tint(amber);
        for (const auto& tip : {glm::vec2{0, 5.28f}, glm::vec2{0, -5.28f},
                                glm::vec2{5.28f, 0}, glm::vec2{-5.28f, 0}})
            stroke(0, 0, tip.x, tip.y, y + .024f, .08f);
        tint(teal);
        ring(2.40f, 2.47f, y + .021f, 32);
        disk(0, y + .030f, 0, .34f, 16);
    }
    const float ceiling = levels[level + 1] - .28f;
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT);
    glDisable(GL_LIGHTING);
    glColor3f(.83f, .75f, .59f);
    glBegin(GL_QUADS);
    glNormal3f(0,-1,0);
    for (const float x : {-8.7f, -4.4f, 0.f, 4.4f, 8.7f}) {
        glVertex3f(x - .10f, ceiling, -5.95f);
        glVertex3f(x + .10f, ceiling, -5.95f);
        glVertex3f(x + .10f, ceiling, 5.95f);
        glVertex3f(x - .10f, ceiling, 5.95f);
    }
    glEnd();
    glPopAttrib();
    for (const auto& partition : partitions)
        if (partition.bottom == y) drawPartition(partition);

    if (level == 0) {
        tint(navy);
        pendulumBase.draw();
        box(0, 5.65f, pendulumZ, 1.48f, .15f, 1.48f);
        tint(teal);
        disk(0, .645f, pendulumZ, 1.83f, 40);
        tint(amber);
        for (int tick = 0; tick < 24; ++tick) {
            const float a = tick*2.f*pi/24;
            const float x = std::sin(a), z = std::cos(a);
            stroke(1.59f*x, pendulumZ+1.59f*z, 1.79f*x, pendulumZ+1.79f*z, .648f,
                   tick%6 == 0 ? .045f : .024f);
        }
        stroke(0, 13.5f, 0, 8.35f, y+.026f, .095f);
        stroke(0, 8.35f, 10.97f, 8.35f, y+.026f, .095f);
        stroke(10.97f, 8.35f, 10.97f, 5.84f, y+.026f, .095f);
        tint(timber);
        for (const float x : {stairLeft-.03f, centerLeft+.03f})
            box(x, y+2.16f, front-.04f, .20f, 4.32f, .24f);
        tint(navy);
        box((stairLeft+centerLeft)*.5f, y+4.18f, front-.04f, 3.58f, .43f, .26f);
        tint(bronze);
        box((stairLeft+centerLeft)*.5f, y+3.99f, front+.10f, 3.50f, .071f, .078f);
        mountedPanel(guide_, {-3.75f, y+1.54f, pendulumZ+1.02f}, 8, 2.80f, 1.32f, tile(2,4));
        tint(steel);
        box(-3.75f, y+.54f, pendulumZ+1.02f, .18f, 1.08f, .23f);
        mountedPanel(signage_, {0, y + 3.08f, -13.3f}, 0, 4.5f, 1.86f, tile(2, 4));
        for (int i = 0; i < 4; ++i)
            exhibit(exhibitions_[i], y, std::array<float, 4>{312, 265, 221, 130}[i]);
        bench(0, y, -10.6f);
        bench(6.5f, y, -8.5f);
        tint(timber);
        box(9.8f, .61f, -8.42f, 2.20f, 1.0f, 1.22f);
        tint(ivory);
        box(9.8f, 1.16f, -8.42f, 2.45f, .15f, 1.34f);
    } else if (level == 1) {
        mountedPanel(signage_, {0, y + 3.10f, -13.30f}, 0, 4.5f, 1.86f, tile(3, 4));
        exhibit(exhibitions_[4], y, 233.f);
        exhibit(exhibitions_[5], y, 126.f);
        opticsBench(y);
        mountedPanel(guide_, {-9.23f, y+2.14f, 3.72f}, 0, 3.76f, 1.72f, tile(3,4));
        worktable(5.3f, y, -4.8f, 3.4f, 1.30f);
        for (const float x : {4.61f, 5.95f}) {
            tint(ivory);
            box(x, y + 1.23f, -4.8f, .70f, .44f, .65f);
            tint(teal);
            box(x, y + 1.47f, -4.8f, .79f, .10f, .76f);
        }
        bench(5.3f, y, -2.68f);
        bench(5.3f, y, -.51f);
    } else {
        mountedPanel(signage_, {0, y + 3.10f, -13.30f}, 0, 4.5f, 1.86f, tile(4, 4));
        exhibit(exhibitions_[6], y, 230.f);
        exhibit(exhibitions_[7], y, 126.f);
        mountedPanel(guide_, {4.43f, y+2.16f, 4.43f}, 0, 4.85f, 2.12f, tile(4,4));
        for (const float z : {-6.2f, -3.2f, -.2f}) {
            worktable(-5.5f, y, z, 3.5f, 1.28f);
            mountedPanel(exhibitions_[7], {-5.98f, y + 1.65f, z}, 0, .90f, .62f,
                         {.033f, .296f, .347f, .723f});
            mountedPanel(exhibitions_[7], {-4.97f, y + 1.65f, z}, 0, .90f, .62f,
                         {.349f, .296f, .662f, .723f});
            tint(graphite);
            box(-5.48f, y + 1.02f, z + .41f, 1.54f, .045f, .24f);
        }
        worktable(4.5f, y, -5.4f, 4.0f, 1.32f);
        bench(4.5f, y, -3.30f);
    }
}

void Visit::drawImagingDisplay() const {
    const UV hubble{.032f, .292f, .346f, .723f};
    const UV webb{.350f, .292f, .663f, .723f};
    mountedPanel(exhibitions_[7], {imagingX, levels[2]+2.11f, imagingWallZ+.072f}, 0,
                 3.05f, 2.77f, infrared_ ? webb : hubble);
    mountedPanel(guide_, {imagingX, levels[2]+3.71f, imagingWallZ+.072f}, 0, 3.05f, .28f,
                 guideTitle(infrared_ ? 7 : 6));
}

void Visit::drawRoof() const {
    tint(amber);
    constexpr float walkwayRadius = 16.15f;
    for (int step = 0; step < 9; ++step) {
        const float a = 1.21f - .073f * step, b = a - .073f;
        stroke(walkwayRadius * std::sin(a), walkwayRadius * std::cos(a),
               walkwayRadius * std::sin(b), walkwayRadius * std::cos(b), roof + .038f, .074f);
    }
    stroke(-7.55f, viewerZ - .65f, 7.55f, viewerZ - .65f, roof + .033f, .06f);
    for (int i = 0; i < static_cast<int>(scopeXs.size()); ++i) {
        tint(navy);
        disk(scopeXs[i], roof + .032f, viewerZ, .42f, 20);
        scope(i);
        scopeStation(views_, i, false);
    }
    mountedPanel(signage_, {7.54f, roof + 1.02f, 14.96f}, -45, 2.24f, .93f, tile(5, 4));
    mountedPanel(guide_, {-6.30f, roof+1.22f, 14.86f}, 14, 3.38f, 1.55f, tile(5,4));
    tint(steel);
    for (const float x : {-7.44f,-5.22f})
        box(x, roof+.52f, 14.80f, .09f, 1.04f, .14f);
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT);
    glDisable(GL_LIGHTING);
    tint({.75f,.18f,.12f});
    for (const float x : {-7.4f,-3.7f,0.f,3.7f,7.4f})
        box(x, roof+.052f, 16.77f, .21f, .045f, .075f);
    glPopAttrib();
}

void Visit::update(const Frame& frame, const PlotLayout& layout) {
    eye_ = frame.cameraPosition - glm::vec3{layout.observatoryX, 0.f, layout.observatoryZ};
    elapsed_ += frame.dt;
    if (selected_ >= 0 &&
        (std::abs(eye_.y - (roof + 1.6f)) > 1.4f ||
         std::hypot(eye_.x - scopeXs[selected_], eye_.z - viewerZ) > 2.0f))
        selected_ = -1;
}

bool Visit::galleryVisible() const {
    return eye_.y < levels[1] &&
        (std::hypot(eye_.x, eye_.z) < PlotLayout::observatoryRadius + 1.f ||
         (std::abs(eye_.x) < 3.4f && eye_.z > 13.f && eye_.z < receptionFront));
}

void Visit::draw() const {
    UV fascia = tile(0, 4);
    const float middle = (fascia.v0 + fascia.v1) / 2;
    fascia.v0 = middle - .026f;
    fascia.v1 = middle + .026f;
    mountedPanel(signage_, {0, 4.65f, receptionFront+.48f}, 0, 5.42f, .64f, fascia);
    const bool showReception = inReception(eye_);
    if (showReception) {
        if (rooms_) glCallList(rooms_ + 5);
        else drawReception();
    }
    const bool showGallery = galleryVisible();
    const bool showUpperRoom = eye_.y >= levels[1] && eye_.y < roof &&
                               std::hypot(eye_.x, eye_.z) < 22.f;
    // The solid facade hides the atrium from the street. Keep its independent
    // geometry when the eye is inside, above the roof hatch or near the open porch.
    if (std::hypot(eye_.x,eye_.z) < 20.25f ||
        (std::abs(eye_.x) < 9.f && eye_.z > 13.f && eye_.z < 29.f)) {
        if (rooms_) glCallList(rooms_ + 4);
        else drawAtrium();
    }
    if (showGallery || showUpperRoom) {
        const int room = eye_.y >= levels[2] ? 2 : eye_.y >= levels[1] ? 1 : 0;
        if (rooms_) glCallList(rooms_ + room);
        else drawLevel(room);
        if (room == 0) drawPendulum(elapsed_);
        if (room == 1 && spectrumOn_) traceSpectrum(levels[1]);
        if (room == 2) drawImagingDisplay();
    }
    if (!showGallery && !showUpperRoom) {
        if (rooms_) glCallList(rooms_ + 3);
        else drawRoof();
    }
    if (selected_ >= 0) scopeStation(views_, selected_, true);
}

void Visit::toggleImaging() {
    if (eye_.y >= levels[2] && eye_.y < roof &&
        std::hypot(eye_.x - imagingX, eye_.z - imagingWallZ) < 4.75f)
        infrared_ = !infrared_;
}

void Visit::toggleSpectrum() {
    if (eye_.y >= levels[1] && eye_.y < levels[2] &&
        std::hypot(eye_.x + 4.4f, eye_.z + .4f) < 5.0f)
        spectrumOn_ = !spectrumOn_;
}

void Visit::toggleView() {
    if (std::abs(eye_.y - (roof + 1.6f)) > 1.4f) return;
    float nearest = 1.7f;
    for (int i = 0; i < static_cast<int>(scopeXs.size()); ++i) {
        const float distance = std::hypot(eye_.x - scopeXs[i], eye_.z - viewerZ);
        if (distance < nearest) {
            nearest = distance;
            selected_ = selected_ == i ? -1 : i;
            break;  // station activation areas cannot overlap
        }
    }
}

}  // namespace team01::observatory
