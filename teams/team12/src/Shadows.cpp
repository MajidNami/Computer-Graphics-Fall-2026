#include "Shadows.h"

#include "Lighting.h"
#include "Facilities.h"
#include "Surfaces.h"

#include <algorithm>
#include <glm/gtc/constants.hpp>

namespace team12 {
namespace {

constexpr float lawnY = 0.016f;
constexpr float gardenY = .105f;
constexpr float concourseY = .110f;
constexpr float pavingY = .130f;
constexpr GLuint shadowBit = 1u;
using Polygon = std::vector<glm::vec2>;

glm::mat4 projection(glm::vec4 light, float height) {
    const glm::vec4 plane{0, 1, 0, -height};
    return glm::mat4(glm::dot(plane, light)) - glm::outerProduct(light, plane);
}

glm::vec2 project(const glm::mat4& matrix, glm::vec3 point) {
    const auto p = matrix * glm::vec4{point, 1};
    return glm::vec2{p.x, p.z} / p.w;
}

float turn(glm::vec2 a, glm::vec2 b, glm::vec2 c) {
    const auto ab = b - a, ac = c - a;
    return ab.x * ac.y - ab.y * ac.x;
}

Polygon convexHull(Polygon points) {
    std::sort(points.begin(), points.end(), [](const auto& a, const auto& b) {
        return a.x == b.x ? a.y < b.y : a.x < b.x;
    });
    Polygon hull;
    const auto push = [&](glm::vec2 point, std::size_t base) {
        while (hull.size() >= base + 2 && turn(hull[hull.size() - 2], hull.back(), point) <= 0.0f) {
            hull.pop_back();
        }
        hull.push_back(point);
    };
    for (const auto point : points) push(point, 0);
    const auto base = hull.size() - 1;
    for (std::size_t i = points.size() - 1; i > 0; --i) push(points[i - 1], base);
    hull.pop_back();
    return hull;
}

Polygon clip(Polygon polygon, glm::vec2 normal, float limit) {
    if (polygon.empty()) return polygon;
    Polygon result;
    auto previous = polygon.back();
    float previousSide = glm::dot(normal, previous) - limit;
    for (const auto point : polygon) {
        const float side = glm::dot(normal, point) - limit;
        if ((side <= 0.0f) != (previousSide <= 0.0f)) {
            result.push_back(glm::mix(previous, point, previousSide / (previousSide - side)));
        }
        if (side <= 0.0f) result.push_back(point);
        previous = point;
        previousSide = side;
    }
    return result;
}

void addSilhouette(std::vector<Polygon>& shadows, Polygon points,
                   const StadiumLayout& layout, const glm::vec4& light) {
    auto polygon = convexHull(std::move(points));
    for (float sign : {-1.0f, 1.0f}) {
        polygon = clip(std::move(polygon), {sign, 0}, layout.plot.width * 0.5f);
        polygon = clip(std::move(polygon), {0, sign}, layout.plot.depth * 0.5f);
    }
    if (light.w != 0.0f) {
        // Keep the hard shadow inside the warm lamp's immediate light pool.
        const glm::vec2 center{light.x, light.z};
        for (int i = 0; i < 12; ++i) {
            const auto normal = ovalPoint({1, 1}, i * glm::two_pi<float>() / 12.0f);
            polygon = clip(std::move(polygon), normal, glm::dot(center, normal) + 16.0f);
        }
    }
    if (polygon.size() >= 3) shadows.push_back(std::move(polygon));
}

void addProxy(std::vector<Polygon>& shadows, const Polygon& footprint, float top, float ground,
              const glm::mat4& matrix, const StadiumLayout& layout, const glm::vec4& light) {
    if (light.w != 0.0f && top >= light.y - 0.12f) return;
    Polygon points;
    points.reserve(2 * footprint.size());
    for (const auto point : footprint) {
        points.push_back(project(matrix, {point.x, ground, point.y}));
        points.push_back(project(matrix, {point.x, top, point.y}));
    }
    addSilhouette(shadows, std::move(points), layout, light);
}

Polygon ellipse(glm::vec2 center, glm::vec2 radii, int samples) {
    Polygon polygon;
    polygon.reserve(samples);
    for (int i = 0; i < samples; ++i)
        polygon.push_back(center + ovalPoint(radii, i*glm::two_pi<float>()/samples));
    return polygon;
}

Polygon corners(Footprint box) {
    const auto low = box.center - box.size * 0.5f, high = box.center + box.size * 0.5f;
    return {low, {high.x, low.y}, high, {low.x, high.y}};
}

void drawSilhouettes(const std::vector<Polygon>& shadows, float height) {
    for (const auto& polygon : shadows) {
        glBegin(GL_TRIANGLE_FAN);
        for (const auto p : polygon) glVertex3f(p.x, height, p.y);
        glEnd();
    }
}

void composite(const std::vector<Polygon>& shadows, glm::vec3 tint, float opacity, bool hasStencil, float height, glm::vec2 plotSize) {
    glPushAttrib(GL_ENABLE_BIT | GL_STENCIL_BUFFER_BIT | GL_COLOR_BUFFER_BIT |
                 GL_DEPTH_BUFFER_BIT | GL_CURRENT_BIT);
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_CULL_FACE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    glColor4f(tint.r, tint.g, tint.b, opacity);
    if (hasStencil) {
        glEnable(GL_STENCIL_TEST);
        glStencilMask(shadowBit);
        glStencilFunc(GL_EQUAL, 0, shadowBit);
        glStencilOp(GL_KEEP, GL_KEEP, GL_INVERT);
    }
    drawSilhouettes(shadows, height);

    if (hasStencil) {
        glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
        glStencilFunc(GL_EQUAL, shadowBit, shadowBit);
        glStencilOp(GL_KEEP, GL_KEEP, GL_ZERO);
        glDisable(GL_DEPTH_TEST);
        // Every projected polygon lies in this same plane inside the plot.
        // One covering quad resets the owned bit without replaying the casters.
        const auto half = plotSize*.5f;
        glBegin(GL_QUADS);
        glVertex3f(-half.x,height,-half.y);
        glVertex3f(-half.x,height,half.y);
        glVertex3f(half.x,height,half.y);
        glVertex3f(half.x,height,-half.y);
        glEnd();
    }
    glPopAttrib();
}

struct Receiver {
    glm::vec2 low;
    glm::vec2 high;
    Polygon boundary;
};

Receiver receiver(Polygon boundary) {
    glm::vec2 low = boundary.front(), high = low;
    for (const auto p : boundary) {
        low = glm::min(low, p);
        high = glm::max(high, p);
    }
    return {low, high, std::move(boundary)};
}

std::vector<Receiver> pavingReceivers(const StadiumLayout& layout, const StadiumGrounds& grounds, bool raised) {
    const float scale = layout.outerSize.x / 112.0f;
    std::vector<Receiver> result;
    const auto add = [&](Footprint footprint) { result.push_back(receiver(corners(footprint))); };
    if (raised) {
        for (const auto& path : layout.paths) add(path);
        for (auto area : {layout.parking, layout.serviceLane, layout.playerRoute, grounds.entranceBenchBay}) add(area);
        add({layout.fanShop.center + glm::vec2{-4.8f,11.05f}*scale,
             glm::vec2{6.5f,1.45f}*scale});
        for (Footprint area : std::array<Footprint,3>{{{{2,49.5f},{6,1}},{{37.5f,43},{59,6}},{{74,10},{6,52}}}})
            add({area.center*scale,area.size*scale});
    } else {
        for (Footprint area : std::array<Footprint,9>{{
             {{-21.5f,36.15f},{3,4.3f}},{{40.5f,-5},{1,3.8f}},{{24.5f,29},{15,10}},{{36.5f,28.5f},{9,11}},
             {{56.1f,2},{22.2f,3.6f}},{{69,19},{3.6f,37.6f}},{{64.1f,35.9f},{6.2f,3.8f}},
             {{59.1f,33.5f},{16.2f,1}},{{56,-12.25f},{22,3.5f}}}})
            add({area.center*scale,area.size*scale});
        result.push_back(receiver({{-4*scale,32*scale},{17*scale,26*scale},
                                   {17*scale,34*scale},{-4*scale,34*scale}}));
    }
    const glm::vec2 center{layout.stadiumCenter.x, layout.stadiumCenter.z};
    const auto inner = ellipse(center, layout.outerSize*.5f, 40);
    const auto outer = ellipse(center, layout.outerSize*.5f + glm::vec2{4.22f*scale}, 40);
    if (!raised) for (std::size_t i = 0; i < inner.size(); ++i) {
        const auto j = (i+1)%inner.size();
        result.push_back(receiver({inner[i], outer[i], outer[j], inner[j]}));
    }
    if (!raised) for (const auto& patch : grounds.walkway)
        result.push_back(receiver(Polygon(patch.begin(),patch.end())));
    // Clip the three bends against their asphalt bands, leaving the curbs outside.
    const auto bend = [&](glm::vec2 center, float r, float start) {
        const auto point = [&](int i, float radius) {
            return scale*(center + ovalPoint(glm::vec2{radius}, glm::radians(start+90.f*i/parkingBendSegments)));
        };
        for (int i = 0; i < parkingBendSegments; ++i) {
            result.push_back(receiver({point(i,r-3), point(i,r+3), point(i+1,r+3), point(i+1,r-3)}));
        }
    };
    if (raised) {
        bend({8,49},6,180);
        bend({67,36},7,0);
        bend({67,-16},7,-90);
    }
    return result;
}

std::vector<Polygon> clipToPaving(const std::vector<Polygon>& shadows,
                                  const std::vector<Receiver>& receivers) {
    std::vector<Polygon> result;
    for (const auto& shadow : shadows) {
        auto low = shadow.front(), high = low;
        for (const auto p : shadow) {
            low = glm::min(low, p);
            high = glm::max(high, p);
        }
        for (const auto& receiver : receivers) {
            if (low.x >= receiver.high.x || high.x <= receiver.low.x ||
                low.y >= receiver.high.y || high.y <= receiver.low.y) continue;
            Polygon piece = shadow;
            for (std::size_t i = 0; i < receiver.boundary.size(); ++i) {
                const auto a = receiver.boundary[i], b = receiver.boundary[(i+1)%receiver.boundary.size()];
                const glm::vec2 normal{b.y-a.y,a.x-b.x};
                piece = clip(std::move(piece), normal, glm::dot(normal,a));
            }
            if (piece.size() >= 3) result.push_back(std::move(piece));
        }
    }
    return result;
}

}  // namespace

void drawStadiumShadows(const StadiumLayout& layout, const StadiumGrounds& grounds, const citylab::Frame& frame,
                        const ParkingCarPose& car, const std::array<glm::vec3,2>& entryArm,
                        glm::vec3 craneHead, const glm::mat4& dish, float night, bool hasStencil) {
    const float scale = layout.outerSize.x / 112.0f;
    const auto pavement = pavingReceivers(layout, grounds, true);
    const auto concourse = pavingReceivers(layout, grounds, false);
    std::vector<Receiver> gardens;
    for (const auto& garden : grounds.gardens) gardens.push_back(receiver(Polygon(garden.begin(),garden.end())));
    const auto monument = layout.monument.center;
    const auto marker = glm::vec3{monument.x, 4.53f, monument.y};
    const auto cast = [&](glm::vec4 light, float height) {
        const auto matrix = projection(light, height);
        const auto positional = light.w > 0;
        std::vector<Polygon> shadows;
        const auto box = [&](Footprint shape, float top, float base = 0.0f) {
            addProxy(shadows, corners(shape), top, base, matrix, layout, light);
        };
        const auto round = [&](glm::vec2 center, float radius, int sides, float top, float base) {
            addProxy(shadows, ellipse(center, glm::vec2{radius}, sides), top, base, matrix, layout, light);
        };

        Polygon plinth;
        for (const auto profile : std::array<glm::vec2, 4>{{{2.4f,.13f},{2.4f,.44f},{.85f,.79f},{.84f,2.17f}}}) {
            for (const auto p : ellipse(monument, glm::vec2{profile.x*scale}, 12))
                plinth.push_back(project(matrix, {p.x,profile.y,p.y}));
        }
        addSilhouette(shadows, std::move(plinth), layout, light);
        Polygon ball;
        for (const float y : {-0.72f, 0.0f, .72f}) {
            for (const auto p : ellipse(monument, glm::vec2{std::sqrt(1-y*y)*1.14f*scale}, 12))
                ball.push_back(project(matrix, {p.x,3.39f+y*1.14f,p.y}));
        }
        ball.push_back(project(matrix, marker));
        ball.push_back(project(matrix, marker - glm::vec3{0,2.28f,0}));
        addSilhouette(shadows, std::move(ball), layout, light);
        for (float x : {18.f,31.f}) box({{x*scale,29*scale},{.56f*scale,1.80f*scale}}, .99f);
        for (float x : {21.f,24.5f,28.f}) round({x*scale,33.65f*scale},.095f*scale,6,.94f,.12f);
        for (const auto& tree : grounds.trees) {
            if (positional && glm::length(tree.position-glm::vec2{light.x,light.z}) > 14.0f) continue;
            round(tree.position, tree.trunkDiameter*.55f, 4, tree.crownBase+tree.ground+.06f, tree.ground);
            round(tree.position, tree.crownWidth*.38f, 5, tree.height+tree.ground-.27f, tree.crownBase+tree.ground+.45f);
        }
        if (positional) return shadows;

        const float yaw = glm::radians(layout.stadiumYawDegrees);
        const auto stadiumPoint = [&](glm::vec2 p) {
            return glm::vec2{layout.stadiumCenter.x, layout.stadiumCenter.z} +
                glm::vec2{std::cos(yaw)*p.x + std::sin(yaw)*p.y, -std::sin(yaw)*p.x + std::cos(yaw)*p.y};
        };
        auto shell = ellipse({}, layout.outerSize*.5f, 24);
        for (auto& p : shell) p = stadiumPoint(p);
        addProxy(shadows, shell, layout.roofHeight, 0.0f, matrix, layout, light);
        box(layout.fanShop, 4.2f*scale);
        box(layout.operationsCenter,4.0f*scale);
        Polygon reflector;
        for (int i = 0; i < 8; ++i) {
            const auto p = ovalPoint(glm::vec2{broadcastDishRadius},glm::two_pi<float>()*i/8);
            reflector.push_back(project(matrix,glm::vec3(dish*glm::vec4{p.x,broadcastDishRim,p.y,1})));
        }
        addSilhouette(shadows,std::move(reflector),layout,light);
        box(layout.ticketOffice, 3.0f*scale);
        for (float side : {-1.f,1.f}) {
            const auto p = layout.entrancePortal.center + glm::vec2{side*(layout.plot.gateWidth*.5f+.5f),0};
            box({p,{.57f,.8f}},8.5f);
        }
        box(layout.entrancePortal,9.35f,8.42f);
        const auto vehicle = movingCarShadow(car);
        addProxy(shadows,Polygon(vehicle.perimeter.begin(),vehicle.perimeter.end()),
                 vehicle.height,movingCarGround,matrix,layout,light);
        box(layout.entranceBillboard,5.32f*scale,1.9f*scale);
        {
            Polygon projected;
            for (const auto point : entryArm) for (float x : {-.075f,.075f})
                for (float z : {-.075f,.075f})
                    projected.push_back(project(matrix,point+glm::vec3{x,.06f,z}));
            addSilhouette(shadows, std::move(projected), layout, light);
        }
        const auto crane = stadiumPoint({craneHead.x,craneHead.z});
        const glm::vec2 craneBase = stadiumPoint({layout.pitch.center.x+10.f*scale,
            layout.pitch.center.y+layout.pitch.size.y*.5f+layout.sidelineClearance+4.75f*scale});
        Polygon boom;
        for (float x : {-.22f,.22f}) for (float z : {-.22f,.22f}) {
            boom.push_back(project(matrix,{crane.x+x,craneHead.y,crane.y+z}));
            boom.push_back(project(matrix,{craneBase.x+x,.70f*scale,craneBase.y+z}));
        }
        addSilhouette(shadows,std::move(boom),layout,light);
        for (const auto& car : parkedCarFootprints(layout)) box(car,1.44f*scale);
        for (float x : {-28.f,-21.f,14.f,22.f})
            round({x*scale,layout.plot.depth*.5f-2*scale}, .055f*scale, 4, 5.75f*scale, 0);
        return shadows;
    };
    const glm::vec2 plotSize{layout.plot.width,layout.plot.depth};
    const auto shadow = [&](glm::vec4 light, glm::vec3 tint, float opacity) {
        composite(cast(light, lawnY), tint, opacity, hasStencil, lawnY, plotSize);
        composite(clipToPaving(cast(light, gardenY), gardens), tint, opacity, hasStencil, gardenY, plotSize);
        composite(clipToPaving(cast(light, concourseY), concourse), tint, opacity, hasStencil, concourseY, plotSize);
        composite(clipToPaving(cast(light, pavingY), pavement), tint, opacity, hasStencil, pavingY, plotSize);
    };
    if (frame.sunDirection.y > .018f) {
        const glm::vec4 sun{frame.sunDirection, 0.0f};
        shadow(sun, {0.06f, 0.09f, 0.15f}, 0.32f * glm::smoothstep(.018f, 0.12f, sun.y));
        if (showingNormals()) {
            const auto target = project(projection(sun, concourseY), marker);
            if (std::abs(target.x) < layout.plot.width * 0.5f && std::abs(target.y) < layout.plot.depth * 0.5f)
                drawSurfaceMarker({target.x, concourseY, target.y});
        }
    }
    if (night > 0.0f) {
        shadow(glm::vec4{entranceLampPosition(layout),1}, {0.06f,0.08f,0.13f}, .43f*night);
    }
}

void drawPitchShadows(const StadiumLayout& layout, const PitchScene& pitch, glm::vec3 craneHead,
                      float night, bool hasStencil) {
    if (night <= 0 || showingNormals()) return;
    constexpr float plane = previewMarkingHeight + .004f;
    const glm::vec4 light{pitchFloodlightPosition(layout),1.0f};
    const auto matrix = projection(light, plane);
    std::vector<Polygon> shadows;
    const StadiumLayout& local = layout;
    const auto proxy = [&](Footprint bounds, float top, float base) {
        Polygon placed;
        for (const auto corner : corners(bounds)) {
            const auto point = pitchPointInStadium(layout,{corner.x,0,corner.y});
            placed.push_back({point.x,point.z});
        }
        addProxy(shadows,placed,top+previewMarkingHeight,base+previewMarkingHeight,matrix,local,light);
    };
    const float z = layout.pitch.size.y*.5f;
    const float scale = layout.pitch.size.x/70.0f;
    for (float side : {-1.f,1.f}) {
        for (float post : {-1.f,1.f})
            proxy({{side*pitch.halfLength,post*pitch.goalWidth*.5f},{goalPostWidth,goalPostWidth}},
                   pitch.goalHeight,0.0f);
        proxy({{side*pitch.halfLength,0},{goalPostWidth,pitch.goalWidth}},pitch.goalHeight,pitch.goalHeight-.12f);
        proxy({{side*9.6f*scale,-z-layout.sidelineClearance-1.92f*scale},{14.8f*scale,2.12f*scale}},2.14f*scale,1.99f*scale);
    }
    addProxy(shadows,corners({{craneHead.x,craneHead.z},{.72f*scale,.48f*scale}}),
             craneHead.y+.23f*scale,craneHead.y-.23f*scale,matrix,layout,light);
    Polygon pitchBoundary;
    for (const auto c : corners({{},layout.pitch.size})) {
        const auto p = pitchPointInStadium(layout,{c.x,0,c.y});
        pitchBoundary.push_back({p.x,p.z});
    }
    const auto onField = clipToPaving(shadows, {receiver(std::move(pitchBoundary))});
    // The cleanup quad covers the infield only, in the current stadium frame.
    composite(onField,{.045f,.07f,.12f},.28f*night,hasStencil,plane,layout.pitch.size+glm::vec2{6.0f});
}

}  // namespace team12
