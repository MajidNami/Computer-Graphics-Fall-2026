#include "Interiors.h"

#include <algorithm>
#include <cmath>
#include <vector>

#include "CellConcrete.h"
#include "Concourse.h"
#include "Penthouse.h"
#include "Sanctuaries.h"
#include "Surfaces.h"

namespace team07 {
namespace {
using namespace surface;

// Five columns per letter, with one bit per row. Keep the signs readable at the gate.
GLuint directoryAtlas(citylab::Context& ctx) {
    constexpr unsigned char letters[][5] = {
        {126, 9, 9, 9, 126}, {127, 73, 73, 73, 54}, {62, 65, 65, 65, 34}, {127, 65, 65, 34, 28}, {127, 73, 73, 73, 65},
        {127, 9, 9, 9, 1}, {62, 65, 73, 73, 122}, {127, 8, 8, 8, 127}, {65, 65, 127, 65, 65}, {32, 64, 65, 63, 1}, {127, 8, 20, 34, 65},
        {127, 64, 64, 64, 64}, {127, 2, 12, 2, 127}, {127, 4, 8, 16, 127}, {62, 65, 65, 65, 62},
        {127, 9, 9, 9, 6}, {}, {127, 9, 25, 41, 70}, {38, 73, 73, 73, 50}, {1, 1, 127, 1, 1},
        {63, 64, 64, 64, 63}, {31, 32, 64, 32, 31}, {63, 64, 56, 64, 63}, {99, 20, 8, 20, 99},
        {3, 4, 120, 4, 3}, {97, 81, 73, 69, 67}};
    constexpr int width = 512, height = 1024;
    const std::string labels[] = {
        "NORTH", "SOUTH", "F  COPY PAPER", "F  POKE JELLY", "F  LIFT BLINDS", "F  DROP BLINDS",
        "F  RING BELL", "F  REST", "F  LOCK SWITCH", "F  RELEASE", "F  KINDLE", "F  BANK FIRE",
        "F  RED PILL", "F  BLUE PILL", "F  ZOOM IN", "F  ZOOM OUT"};
    std::vector<unsigned char> pixels(width * height * 4, 255);
    for (int row = 0; row < 16; ++row) {
        const auto& word = labels[row];
        const int scale = row >= 2 ? 5 : 7;
        for (int y = 0; y < 64; ++y) {
            for (int x = 0; x < width; ++x) {
                const int u = x - (width - int(word.size()) * 6 * scale) / 2;
                const int v = y - (64 - 7 * scale) / 2;
                const unsigned k = u / (6 * scale);
                const int column = u / scale % 6;
                const bool on = u >= 0 && k < word.size() && word[k] != ' ' && column < 5 && v >= 0 &&
                                v < 7 * scale && (letters[word[k] - 'A'][column] & (1 << (v / scale)));
                const int i = ((height - 1 - row * 64 - y) * width + x) * 4;
                const bool key = row >= 2 && u >= -8 && u < 33 && y >= 6 && y < 58;
                pixels[i] = key ? (on ? 15 : 255) : (on ? 255 : 15);
                pixels[i + 1] = key ? (on ? 33 : 194) : (on ? 240 : 33);
                pixels[i + 2] = key ? (on ? 49 : 87) : (on ? 205 : 49);
            }
        }
    }
    return ctx.createTexture(width, height, pixels.data(), {false, true, false});
}

enum class Pattern { Paper, Panel, Ceiling, Wood, Carpet };
GLuint pattern(citylab::Context& ctx, Pattern kind) {
    constexpr int side = 512;
    std::vector<unsigned char> data(side * side * 4, 255);
    for (int y = 0; y < side; ++y) {
        for (int x = 0; x < side; ++x) {
            const int grain = ((x * 37 + y * 17) ^ (x * y) ^ (x * 3 + y * 5)) % 16;
            int value = 221 + grain;
            if (kind == Pattern::Paper) {
                const int fold = std::abs(x % 64 - 32);
                if ((y + fold) % 48 < 9 || (y + fold) % 48 == 13) value -= 23;
                if (x % 64 < 2) value -= 12;
                value += static_cast<int>(9 * std::sin(x * .08 + y * .041));
            } else if (kind == Pattern::Panel) {
                const int i = x % 256, j = y % 256;
                if (i < 4 || j < 4)
                    value = 82;
                else if (i < 7 || j < 7)
                    value = 174;
                else if (i > 252 || j > 252)
                    value = 254;
                else if (std::abs(i - 129) > 111 && std::abs(j - 129) > 111)
                    value -= 26;
            } else if (kind == Pattern::Wood) {
                const float grainLine = .012272f * y + .028f * std::sin(.012272f * x + .04909f * y);
                value = 200 + grain + int(9 * std::sin(7 * grainLine) + 7 * std::sin(46 * grainLine)
                                             + 6 * std::sin(109 * grainLine + 1.7f * std::sin(17 * grainLine)));
            } else if (kind == Pattern::Carpet) {
                value = 172 + 4 * grain + (x % 4 < 2 ? 12 : 0);
            } else {
                const float dx = (x - 256) / 256.f, dy = (y - 256) / 256.f;
                value = 126 + grain + static_cast<int>(82 * std::exp(-3 * (dx * dx + dy * dy)));
                if (x % 64 < 2 || y % 128 < 2) value -= 64;
                if (x > 193 && x < 319 && y > 190 && y < 322)
                    value = (x < 198 || x > 314 || y < 195 || y > 317) ? 88 : (x % 13 < 2 ? 226 : 255);
            }
            const int i = (y * side + x) * 4;
            data[i] = data[i + 1] = data[i + 2] = static_cast<unsigned char>(value);
        }
    }
    return ctx.createTexture(side, side, data.data());
}

constexpr V blue{.16f, .80f, 1}, orange{1, .48f, .10f}, red{1, .095f, .058f};
constexpr V gold{1, .54f, .23f};
constexpr V ink{.09f, .08f, .17f};
constexpr float height = 3.14f;

constexpr Block labWalls[] = {
    {{-1.95f, height / 2, -3.8f}, {.32f, height, 8}},
    {{3, height / 2, -4.78f}, {9.62f, height, .42f}},
    {{7.28f, height / 2, 1}, {.58f, height, 7}},
};

void glowPool(V p, V light, float radius) {
    glPushAttrib(GL_ENABLE_BIT | GL_COLOR_BUFFER_BIT);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glNormal3f(0, 1, 0);
    glBegin(GL_TRIANGLE_FAN);
    glColor4f(light.x, light.y, light.z, .54f);
    glVertex3fv(&p.x);
    glColor4f(light.x, light.y, light.z, 0);
    for (int i = 0; i <= 40; ++i) {
        const float a = -i * .15707963f;
        glVertex3f(p.x + std::cos(a) * radius, p.y, p.z + std::sin(a) * radius);
    }
    glEnd();
    glPopAttrib();
}

void aperture(float x, float y, float z, V hue, float time) {
    const ModelMatrix portal;
    glTranslatef(x, y, z);
    glScalef(.94f, 1.27f, 1);
    glNormal3f(0, 0, 1);
    for (int ring = 0; ring < 10; ++ring) {
        const float r = 1.15f - .12f * ring;
        glBegin(GL_QUAD_STRIP);
        for (int i = 0; i <= 64; i++) {
            const float a = -i * .09817477f;
            const float shimmer = .7f + .27f * std::cos(5 * a + time * 2 + ring * .6f);
            const V c = hue * (ring == 0 ? .31f : ring == 1 ? 1.1f : .14f + shimmer * .36f);
            const V d = ring == 1 ? white : hue * (ring == 0 ? .8f : .27f + shimmer * .1f);
            glColor3fv(&c.x);
            glVertex3f(r * std::cos(a), r * std::sin(a), ring * .001f);
            glColor3fv(&d.x);
            glVertex3f((r - .12f) * std::cos(a), (r - .12f) * std::sin(a), ring * .001f);
        }
        glEnd();
    }
    for (int arc = 0; arc < 9; arc++) {
        glBegin(GL_QUAD_STRIP);
        for (int j = 0; j <= 34; j++) {
            const float a = arc * 2.4f + time * .97f + j * .058f;
            const float r = .94f - .009f * j * (1 + .21f * std::sin(arc + time));
            const float k = 1 - j / 34.f;
            const V c = white * k * .64f + hue * .6f;
            glColor3fv(&c.x);
            glVertex3f(r * std::cos(a), r * std::sin(a), .015f);
            glVertex3f((r + .021f * k) * std::cos(a), (r + .021f * k) * std::sin(a), .015f);
        }
        glEnd();
    }
    for (int i = 0; i < 32; i++) {
        const float a = i * 2.4f + time * .6f;
        const float r = .5f + .49f * std::sin(i * 6.4f + time);
        block({r * std::cos(a), r * std::sin(a), .026f}, {.025f, .023f, .021f}, hue);
    }
}

void laboratory(const Finishes& f, V eye, float time, const Interactions& actions) {
    const float distance = std::hypot(eye.x - 5.5f, eye.z - 3.68f);
    const float press = actions.latched ? 1.f : 1 - glm::smoothstep(1.06f, 1.93f, distance);
    const V signal = glm::mix(blue, orange, press);
    aperture(.36f, 1.56f, -4.54f, blue, time);
    aperture(5.74f, 1.56f, -4.54f, orange, -time);
    glowPool({.36f, .023f, -4.47f}, blue, 2.63f);
    glowPool({5.74f, .023f, -4.47f}, orange, 2.63f);
    block({3, 1.55f, -4.52f}, {2.01f, 3.08f, .18f}, dark, f.panels);
    drawSign(f.south, 24, {3, 1.94f, -4.419f}, 1.78f);
    drawSign(f.signs, 12, {3, 1.03f, -4.419f}, 1.58f);
    drawSign(f.south, 25, {-1.772f, 1.75f, -1.89f}, 1.76f, 90);
    for (float x : {1.95f, 4.05f}) {
        block({x, 1.52f, -4.48f}, {.06f, 2.94f, .12f}, signal);
        block({x, .042f, -3.06f}, {.07f, .041f, 2.88f}, signal);
    }
    for (int i = 0; i < 21; i++) {
        horizontal(0, 1.3f + i * .21f, .031f, 1.45f, .115f, .115f, signal, 1);
        if (i < 11) horizontal(0, 5.5f, .031f, 1.45f + i * .21f, .115f, .115f, signal, 1);
    }
    pool({1.3f, .022f, .18f}, 1.89f, 1.89f, dark, .91f);
    roundPart({1.3f, .02f, .18f}, .91f, .16f, dark, 1.05f);
    roundPart({1.3f, .18f, .18f}, .76f, .063f, signal);
    {
        const ModelMatrix cube;
        const float lift = glm::smoothstep(0.f, 1.f, actions.lift);
        glTranslatef(1.3f, lift * (.73f + .065f * std::sin(time * 2)), .18f);
        glRotatef(135 * lift, 0, 1, 0);
        glTranslatef(-1.3f, 0, -.18f);
        block({1.3f, .78f, .18f}, {1.08f, 1.06f, 1.08f}, steel, f.panels);
        for (float i : {-1.f, 1.f})
            for (float j : {-1.f, 1.f})
                for (float k : {-1.f, 1.f})
                    block({1.3f + i * .45f, .78f + j * .45f, .18f + k * .45f}, {.3f, .3f, .3f}, white);
        for (int face = 0; face < 5; face++) {
            const ModelMatrix plate;
            glTranslatef(1.3f, .78f, .18f);
            if (face == 4) glRotatef(-90, 1, 0, 0);
            else glRotatef(90.f * face, 0, 1, 0);
            for (float r : {-.38f, .38f}) {
                block({r, 0, .549f}, {.29f, .045f, .022f}, signal);
                block({0, r, .549f}, {.045f, .29f, .022f}, signal);
            }
            glRotatef(90, 1, 0, 0);
            roundPart({0, .54f, 0}, .32f, .035f, white, 1, 20);
            roundPart({0, .575f, 0}, .273f, .02f, signal, 1, 20);
            roundPart({0, .595f, 0}, .224f, .018f, dark, 1, 20);
        }
    }
    pool({5.5f, .022f, 3.68f}, 1.3f, 1.3f, dark, .83f);
    roundPart({5.5f, .024f, 3.68f}, .36f, .87f, steel, 1.23f);
    roundPart({5.5f, .89f, 3.68f}, .49f, .063f, signal);
    roundPart({5.5f, .95f, 3.68f}, .46f, .08f, white);
    roundPart({5.5f, 1.03f, 3.68f}, .27f, .16f - press * .124f, red);
    for (float z : {-1.68f, 1.69f, 5.f}) {
        block({3, 3.05f, z}, {9.6f, .13f, .44f}, dark);
        block({3, 2.97f, z}, {9.28f, .028f, .32f}, white);
    }
    for (int i = 0; i < 7; ++i) {
        const float z = -1.86f + i * .93f;
        block({6.966f, 1.53f, z}, {.06f, 2.12f, .89f}, dark);
        quad(0, {6.93f, .63f, z - .39f}, {0, 0, .78f}, {0, 1.78f, 0}, {.11f, .19f, .24f}, {.32f, .52f, .67f});
        block({6.926f, 2.51f, z}, {.04f, .05f, .86f}, signal);
        for (float y : {.42f, 2.68f})
            block({6.93f, y, z}, {.16f, .12f, .94f}, dark);
    }
    // A ceiling-mounted inspection head pans above the pressure switch.
    block({5.54f, 2.93f, 2.38f}, {.085f, .43f, .085f}, steel);
    const ModelMatrix camera;
    glTranslatef(5.54f, 2.65f, 2.38f);
    glRotatef(-72 + 43 * std::sin(time), 0, 1, 0);
    glRotatef(18, 1, 0, 0);
    block({}, {.48f, .36f, .67f}, white);
    glRotatef(90, 1, 0, 0);
    roundPart({0, .33f, 0}, .155f, .092f, dark);
    roundPart({0, .422f, 0}, .084f, .008f, red);
}

struct Hotspot {
    int level;
    V anchor;
    float reach;
};
constexpr Hotspot spots[] = {
    {}, {1, {7.06f, 1.54f, 3.75f}, 1.8f}, {1, {3.09f, 1.39f, 2.64f}, 1.87f},
    {1, {.43f, 1.62f, 3.49f}, 1.5f}, {2, {2.5f, 1.17f, 6.62f}, 2.4f},
    {2, {2.5f, 1.57f, -2.32f}, 2.3f}, {3, {5.5f, 1.49f, 3.68f}, 2.13f},
    {4, {2.5f, 1.37f, -.92f}, 2.58f}, {5, {2.08f, 1.72f, -5.13f}, 1.84f},
    {5, {3.22f, 1.72f, -5.13f}, 1.84f}, {6, {5.1f, 1.94f, -5.91f}, 2.31f}};
static_assert(sizeof(spots) / sizeof(spots[0]) == Interactions::Telescope + 1);
}  // namespace

void Interactions::update(V eye, float dt) {
    nearby = None;
    float best = 3;
    const bool inside = std::max(std::abs(eye.x), std::abs(eye.z)) < kTowerHalfWidth;
    for (int i = Copier; inside && i <= Telescope; ++i) {
        const auto& s = spots[i];
        const float h = eye.y - s.level * kLevelRise;
        if (h < .52f || h > 2.67f) continue;
        const float d = std::hypot(eye.x - s.anchor.x, eye.z - s.anchor.z);
        if (d < s.reach && d < best) {
            nearby = static_cast<Target>(i);
            best = d;
        }
    }
    const auto slide = [dt](float v, bool on) { return std::clamp(v + (on ? dt : -dt), 0.f, 1.f); };
    blind = slide(blind, raised);
    lift = slide(lift, latched);
    heat = slide(heat, kindled);
    zoom = slide(zoom, zoomed);
    for (float* t : {&copy, &wobble, &ring, &soul}) *t = std::max(0.f, *t - dt);
}

void Interactions::use() {
    switch (nearby) {
    case Copier: copy = 2.f; break;
    case Jelly: wobble = 1.5f; break;
    case Blinds: raised = !raised; break;
    case Bell: ring = 3.f; break;
    case Bench: soul = 3.f; break;
    case Switch: latched = !latched; break;
    case Bonfire: kindled = !kindled; break;
    case Red: pill = pill == -1 ? 0 : -1; break;
    case Blue: pill = pill == 1 ? 0 : 1; break;
    case Telescope: zoomed = !zoomed; break;
    case None: break;
    }
}

void Interactions::prompt(const Finishes& f, V eye) const {
    if (nearby == None || (nearby == Bell && ring > 0) || (nearby == Bench && soul > 0)
        || (nearby == Jelly && wobble > 0) || (nearby == Copier && copy > 0)) return;
    const auto& s = spots[nearby];
    const V p = s.anchor + V{0, s.level * kLevelRise, 0};
    const V delta = eye - p;
    const float d = std::hypot(delta.x, delta.z);
    if (d < .05f) return;
    const int row[] = {0, 2, 3, 4 + raised, 6, 7, 8 + latched, 10 + kindled, 12, 13, 14 + zoomed};
    const ModelMatrix label;
    glTranslatef(p.x, p.y, p.z);
    glRotatef(glm::degrees(std::atan2(delta.x, delta.z)), 0, 1, 0);
    drawName(f, row[nearby], {0, 0, .21f * d}, std::min(.95f, .53f * d));
}

void Finishes::init(citylab::Context& ctx) {
    directory = directoryAtlas(ctx);
    stone = ctx.loadTexture("assets/ashlar.jpg");
    vistas = ctx.loadTexture("assets/vistas.jpg", {false, true, false});
    south = ctx.loadTexture("assets/south.png", {false, true, false});
    marble = ctx.loadTexture("assets/onyx.png");
    code = ctx.loadTexture("assets/stream.png");
    signs = ctx.loadTexture("assets/levels.png", {false, true, false});
    moon = ctx.loadTexture("assets/moonrise.png", {false, true, false});
    district = ctx.loadTexture("assets/neon-district.png");
    wallpaper = pattern(ctx, Pattern::Paper);
    panels = pattern(ctx, Pattern::Panel);
    lights = pattern(ctx, Pattern::Ceiling);
    concrete = createCellConcrete(ctx);
    carpet = pattern(ctx, Pattern::Carpet);
    wood = pattern(ctx, Pattern::Wood);
    ceiling = lights;
}

void drawName(const Finishes& f, int row, V center, float width) {
    glPushAttrib(GL_CURRENT_BIT | GL_TEXTURE_BIT | GL_ENABLE_BIT);
    glDisable(GL_LIGHTING);
    const float crop = row < 2 ? .54f : .94f;
    const float height = width * .12f / crop;
    quad(f.directory, center - V{width / 2, height / 2, 0}, {width, 0, 0}, {0, height, 0}, white, white, crop,
         .060f, (1 - crop) / 2, .93875f - row * .0625f);
    glPopAttrib();
}

void drawSign(GLuint atlas, int index, V center, float width, float angle) {
    const ModelMatrix sign;
    glTranslatef(center.x, center.y, center.z);
    glRotatef(angle, 0, 1, 0);
    tile(atlas, index, {-width * .5f, -width * .25f, 0}, {width, 0, 0}, {0, width * .5f, 0});
}

void addLevelColliders(citylab::Context& ctx, int level, const V& origin) {
    if (level == 2 || level == 4) return addSanctuaryColliders(ctx, level, origin);
    if (level == 5) return addConcourseColliders(ctx, origin);
    if (level == 6) return addPenthouseColliders(ctx, origin);
    for (const auto& wall : labWalls) addBlockCollider(ctx, origin, wall);
    addBlockCollider(ctx, origin, {{1.3f, .70f, .18f}, {1.78f, 1.4f, 1.78f}});
    addBlockCollider(ctx, origin, {{5.5f, .55f, 3.68f}, {.93f, 1.1f, .93f}});
}

void drawLevel(const Finishes& f, int level, double time, const V& eye, const Interactions& actions) {
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_TEXTURE_BIT);
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    const bool matrix = level == 5;
    const bool lab = level == 3, cavern = level == 2, shrine = level == 4;
    const bool arches = cavern || shrine;
    const V wall = matrix ? V(.35f, .48f, .42f) : cavern ? V(.20f, .32f, .51f) : lab ? V(.96f, .99f, 1)
                 : shrine ? V(.43f, .37f, .32f) : ink;
    const V floor = matrix ? V(.54f, .67f, .60f) : cavern ? V(.30f, .51f, .68f) : lab ? V(.57f, .63f, .65f)
                  : shrine ? V(.48f, .44f, .41f) : V(.26f, .26f, .40f);
    const GLuint material = matrix ? f.marble : arches ? f.stone : f.panels;
    const V glow = matrix ? V(.94f, .87f, .62f) : lab ? blue : arches ? wall * .42f : gold;
    const int id = matrix ? 28 : cavern ? 2 : lab ? 1 : 3;
    const auto deck = [&](float x, float z, float w, float d) {
        quad(material, {x - w / 2, .014f, z - d / 2}, {w, 0, 0}, {0, 0, d}, floor, floor, w / 2.4f, d / 2.4f,
             (x - w / 2) / 2.4f, (z - d / 2) / 2.4f, true);
        horizontal(material, x, height, z, w, d, wall * (arches ? .45f : .74f), 2.4f, true);
    };
    deck(0, 5.04f, 15.7f, 5.60f);
    deck(0, -5.26f, 15.7f, 5.16f);
    deck(2.56f, -.22f, 10.54f, 4.92f);
    deck(-7.23f, -.22f, 1.24f, 4.92f);
    for (int i = 0; i < 4; i++) {
        const ModelMatrix facing;
        glRotatef(90.f * i, 0, 1, 0);
        block({-7.69f, height / 2, -7.69f}, {.27f, height, .27f}, wall, material);
        block({0, height / 2, -7.88f}, {15.9f, height, .12f}, wall, material, 2.4f);
        block({0, .088f, -7.8f}, {15.64f, .15f, .06f}, dark);
        block({0, 2.97f, -7.79f}, {15.6f, .065f, .07f}, glow);
        if (i == 2) drawSign(arches ? f.south : f.signs, id, {4.1f, 1.74f, -7.78f}, 2.48f);
    }
    if (arches)
        drawSanctuary(f, level, eye, static_cast<float>(time), actions);
    else if (lab) {
        for (const auto& b : labWalls) block(b.center, b.size, wall, material, 2.4f);
        laboratory(f, eye, static_cast<float>(time), actions);
    } else if (matrix)
        drawConcourse(f, static_cast<float>(time), actions.pill);
    else
        drawPenthouse(f, eye, static_cast<float>(time), actions.zoom);
    glPopAttrib();
}

}  // namespace team07
