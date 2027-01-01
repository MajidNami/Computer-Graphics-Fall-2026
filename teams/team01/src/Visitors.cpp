#include "Visitors.h"

#include "ObservatoryVisit.h"

#include <array>
#include <cmath>

namespace team01 {
namespace {

using mesh::box;
using mesh::Color;
using mesh::tint;

constexpr float roadHeight = .13f;
constexpr float levelStride = 1.17f;

float yawBetween(const glm::vec3& from, const glm::vec3& to) {
    return std::atan2(to.x - from.x, to.z - from.z);
}

float blendYaw(float from, float to, float weight) {
    return from + std::remainder(to - from, 2 * mesh::pi) * weight;
}

float ease(float x) {
    x = std::clamp(x, 0.f, 1.f);
    return x * x * (3.f - 2.f * x);
}

bool stairFlight(glm::vec3 from, glm::vec3 to) {
    return std::abs(to.y - from.y) > 2.f;
}

float horizontalDistance(glm::vec3 from, glm::vec3 to) {
    return std::hypot(to.x - from.x, to.z - from.z);
}

struct StairFooting {
    float distanceUphill = 0.f;
    float treadDepth = 1.f;
    float treadHeight = 0.f;
    float uphillFacing = 0.f;
    float baseOffset = 0.f;

