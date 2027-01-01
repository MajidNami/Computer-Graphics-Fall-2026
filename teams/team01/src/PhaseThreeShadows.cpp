#include "PhaseThree.h"
#include "ObservatoryVisit.h"



namespace team01::night {
namespace {

using Points = std::vector<glm::vec3>;
using Polygon = std::vector<glm::vec2>;

float cross2(glm::vec2 a, glm::vec2 b) { return a.x*b.y - a.y*b.x; }

Polygon convexSilhouette(Polygon points) {
    std::sort(points.begin(), points.end(), [](const auto& a, const auto& b) {
        return a.x < b.x || (a.x == b.x && a.y < b.y);
    });
    if (points.size() < 3) return points;
    Polygon hull;
    hull.reserve(points.size() * 2);
    const auto append = [&](const glm::vec2& p, std::size_t edge) {
        while (hull.size() > edge &&
            cross2(hull.back()-hull[hull.size()-2], p-hull.back()) <= 0.f)
            hull.pop_back();
        hull.push_back(p);
    };
    for (const auto& point : points) append(point,1);
    const auto split = hull.size();
    for (auto it = points.rbegin()+1; it != points.rend(); ++it) append(*it,split);
    hull.pop_back();
    return hull;
}

Polygon clipEdge(const Polygon& poly, unsigned axis, float sign, float limit) {
    if (poly.empty()) return {};
    Polygon out;
    out.reserve(poly.size() + 1);
    auto a = poly.back();
    float da = limit - sign * a[axis];
    for (const auto& b : poly) {
        const float db = limit - sign * b[axis];
        if ((da >= 0) != (db >= 0)) out.push_back(a + (b-a) * (da/(da-db)));
        if (db >= 0) out.push_back(b);
        a = b;
        da = db;
    }
    return out;
}

void emitShadow(Polygon poly, const PlotLayout& p, float alpha, bool night) {
    auto hull = convexSilhouette(std::move(poly));
    hull = clipEdge(hull,0,1,p.halfWidth-.13f);
    hull = clipEdge(hull,0,-1,p.halfWidth-.13f);
    hull = clipEdge(hull,1,1,p.halfDepth-.13f);
    hull = clipEdge(hull,1,-1,p.halfDepth-.13f);
    if (hull.size() < 3) return;

    constexpr float border = .32f;
    glm::vec2 center{};
    for (const auto& v : hull) center += v;
    center /= static_cast<float>(hull.size());
    const Color dark = night ? Color{.045f,.058f,.093f} : Color{.13f,.16f,.21f};
    const auto color = [&](float opacity) { glColor4f(dark.r,dark.g,dark.b,opacity); };
    const auto emit = [](const glm::vec2& p) { glVertex3f(p.x,receiverY,p.y); };

    // Winding in x/z maps to downward normals. Submit the reverse on the ground.
    glBegin(GL_TRIANGLE_FAN);
    color(alpha);
    for (auto i = hull.rbegin(); i != hull.rend(); ++i) emit(*i);
    glEnd();
    glBegin(GL_QUAD_STRIP);
    for (std::size_t i = 0; i <= hull.size(); ++i) {
        const auto v = hull[(hull.size()-i) % hull.size()];
        const auto d = v-center;
        const auto expanded = v + d * (border / std::max(border,glm::length(d)));
        color(alpha);
        emit(v);
        color(0);
        emit({std::clamp(expanded.x, -p.halfWidth+.035f, p.halfWidth-.035f),
              std::clamp(expanded.y, -p.halfDepth+.035f, p.halfDepth-.035f)});
    }
    glEnd();
}

glm::vec2 sunProjection(glm::vec3 q, glm::vec3 sun) {
    const auto shadow = q - sun * ((q.y - receiverY) / sun.y);
    return {shadow.x,shadow.z};
}

glm::vec2 pointProjection(glm::vec3 q, glm::vec3 lamp) {
    const auto shadow = lamp + (q-lamp) * ((lamp.y-receiverY)/(lamp.y-q.y));
    return {shadow.x,shadow.z};
}

void ring(Points& points, glm::vec3 center, float rx, float rz, int facets) {
    for (int i = 0; i < facets; ++i) {
        const float angle = 2*mesh::pi*i/facets;
        points.push_back(center+glm::vec3(std::sin(angle)*rx,0,std::cos(angle)*rz));
    }
}

void bounds(Points& points, glm::vec3 center, float w, float d, float height) {
    for (float y : {0.f,height})
        for (float x : {-w,w})
            for (float z : {-d,d}) points.push_back(center + glm::vec3(x,y,z));
}

template <class Project>
void project(const Points& points, const PlotLayout& p, const Project& projection, float opacity,
             bool night = false) {
    Polygon silhouette;
    silhouette.reserve(points.size());
    for (const auto& q : points) silhouette.push_back(projection(q));
    emitShadow(std::move(silhouette),p,opacity,night);
}

}  // namespace

Shadows::Shadows(const PlotLayout& p) {
    observatory_.reserve(121);
    planetarium_.reserve(117);
    for (float y : {0.f,17.2f}) ring(observatory_,{p.observatoryX,y,p.observatoryZ},17.75f,17.75f,24);
    for (int i = 1; i <= 3; ++i) {
        const float a = .5f*mesh::pi*i/4;
        ring(observatory_,{p.observatoryX,18.05f+11.55f*std::sin(a),p.observatoryZ},
             13.55f*std::cos(a),13.55f*std::cos(a),24);
    }
    observatory_.push_back({p.observatoryX,29.60f,p.observatoryZ});
    const float receptionDepth = (observatory::receptionFront - observatory::receptionBack)*.5f;
    const glm::vec3 receptionCenter{p.observatoryX, 0, p.observatoryZ + observatory::receptionBack+receptionDepth};
    bounds(observatory_, receptionCenter, observatory::receptionHalfWidth+.38f, receptionDepth+.45f,
           observatory::receptionRoof);
    bounds(observatory_, receptionCenter, 6.67f, receptionDepth+.74f, observatory::receptionCrown);

    const float planetariumZ = p.planetariumZ - 2.8f;
    for (float y : {0.f,6.25f}) ring(planetarium_,{p.planetariumX,y,planetariumZ},13.25f,13.25f,24);
    for (int i = 1; i <= 3; ++i) {
        const float a = .5f*mesh::pi*i/4;
        ring(planetarium_,{p.planetariumX,6.25f+10.5f*std::sin(a),planetariumZ},
             13.25f*std::cos(a),13.25f*std::cos(a),20);
    }
    planetarium_.push_back({p.planetariumX,16.75f,planetariumZ});
    bounds(planetarium_,{p.planetariumX,0,p.planetariumZ+12.075f},7.42f,3.925f,4.90f);
    const auto entrance = canopyOrigin(p);
    // Four exterior corners of the actual bicubic patch meshes.
    constexpr glm::vec3 corners[] = {{-canopyHalfWidth,4.95f,-canopyHalfDepth},
        {canopyHalfWidth,5.08f,-canopyHalfDepth},{-canopyHalfWidth,5.12f,canopyHalfDepth},
        {canopyHalfWidth,5.37f,canopyHalfDepth}};
    for (const auto& q : corners) canopy_.push_back(entrance+q);

    const auto base = lanternOrigin(p);
    bounds(lantern_,base,lanternHalfSquare,lanternHalfSquare,.16f);
    ring(lantern_,base+glm::vec3(0,.61f,0),.18f,.18f,12);
    bounds(lantern_,base+glm::vec3(0,1.72f,0),.26f,.26f,lanternHeight-1.72f);
}

namespace {

void daylightShadows(const PlotLayout& p, const citylab::Frame& frame,
                     const Flight& flight, bool marker,
                     const Points& observatory, const Points& planetarium, const Points& canopy) {
    if (frame.sunDirection.y <= .045f) return;
    const auto shadow = [&](const glm::vec3& point) { return sunProjection(point,frame.sunDirection); };
    const float alpha = .38f * std::clamp((frame.sunDirection.y - .045f)/.17f,0.f,1.f);
    project(observatory,p,shadow,alpha);
    project(planetarium,p,shadow,alpha);
    project(canopy,p,shadow,alpha*.83f);

    Points points;
    points.reserve(8);
    const auto center = carrierPosition(flight);
    const auto ahead = carrierDirection(flight);
    const glm::vec3 across{ahead.z,0,-ahead.x};
    for (float y : {0.f,.72f})
        for (float u : {-.83f,.83f})
            for (float v : {-.34f,.34f}) points.push_back(center+ahead*u+across*v+glm::vec3(0,y,0));
    project(points,p,shadow,alpha*.95f);

    if (marker) {
        const auto mark = shadow(canopy.back());
        if (std::abs(mark.x) < p.halfWidth-.17f && std::abs(mark.y) < p.halfDepth-.17f) {
            glColor4f(1,.70f,.25f,1);
            glPushMatrix();
            glTranslatef(mark.x,receiverY+.108f,mark.y);
            citylab::shapes::sphere(.108f,8,5);
            glPopMatrix();
        }
    }
}

}  // namespace

void Shadows::draw(const PlotLayout& p, const citylab::Frame& frame, const Flight& flight, bool marker) const {
    glPushAttrib(GL_ENABLE_BIT | GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_CURRENT_BIT);
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_CULL_FACE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    daylightShadows(p,frame,flight,marker,observatory_,planetarium_,canopy_);

    const float dusk = nightLevel(frame.daylight);
    if (dusk > 0) {
        const auto lamp = gardenLight(p).position;
        project(lantern_,p,[&](const auto& q) { return pointProjection(q,lamp); },.53f*dusk,true);
    }
    glPopAttrib();
}

}  // namespace team01::night