    float height(float footForward, float size) const {
        // Use the uphill edge of the shoe and start clearing the next riser
        // just before it. The center of a tread has a constant support height.
        const float shoeEdge = .13f + .04f * uphillFacing;
        const float at = (distanceUphill + (uphillFacing * footForward + shoeEdge) * size) / treadDepth;
        const float step = std::floor(at);
        const float surface = std::clamp(step + 1.f + ease((at - step - .82f) / .18f),
                                         0.f, static_cast<float>(observatory::stairTreads));
        return (baseOffset + surface * treadHeight) / size;
    }
};

struct ShoePose {
    float forward;
    float sole;
    float pitch;
};

ShoePose shoePose(float cycle, float stride, float gait, bool stairs,
                  const StairFooting& footing, float size) {
    const float phase = cycle - std::floor(cycle);
    const float swing = std::max(0.f, 2.f * phase - 1.f);
    const float reach = .25f * stride * gait;
    float forward = reach * (1.f - 4.f * phase);
    if (swing > 0.f) {
        // Match the planted foot's velocity at lift-off and landing.
        const float curve = ease(swing) - swing * (1.f - swing) * (1.f - 2.f * swing);
        forward = reach * (2.f * curve - 1.f);
    }
    const float arc = std::sin(mesh::pi * swing);
    const float lift = (stairs ? .047f : .087f) * gait * arc * arc;
    const float pitch = (stairs ? 5.f : 8.f) * gait * arc * std::sin(2.f * mesh::pi * swing);
    return {forward, lift + footing.height(forward, size), pitch};
}

enum class Hairstyle { Short, Ponytail, Bun, Loose };

struct Outfit {
    Color jacket, trousers, skin, hair;
    Hairstyle hairstyle = Hairstyle::Short;
    Color ribbon{};
};

constexpr Outfit outfits[] = {
    {{.55f,.26f,.18f}, {.16f,.19f,.24f}, {.65f,.43f,.31f}, {.13f,.08f,.06f}},
    {{.23f,.53f,.52f}, {.12f,.18f,.24f}, {.82f,.62f,.47f}, {.22f,.13f,.11f},
     Hairstyle::Bun, {.92f,.65f,.28f}},
    {{.74f,.60f,.35f}, {.24f,.27f,.32f}, {.41f,.25f,.19f}, {.08f,.07f,.07f}},
    {{.43f,.28f,.48f}, {.15f,.23f,.28f}, {.75f,.51f,.37f}, {.11f,.08f,.08f},
     Hairstyle::Loose, {.91f,.56f,.59f}},
    {{.29f,.42f,.61f}, {.30f,.29f,.25f}, {.83f,.65f,.52f}, {.40f,.25f,.13f}},
    {{.56f,.31f,.32f}, {.16f,.23f,.26f}, {.52f,.34f,.23f}, {.13f,.09f,.07f},
     Hairstyle::Ponytail, {.48f,.78f,.77f}},
    {{.36f,.51f,.34f}, {.23f,.25f,.29f}, {.70f,.47f,.31f}, {.17f,.11f,.09f},
     Hairstyle::Bun, {.80f,.48f,.74f}},
    {{.67f,.46f,.28f}, {.24f,.23f,.32f}, {.77f,.56f,.43f}, {.30f,.24f,.20f}},
    {{.40f,.54f,.66f}, {.20f,.23f,.25f}, {.69f,.46f,.32f}, {.11f,.09f,.08f},
     Hairstyle::Loose, {.94f,.57f,.37f}},
    {{.61f,.43f,.49f}, {.23f,.24f,.31f}, {.82f,.62f,.47f}, {.37f,.21f,.14f},
     Hairstyle::Ponytail, {.69f,.79f,.96f}},
    {{.52f,.61f,.44f}, {.23f,.34f,.34f}, {.49f,.31f,.23f}, {.10f,.07f,.06f}},
    {{.69f,.52f,.37f}, {.21f,.28f,.38f}, {.58f,.40f,.28f}, {.14f,.10f,.08f},
     Hairstyle::Bun, {.45f,.73f,.86f}},
    {{.39f,.39f,.60f}, {.19f,.22f,.28f}, {.77f,.55f,.42f}, {.32f,.22f,.15f}},
};

constexpr Outfit clerkOutfit{
    {.16f,.32f,.39f}, {.17f,.22f,.25f}, {.73f,.53f,.39f}, {.14f,.10f,.08f}};

struct HairRing {
    glm::vec3 center;
    float width, depth;
};

template<std::size_t Rows>
void hairShape(const std::array<HairRing, Rows>& rings, Color color, bool detailed) {
    constexpr std::array<glm::vec2, 6> sides{
        glm::vec2{1,0}, {.5f,.8660254f}, {-.5f,.8660254f},
        {-1,0}, {-.5f,-.8660254f}, {.5f,-.8660254f}};
    constexpr std::array<glm::vec2, 4> silhouette{
        glm::vec2{.7071f,.7071f}, {-.7071f,.7071f},
        {-.7071f,-.7071f}, {.7071f,-.7071f}};
    const std::size_t count = detailed ? sides.size() : silhouette.size();
    const auto ringPoint = [](const HairRing& ring, glm::vec2 direction) {
        return ring.center + glm::vec3(ring.width*direction.x, 0, ring.depth*direction.y);
    };
    tint(color);
    for (std::size_t row = 1; row < rings.size(); ++row) {
        const auto& upper = rings[row-1];
        const auto& lower = rings[row];
        glBegin(GL_QUAD_STRIP);
        for (std::size_t edge = 0; edge <= count; ++edge) {
            const auto v = detailed ? sides[edge % count] : silhouette[edge % count];
            const auto a = ringPoint(lower,v), b = ringPoint(upper,v);
            glNormal3f(v.x, 0, v.y);
            glVertex3fv(&a.x);
            glVertex3fv(&b.x);
        }
        glEnd();
    }
    for (const bool top : {true,false}) {
        const auto& ring = top ? rings.front() : rings.back();
        glBegin(GL_TRIANGLE_FAN);
        glNormal3f(0, top ? 1.f : -1.f, 0);
        glVertex3fv(&ring.center.x);
        for (std::size_t edge = 0; edge <= count; ++edge) {
            const auto index = top ? (count - edge) % count : edge % count;
            const auto point = ringPoint(ring, detailed ? sides[index] : silhouette[index]);
            glVertex3fv(&point.x);
        }
        glEnd();
    }
}

void hairBow(glm::vec3 knot, float yaw, float roll, Color color) {
    glPushMatrix();
    glTranslatef(knot.x, knot.y, knot.z);
    glRotatef(yaw, 0, 1, 0);
    glRotatef(roll, 0, 0, 1);
    glBegin(GL_TRIANGLES);
    for (const float side : {-1.f,1.f}) {
        const glm::vec3 inner{side*.011f,0,.005f};
        const glm::vec3 fold{side*.055f,0,.020f};
        const glm::vec3 high{side*.091f,.044f,.002f};
        const glm::vec3 outer{side*.096f,.004f,.006f};
        const glm::vec3 low{side*.083f,-.036f,.003f};
        const auto facet = [&](glm::vec3 a, glm::vec3 b, glm::vec3 c, float shade) {
            if (side > 0) std::swap(b,c);
            const auto n = mesh::faceNormal(a,b,c);
            glNormal3fv(&n.x);
            tint({color.r*shade,color.g*shade,color.b*shade});
            for (const auto& v : {a,b,c}) glVertex3fv(&v.x);
        };
        facet(inner,high,fold,1.f);
        facet(high,outer,fold,.95f);
        facet(outer,low,fold,.76f);
        facet(low,inner,fold,.84f);
        facet(inner,{side*.045f,-.078f,.004f},{side*.017f,-.071f,.007f},.80f);
    }
    glEnd();
    tint(color);
    box(0, 0, .016f, .039f, .046f, .029f);
    glPopMatrix();
}

void drawHairstyle(const Outfit& outfit, float pitch, float sway) {
    switch (outfit.hairstyle) {
    case Hairstyle::Short: break;
    case Hairstyle::Ponytail: {
        glPushMatrix();
        glTranslatef(0, .205f, -.102f);
        hairBow({0,.007f,-.064f}, 180, 8, outfit.ribbon);
        glRotatef(-.58f*pitch + sway, 1, 0, 0);
        glRotatef(.4f*sway, 0, 0, 1);
        constexpr std::array<HairRing, 4> tail{{
            {{0,.033f,-.020f},.049f,.035f}, {{0,-.069f,-.091f},.074f,.052f},
            {{.017f,-.223f,-.122f},.058f,.044f}, {{.033f,-.337f,-.092f},.013f,.016f},
        }};
        hairShape(tail, outfit.hair, true);
        glPopMatrix();
        break;
    }
    case Hairstyle::Bun: {
        constexpr std::array<HairRing, 4> bun{{
            {{0,.360f,-.105f},.045f,.038f}, {{0,.333f,-.116f},.086f,.072f},
            {{0,.257f,-.123f},.091f,.078f}, {{0,.207f,-.096f},.044f,.039f},
        }};
        hairShape(bun, outfit.hair, true);
        hairBow({0,.247f,-.202f}, 180, -10, outfit.ribbon);
        break;
    }
    case Hairstyle::Loose: {
        hairBow({.137f,.173f,.047f}, 66, 23, outfit.ribbon);
        glPushMatrix();
        glTranslatef(0, .132f, -.088f);
        glRotatef(-.60f*pitch + .38f*sway, 1, 0, 0);
        constexpr std::array<HairRing,4> curtain{{
            {{0,.042f,-.004f},.125f,.047f}, {{0,-.089f,-.025f},.142f,.064f},
            {{-.010f,-.283f,-.062f},.155f,.047f}, {{.017f,-.421f,-.072f},.108f,.026f},
        }};
        hairShape(curtain, outfit.hair, true);
        for (const float side : {-1.f,1.f}) {
            const std::array<HairRing,3> lock{{
                {{side*.112f,.070f,.060f},.038f,.050f},
                {{side*.132f,-.068f,.047f},.043f,.044f},
                {{side*.138f,-.229f,-.008f},.018f,.019f},
            }};
            hairShape(lock, outfit.hair, false);
        }
        glPopMatrix();
        break;
    }
    }
}

void head(const Outfit& outfit, float pitch, float sway, bool detailed) {
    constexpr std::array<glm::vec2, 6> sides{
        glm::vec2{-.13f,.08f}, {-.07f,.133f}, {.07f,.133f},
        {.13f,.08f}, {.10f,-.105f}, {-.10f,-.105f}};
    constexpr std::array<float, 6> hairline{.145f,.163f,.196f,.152f,.095f,.095f};
    const bool styled = outfit.hairstyle != Hairstyle::Short;
    glPushMatrix();
    glTranslatef(0, .551f, .022f);
    glRotatef(pitch, 1, 0, 0);
    glScalef(.94f, .90f, .95f);
    if (!detailed) {
        tint(outfit.skin);
        box(0, .12f, 0, .20f, .24f, .19f);
        if (styled) {
            tint(outfit.hair);
            box(0, .216f, -.016f, .218f, .099f, .205f);
            switch (outfit.hairstyle) {
            case Hairstyle::Ponytail: box(.015f,.090f,-.174f,.086f,.27f,.096f); break;
            case Hairstyle::Bun: box(0,.284f,-.121f,.145f,.115f,.135f); break;
            case Hairstyle::Loose: box(0,-.045f,-.114f,.253f,.36f,.096f); break;
            case Hairstyle::Short: break;
            }
        }
        glPopMatrix();
        return;
    }
    glBegin(GL_QUADS);
    for (std::size_t i = 0; i < sides.size(); ++i) {
        const auto next = (i + 1) % sides.size();
        const auto a = sides[i], b = sides[next];
        const float ha = styled ? hairline[i] : .185f;
        const float hb = styled ? hairline[next] : .185f;
        const auto n = glm::normalize(glm::vec2{a.y - b.y, b.x - a.x});
        glNormal3f(n.x, 0, n.y);
        tint(i >= 3 ? outfit.hair : outfit.skin);
        glVertex3f(a.x * .82f, .005f, a.y * .83f);
        glVertex3f(b.x * .82f, .005f, b.y * .83f);
        glVertex3f(b.x, hb, b.y);
        glVertex3f(a.x, ha, a.y);
        tint(outfit.hair);
        const auto slope = glm::normalize(glm::vec3{n.x,.75f,n.y});
        glNormal3fv(&slope.x);
        glVertex3f(a.x, ha, a.y);
        glVertex3f(b.x, hb, b.y);
        glVertex3f(b.x * .72f, .265f, b.y * .72f);
        glVertex3f(a.x * .72f, .265f, a.y * .72f);
    }
    glEnd();
    glBegin(GL_TRIANGLE_FAN);
    glNormal3f(0, 1, 0);
    glVertex3f(0, .265f, 0);
    for (std::size_t i = 0; i <= sides.size(); ++i) {
        const auto a = sides[i % sides.size()];
        glVertex3f(a.x * .72f, .265f, a.y * .72f);
    }
    glEnd();
    drawHairstyle(outfit, pitch, sway);
    glPopMatrix();
}

constexpr float thighLength = .401f;
constexpr float shinLength = .389f;
constexpr float legReach = thighLength + shinLength - .004f;
constexpr float ankleHeight = .084f;

glm::vec2 shoeAnkle(const ShoePose& shoe) {
    const float angle = shoe.pitch * mesh::pi / 180.f;
    return {shoe.forward + ankleHeight * std::sin(angle),
            shoe.sole + ankleHeight * std::cos(angle)};
}

glm::vec2 legKnee(glm::vec2 hip, glm::vec2 ankle) {
    const auto axis = ankle - hip;
    const float distance = glm::length(axis);
    const float along = (thighLength*thighLength - shinLength*shinLength + distance*distance) /
                        (2.f * distance);
    const float bend = std::sqrt(std::max(0.f, thighLength*thighLength - along*along));
    const auto direction = axis / distance;
    return hip + along * direction + bend * glm::vec2{-direction.y, direction.x};
}

glm::vec2 hipPose(glm::vec2 left, glm::vec2 right, float gait, float sway, float lean, bool stairs) {
    glm::vec2 hip{-.055f * lean, .862f + (stairs ? .014f : 0.f) -
                                (.018f + .010f * sway) * gait - .14f * lean};
    for (const auto& ankle : {left,right}) {
        const float ahead = ankle.x - hip.x;
        hip.y = std::min(hip.y, ankle.y + std::sqrt(std::max(0.f, legReach*legReach - ahead*ahead)));
    }
    return hip;
}

struct GarmentBand {
    float height, width, depth;
};

template<std::size_t Rows>
void garment(const std::array<GarmentBand, Rows>& bands) {
    constexpr std::array<glm::vec2, 8> outline{
        glm::vec2{1,.64f}, {.77f,1}, {-.77f,1}, {-1,.64f},
        {-1,-.64f}, {-.77f,-1}, {.77f,-1}, {1,-.64f}};
    const auto point = [](const GarmentBand& band, glm::vec2 side) {
        return glm::vec3{band.width * side.x * .5f, band.height, band.depth * side.y * .5f};
    };
    glBegin(GL_QUADS);
    for (std::size_t row = 1; row < bands.size(); ++row) {
        for (std::size_t edge = 0; edge < outline.size(); ++edge) {
            const auto a = outline[edge], b = outline[(edge+1) % outline.size()];
            mesh::face(point(bands[row-1],a), point(bands[row],a),
                       point(bands[row],b), point(bands[row-1],b));
        }
    }
    glEnd();
    // Close the loft where it joins the neck, jacket or pelvis.
    for (const bool top : {true,false}) {
        const auto& band = top ? bands.back() : bands.front();
        glBegin(GL_TRIANGLE_FAN);
        glNormal3f(0, top ? 1.f : -1.f, 0);
        glVertex3f(0, band.height, 0);
        for (std::size_t edge = 0; edge <= outline.size(); ++edge) {
            const auto i = top ? (outline.size()-edge)%outline.size() : edge%outline.size();
            const auto v = point(band,outline[i]);
            glVertex3fv(&v.x);
        }
        glEnd();
    }
}

void drawTrouserLeg(float x, glm::vec2 hip, glm::vec2 knee, glm::vec2 ankle, bool detailed) {
    const auto upper = glm::normalize(hip - knee);
    const auto lower = glm::normalize(knee - ankle);
    const auto joint = glm::normalize(upper + lower);
    constexpr std::array<glm::vec2, 6> sides{
        glm::vec2{1,0}, {.5f,.8660254f}, {-.5f,.8660254f},
        {-1,0}, {-.5f,-.8660254f}, {.5f,-.8660254f}};
    constexpr std::array<glm::vec2, 4> corners{
        glm::vec2{.707107f,.707107f}, {-.707107f,.707107f},
        {-.707107f,-.707107f}, {.707107f,-.707107f}};
    const glm::vec2* contour = detailed ? sides.data() : corners.data();
    const std::size_t count = detailed ? sides.size() : corners.size();
    // Keep approximately the same width when the outline uses corner samples.
    const float profileWidth = detailed ? 1.f : 1.26f;
    const float profileDepth = detailed ? 1.f : 1.20f;
    const auto vertex = [&](glm::vec2 center, glm::vec2 up, glm::vec2 side, float width, float depth) {
        const glm::vec2 forward{up.y, -up.x};
        glNormal3f(side.x, forward.y * side.y, forward.x * side.y);
        const auto point = center + forward * (side.y * depth * profileDepth);
        glVertex3f(x + width * side.x * profileWidth, point.y, point.x);
    };
    // Both strips meet at the same ring, so the trousers bend continuously.
    glBegin(GL_QUAD_STRIP);
    for (std::size_t edge = 0; edge <= count; ++edge) {
        const auto side = contour[edge % count];
        vertex(knee, joint, side, .066f, .070f);
        vertex(hip, upper, side, .085f, .103f);
    }
    glEnd();
    glBegin(GL_QUAD_STRIP);
    for (std::size_t edge = 0; edge <= count; ++edge) {
        const auto side = contour[edge % count];
        vertex(ankle, lower, side, .050f, .057f);
        vertex(knee, joint, side, .066f, .070f);
    }
    glEnd();
}

void drawPerson(glm::vec3 feet, float yaw, float size, const Outfit& outfit,
                float gait, float cycle, float stride, float pitch, float lean, bool stairs,
                const StairFooting& footing, bool detailed, float reach = 0.f) {
    const auto right = shoePose(cycle, stride, gait, stairs, footing, size);
    const auto left = shoePose(cycle + .5f, stride, gait, stairs, footing, size);
    const auto rightAnkle = shoeAnkle(right);
    const auto leftAnkle = shoeAnkle(left);
    const float sway = std::cos(4.f * mesh::pi * cycle) * gait;
    const auto hip = hipPose(leftAnkle, rightAnkle, gait, sway, lean, stairs);
    glPushMatrix();
    glTranslatef(feet.x, feet.y, feet.z);
    glRotatef(yaw * 180.f / mesh::pi, 0, 1, 0);
    glScalef(size, size, size);

    tint(outfit.trousers);
    glPushMatrix();
    glTranslatef(0, hip.y, hip.x);
    if (detailed) {
        constexpr std::array<GarmentBand,3> pelvis{{
            {-.085f,.204f,.165f}, {.015f,.336f,.235f}, {.102f,.295f,.208f},
        }};
        garment(pelvis);
    } else {
        box(0, .015f, 0, .318f, .162f, .221f);
    }
    glPopMatrix();
    const auto drawLeg = [&](float x, const ShoePose& shoe, glm::vec2 ankle) {
        tint(outfit.trousers);
        drawTrouserLeg(x, hip, legKnee(hip, ankle), ankle, detailed);
        glPushMatrix();
        glTranslatef(x, shoe.sole, shoe.forward);
        glRotatef(shoe.pitch, 1, 0, 0);
        tint({.075f,.081f,.094f});
        if (detailed) {
            box(0, .012f, .042f, .129f, .024f, .231f);
            tint({.16f,.17f,.18f});
            box(0, .058f, .026f, .119f, .074f, .195f);
        } else {
            box(0, .0475f, .042f, .129f, .095f, .231f);
        }
        glPopMatrix();
    };
    drawLeg(-.089f, left, leftAnkle);
    drawLeg(.089f, right, rightAnkle);

    glTranslatef(0, hip.y + .018f, hip.x);
    glRotatef(43.f * lean + 4.f * gait, 1, 0, 0);
    const bool fitted = outfit.hairstyle != Hairstyle::Short;
    const float shoulders = fitted ? .333f : .363f;
    tint(outfit.jacket);
    if (detailed) {
        const std::array<GarmentBand,4> jacket{{
            {-.027f,.333f,.240f}, {.137f,shoulders-.046f,.224f},
            {.425f,shoulders,.252f}, {.502f,.177f,.181f},
        }};
        garment(jacket);
        tint(outfit.skin);
        box(0, .523f, .016f, .105f, .109f, .105f);
    } else {
        box(0, .265f, 0, shoulders, .58f, .237f);
    }
    const float armSwing = 31.f * (right.forward - left.forward);
    for (const float side : {-1.f, 1.f}) {
        glPushMatrix();
        glTranslatef(side * (shoulders*.5f+.026f), .421f, 0);
        glRotatef(side * armSwing - 80.f * lean - (side > 0.f ? 70.f * reach : 0.f), 1, 0, 0);
        tint(outfit.jacket);
        if (detailed) {
            box(0, -.133f, 0, .106f, .292f, .123f);
            glTranslatef(0, -.267f, 0);
            glRotatef(-8.f * (1.f - reach), 1, 0, 0);
            box(0, -.119f, 0, .088f, .265f, .106f);
            tint(outfit.skin);
            box(0, -.280f, .014f, .075f, .105f, .073f);
        } else {
            box(0, -.254f, 0, .103f, .528f, .113f);
        }
        glPopMatrix();
    }
    head(outfit, pitch - 39.f * lean, 6.f * std::sin(2.f * mesh::pi * cycle) * gait, detailed);
    glPopMatrix();
}

}  // namespace

void Visitors::init(const PlotLayout& l) {
    routes_.clear();
    people_.clear();
    reset();
    const auto outside = [](float x, float z, float wait = 0, float yaw = 0) {
        return Stop{{x, roadHeight, z}, Area::Outside, wait, yaw};
    };
    const auto obs = [&](float x, float y, float z, float wait = 0, float yaw = 0,
                         Area area = Area::Observatory, Activity activity = Activity::Browse) {
        return Stop{{l.observatoryX + x, y, l.observatoryZ + z}, area, wait, yaw, activity};
    };
    const auto planet = [&](float x, float z, float wait = 0, float yaw = 0,
                            Activity activity = Activity::Browse) {
        return Stop{{l.planetariumX + x, planetariumAisleHeight(z), l.planetariumZ + z},
                    z <= 16.f ? Area::Planetarium : Area::Outside, wait, yaw, activity};
    };
    const auto addRoute = [&](std::vector<Stop> stops, float speed, bool returnAlongPath) {
        if (returnAlongPath) {
            for (std::size_t i = stops.size() - 2; i > 0; --i) {
                auto returning = stops[i];
                returning.pause = 0;
                stops.push_back(returning);
            }
        }
        Route route{std::move(stops), {}, {}, 0};
        float cycles = 0;
        for (std::size_t i = 0; i < route.stops.size(); ++i) {
            const auto& from = route.stops[i];
            const auto& to = route.stops[(i + 1) % route.stops.size()];
            const auto& after = route.stops[(i + 2) % route.stops.size()];
            const bool stairs = stairFlight(from.feet, to.feet);
            route.arrival.push_back(route.duration);
            route.strides.push_back(cycles);
            const float distance = glm::distance(from.feet, to.feet);
            route.duration += from.pause + distance / (speed * (stairs ? .73f : 1.f));
            if (stairs) {
                cycles += .5f * observatory::stairTreads;
            } else {
                cycles += horizontalDistance(from.feet, to.feet) / levelStride;
                if (stairFlight(to.feet, after.feet))
                    cycles = std::round(2.f * cycles) * .5f;
                if (i + 1 == route.stops.size())
                    cycles = std::round(cycles);
            }
        }
        route.strides.push_back(cycles);
        routes_.push_back(std::move(route));
    };
    const auto here = [&](std::size_t stop, float seconds, float size) {
        const auto index = routes_.size() - 1;
        people_.push_back({index, routes_[index].arrival[stop] + seconds, size});
    };

    const float junction = PlotLayout::junctionZ;
    addRoute({outside(-1.6f, l.halfDepth - 3.f), outside(-1.6f, junction),
              outside(-8.2f, junction), outside(-8.2f, l.sundialZ, 5.f, -1.57f),
              outside(-8.5f, l.halfDepth - 14.5f, 7.f, -1.57f),
              outside(-8.5f, l.halfDepth - 7.f), outside(-1.6f, l.halfDepth - 7.f)}, 1.25f, false);
    here(4, 2.f, 1.f);
    here(1, .7f, .94f);

    addRoute({outside(1.7f, l.halfDepth - 5.f), outside(1.7f, junction),
              outside(l.courtX, junction + 1.f), outside(l.courtX, l.courtZ - 3.f),
              outside(l.courtX, l.courtZ + 3.f, 6.f, 0.0f)}, 1.42f, true);
    here(2, 1.2f, .95f);
    here(0, 1.8f, 1.03f);

    addRoute({outside(1.7f, junction - 2.f), outside(1.7f, l.pavilionZ + 5.7f),
              outside(.5f, l.pavilionZ, 7.f, 3.14f), outside(1.7f, l.pavilionZ - 5.8f),
              outside(-15.5f, l.pavilionZ - 5.8f),
              {{-16.f, .13f, l.pavilionZ - 1.1f}, Area::Outside, 8.f, .49f, Activity::Telescope},
              outside(-15.5f, l.pavilionZ - 5.8f), outside(.4f, l.pavilionZ - 5.8f),
              outside(.5f, l.pavilionZ - 2.f), outside(.5f, junction - 2.f)}, 1.32f, false);
    here(2, 2.f, 1.02f);

    addRoute({outside(2.5f, l.halfDepth - 1.2f), outside(2.5f, l.halfDepth - 8.f),
              outside(.85f, l.halfDepth - 10.f), outside(.85f, junction + 3.f),
              outside(-.4f, junction + 3.f), outside(-.4f, l.halfDepth - 8.f),
              outside(.2f, l.halfDepth - 1.2f)}, 1.31f, false);
    here(0, 2.4f, .99f);

    const auto& floor = observatory::levels;
    const auto admission = [&](float side) {
        return obs(observatory::ticketDeskX + side * .82f, floor[0],
                   observatory::ticketCustomerZ, 5.f, mesh::pi, Area::Observatory, Activity::BuyTicket);
    };
    const auto receptionRoute = [&](float side, float entranceX) {
        const auto tickets = admission(side);
        const float serviceX = observatory::ticketDeskX + side*.82f;
        const float approachZ = side > 0.f ? 24.62f : 25.40f;
        const float returnZ = side > 0.f ? 24.08f : 24.43f;
        return std::vector<Stop>{
            outside(l.observatoryX + entranceX, junction - 2.f),
            obs(entranceX, floor[0], observatory::receptionFront-.12f),
            obs(entranceX, floor[0], approachZ), obs(serviceX, floor[0], approachZ), tickets,
            obs(serviceX, floor[0], returnZ), obs(entranceX, floor[0], returnZ),
            obs(entranceX, floor[0], 18.4f), obs(entranceX, floor[0], 14.3f)};
    };
    auto tour = receptionRoute(1.f, .68f);
    tour.push_back(obs(7.5f, floor[0], 8.3f));
    const std::size_t firstStair = tour.size();
    const std::array<Stop, 3> exhibits{
        obs(-12.4f, floor[0], -.85f, 8.f, -1.66f),
        obs(-4.4f, floor[1], 1.45f, 10.f, 3.14f),
        obs(-2.8f, floor[2], -3.2f, 8.f, mesh::pi),
    };
    for (std::size_t level = 0; level < 3; ++level) {
        for (const auto& p : observatory::stairWalk(level))
            tour.push_back(obs(p.x, p.y, p.z, 0, 0, p.y >= floor.back() ? Area::Roof : Area::Observatory));
        const auto next = level + 1;
        if (next < 3) {
            // These waypoints follow the front gallery before optionally visiting its exhibit.
            tour.push_back(obs(7.4f, floor[next], 7.1f));
            tour.push_back(obs(-1.6f, floor[next], 7.1f));
            if (next == 1) {
                tour.push_back(exhibits[1]);
            } else {
                tour.push_back(obs(-2.8f, floor[next], 2.0f));
                tour.push_back(exhibits[2]);
                tour.push_back(obs(-2.36f, floor[next], 2.0f));
            }
            tour.push_back(obs(-.45f, floor[next], 8.f));
            tour.push_back(obs(7.4f, floor[next], 8.f));
        }
    }
    const float top = floor.back();
    const auto onRoof = [&](float x, float z) { return obs(x, top, z, 0, 0, Area::Roof); };
    for (const glm::vec2 p : {glm::vec2{14.48f,7.88f}, {12.60f,10.48f}, {10.50f,12.58f},
                             {8.16f,14.18f}, {7.64f,15.82f}, {5.4f,17.4f}})
        tour.push_back(onRoof(p.x, p.y));
    const auto scope = observatory::telescopeVisitorSpot();
    tour.push_back(obs(scope.x, scope.y, 17.45f, 0, 0, Area::Roof));
    tour.push_back(obs(scope.x, scope.y, scope.z, 15.f, 0, Area::Roof, Activity::Telescope));
    const auto eyepiece = tour.size() - 1;
    addRoute(std::move(tour), 1.28f, true);
    here(firstStair + 1, 2.f, 1.02f);
    here(eyepiece, 10.2f, .98f);
    here(4, 2.6f, .93f);

    auto gallery = receptionRoute(-1.f, -.60f);
    gallery.push_back(obs(-2.25f, floor[0], 7.8f));
    gallery.push_back(exhibits[0]);
    addRoute(std::move(gallery), 1.16f, true);
    here(1, 1.2f, .91f);

    for (const float side : {-1.f, 1.f}) {
        const float aisle = side * .77f;
        const float counter = side < 0.f ? -4.5f : 4.5f;
        addRoute({outside(l.planetariumX + aisle, junction - side),
                  planet(aisle, 17.f), planet(aisle, 14.7f),
                  planet(counter, 14.2f, 6.f, 3.14f), planet(aisle, 14.15f),
                  planet(aisle, 10.f), planet(aisle, 2.40f),
                  planet(aisle, side < 0.f ? -3.35f : .45f, 12.f, 3.14f, Activity::LookUp)},
                 side < 0.f ? 1.20f : 1.37f, true);
        here(side < 0.f ? 7 : 2, 2.2f, side < 0.f ? .96f : 1.04f);
        if (side > 0.f) here(7, 5.f, .98f);
    }
}

void Visitors::draw(const PlotLayout& l, const glm::vec3& eye) const {
    const glm::vec3 obsEye = eye - glm::vec3(l.observatoryX, 0, l.observatoryZ);
    const glm::vec3 planetEye = eye - glm::vec3(l.planetariumX, 0, l.planetariumZ);
    const bool nearObservatory = std::hypot(obsEye.x, obsEye.z) < 23.f || observatory::inReception(obsEye);
    const bool nearPlanetarium = std::abs(planetEye.x) < 17.f && planetEye.z < 24.f;
    float clerkAttention = 0.f;
    float clerkOffset = 0.f;
    float clerkReach = 0.f;
    for (std::size_t i = 0; i < people_.size(); ++i) {
        const auto& person = people_[i];
        const auto& route = routes_[person.route];
        const auto time = static_cast<float>(std::fmod(elapsed_ + person.offset, route.duration));
        const auto stop = static_cast<std::size_t>(
            std::upper_bound(route.arrival.begin(), route.arrival.end(), time) - route.arrival.begin() - 1);
        const auto& from = route.stops[stop];
        const auto& to = route.stops[(stop + 1) % route.stops.size()];
        const auto& before = route.stops[(stop + route.stops.size() - 1) % route.stops.size()];
        const auto& after = route.stops[(stop + 2) % route.stops.size()];
        const float clock = time - route.arrival[stop];
        const float end = stop + 1 < route.arrival.size() ? route.arrival[stop + 1] : route.duration;
        const float travel = end - route.arrival[stop] - from.pause;
        const float t = std::clamp((clock - from.pause) / travel, 0.f, 1.f);
        glm::vec3 feet = glm::mix(from.feet, to.feet, t);
        auto area = t < .5f ? from.area : to.area;
        if (feet.y < PlotLayout::observatoryRoofY - .1f && area == Area::Roof)
            area = Area::Observatory;
        const auto distance = glm::distance(feet, eye);
        if (distance > 89.f ||
            (area == Area::Observatory && (!nearObservatory || std::abs(feet.y - eye.y) > 7.f)) ||
            (area == Area::Planetarium && !nearPlanetarium) ||
            (area == Area::Roof && nearObservatory && eye.y < PlotLayout::observatoryRoofY - .1f))
            continue;

        const bool stairs = stairFlight(from.feet, to.feet);
        if (area == Area::Planetarium)
            feet.y = planetariumAisleHeight(feet.z - l.planetariumZ);

        const float yaw = yawBetween(from.feet, to.feet);
        const float entering = yawBetween(before.feet, from.feet);
        const float leaving = yawBetween(to.feet, after.feet);
        const bool waiting = clock < from.pause;
        const float softTurn = std::min(.28f, .45f / travel);
        float heading = yaw;
        float lean = 0;
        float pitch = 0;
        float gait = 1.f;
        float reach = 0.f;
        if (waiting) {
            const float settle = ease(clock / .75f);
            const float depart = ease((from.pause - clock) / .75f);
            heading = blendYaw(entering, from.facing, settle);
            heading = blendYaw(heading, yaw, 1.f - depart);
            const float attention = settle * depart;
            lean = from.activity == Activity::Telescope ? attention : 0.f;
            pitch = from.activity == Activity::LookUp ? -39.f * attention : 0.f;
            if (from.activity == Activity::BuyTicket) {
                const float exchange = clock / from.pause;
                reach = ease((exchange - .41f) / .16f) * ease((.84f - exchange) / .16f);
                pitch += 16.f * attention;
                lean = .13f * reach;
                clerkAttention += attention;
                clerkOffset += (feet.x - l.observatoryX - observatory::ticketDeskX) * attention;
                clerkReach = std::max(clerkReach,
                    ease((exchange - .14f) / .13f) * ease((.57f - exchange) / .14f));
                if (exchange > .27f && exchange < .70f) {
                    const float slide = ease((exchange - .27f) / .32f);
                    const float deskOffset = glm::mix(-.44f, .56f, slide);
                    tint({.94f,.82f,.57f});
                    box(feet.x - .10f, observatory::levels[0] + 1.188f,
                        l.observatoryZ + observatory::ticketDeskZ + deskOffset, .21f, .012f, .13f);
                }
            }
            pitch += attention * 2.0f * std::sin(time * .65f + i);
            gait = 0.f;
        } else {
            if (t < softTurn && from.pause == 0.f)
                heading = blendYaw(entering, yaw, .5f + .5f * ease(t / softTurn));
            if (t > 1.f - softTurn && to.pause == 0.f)
                heading = blendYaw(yaw, leaving, .5f * ease(1.f - (1.f - t) / softTurn));
            gait = std::min(from.pause > 0 ? ease(t / softTurn) : 1.f,
                            to.pause > 0 ? ease((1.f - t) / softTurn) : 1.f);
        }
        StairFooting footing;
        const auto setFooting = [&](glm::vec3 a, glm::vec3 b) {
            if (a.y > b.y) std::swap(a, b);
            const auto uphill = glm::normalize(glm::vec2{b.x - a.x, b.z - a.z});
            footing = {glm::dot(glm::vec2{feet.x - a.x, feet.z - a.z}, uphill),
                       horizontalDistance(a,b) / observatory::stairTreads,
                       (b.y - a.y) / observatory::stairTreads,
                       glm::dot(glm::vec2{std::sin(heading), std::cos(heading)}, uphill),
                       a.y - feet.y};
        };
        // The approach and landing share the flight surface while a shoe
        // reaches across the boundary between the floor and first tread.
        if (stairs) setFooting(from.feet, to.feet);
        else if (stairFlight(before.feet, from.feet)) setFooting(before.feet, from.feet);
        else if (stairFlight(to.feet, after.feet)) setFooting(to.feet, after.feet);

        const float steps = route.strides[stop + 1] - route.strides[stop];
        const float stride = std::clamp(horizontalDistance(from.feet, to.feet) /
                                        (std::max(.01f, steps) * person.size), .90f, 1.45f);
        const float cycle = route.strides[stop] + steps * t + .5f * (i % 2);
        drawPerson(feet, heading, person.size, outfits[i % std::size(outfits)],
                   gait, cycle, stride, pitch, lean, stairs, footing, distance < 34.f, reach);
    }
    if (nearObservatory && obsEye.y < observatory::levels[1] + .2f) {
        const float clerkX = observatory::ticketDeskX + clerkOffset / std::max(1.f, clerkAttention);
        drawPerson({l.observatoryX + clerkX, observatory::levels[0], l.observatoryZ + observatory::ticketClerkZ},
                   0.f, 1.f, clerkOutfit, 0.f, 0.f, levelStride, 10.f * clerkReach,
                   .12f * clerkReach, false, {}, true, clerkReach);
    }
}

}  // namespace team01
