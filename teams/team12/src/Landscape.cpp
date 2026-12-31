#include "Textures.h"
#include "Materials.h"
#include "Lighting.h"
#include "Landscape.h"
#include "Plaza.h"

#include <algorithm>
#include <cmath>
#include <citylab/CityLab.h>
#include <glm/gtc/constants.hpp>

namespace team12 {
namespace {

constexpr glm::vec3 lawn{0.24f, 0.36f, 0.22f};
constexpr glm::vec3 foliage{0.17f, 0.31f, 0.19f};
constexpr glm::vec3 wood{0.37f, 0.22f, 0.13f};
constexpr glm::vec3 ivory{0.93f, 0.91f, 0.83f};

glm::vec3 truncate(glm::vec3 from, glm::vec3 toward) {
    return (from * 2.0f + toward) / 3.0f;
}

template<std::size_t N>
void addBallPanel(Mesh& mesh, std::array<glm::vec3, N> corners) {
    glm::vec3 center{};
    for (const auto corner : corners) {
        center += corner;
    }
    center /= static_cast<float>(N);
    if (glm::dot(glm::cross(corners[1] - corners[0], corners[2] - corners[0]), center) < 0.0f) {
        std::reverse(corners.begin(), corners.end());
    }
    for (std::size_t i = 1; i + 1 < N; ++i) {
        addTriangle(mesh, corners[0], corners[i], corners[i + 1]);
    }
}

}  // namespace

void buildFootball(Mesh& whitePanels, Mesh& blackPanels) {
    const float golden = (1.0f + std::sqrt(5.0f)) * 0.5f;
    const std::array<glm::vec3, 12> corners{{
        {0,-1,-golden}, {0,-1,golden}, {0,1,-golden}, {0,1,golden},
        {-1,-golden,0}, {-1,golden,0}, {1,-golden,0}, {1,golden,0},
        {-golden,0,-1}, {golden,0,-1}, {-golden,0,1}, {golden,0,1},
    }};
    const auto adjacent = [&](int a, int b) {
        const auto delta = corners[a] - corners[b];
        return std::abs(glm::dot(delta, delta) - 4.0f) < 0.001f;
    };
    for (int a = 0; a < 12; ++a) {
        std::array<glm::vec3, 5> pentagon{};
        std::size_t count = 0;
        for (int b = 0; b < 12; ++b) {
            if (adjacent(a, b)) pentagon[count++] = truncate(corners[a], corners[b]);
        }
        const auto axis = glm::normalize(corners[a]);
        const auto right = glm::normalize(pentagon[0] - axis * glm::dot(axis, pentagon[0]));
        const auto up = glm::cross(axis, right);
        const auto angle = [&](glm::vec3 v) { return std::atan2(glm::dot(v, up), glm::dot(v, right)); };
        std::sort(pentagon.begin(), pentagon.end(),
            [&](glm::vec3 lhs, glm::vec3 rhs) { return angle(lhs) < angle(rhs); });
        addBallPanel(blackPanels, pentagon);

        for (int b = a + 1; b < 12; ++b) {
            if (!adjacent(a, b)) continue;
            for (int c = b + 1; c < 12; ++c) {
                if (!adjacent(a, c) || !adjacent(b, c)) continue;
                const auto x = corners[a], y = corners[b], z = corners[c];
                addBallPanel(whitePanels, std::array<glm::vec3, 6>{
                    truncate(x, y), truncate(y, x), truncate(y, z),
                    truncate(z, y), truncate(z, x), truncate(x, z)});
            }
        }
    }
}

namespace {

void drawMonument(const StadiumLayout& layout, const StadiumGrounds& grounds, GLuint stone) {
    const ScopedMatrix monument;
    glTranslatef(layout.monument.center.x,.12f,layout.monument.center.y);
    const float scale = layout.monument.size.x / 5.0f;
    glScalef(scale,1,scale);
    // Revolve the stepped stone rim, planted ring and tapered support together.
    const auto ring = [stone](float r0,float y0,float r1,float y1,glm::vec3 color,bool stoneBand = false) {
        Mesh band;
        const auto point = [](int i,float radius,float height) {
            const auto v = ovalPoint({radius,radius},glm::two_pi<float>()*i/20);
            return glm::vec3{v.x,height,v.y};
        };
        for (int i=0; i<20; ++i) {
            const auto a = point(i,r0,y0), b = point(i,r1,y1);
            const auto c = point(i+1,r1,y1), d = point(i+1,r0,y0);
            const auto normal = glm::normalize(glm::cross(b-a,d-a));
            const float repeat = std::max(1.f,std::round(glm::pi<float>()*(r0+r1)/1.5f));
            const float u = repeat*i/20.f, next = repeat*(i+1)/20.f;
            const float v = std::hypot(r1-r0,y1-y0);
            addSmoothTriangle(band,{a,normal,{u,0}},{b,normal,{u,v}},{c,normal,{next,v}});
            addSmoothTriangle(band,{a,normal,{u,0}},{c,normal,{next,v}},{d,normal,{next,0}});
        }
        drawTexturedMesh(band,color,stoneBand ? stone : 0);
    };
    ring(2.4f,0,2.4f,.32f,palette::steel,true);
    ring(2.4f,.32f,2.16f,.32f,ivory,true);
    ring(2.16f,.32f,1.8f,.55f,foliage);
    ring(1.8f,.55f,1.15f,.45f,lawn);
    ring(1.15f,.45f,.85f,.67f,ivory,true);
    ring(.85f,.67f,.54f,1.88f,palette::facadeRed);
    ring(.54f,1.88f,.84f,2.05f,palette::steel);
    ring(.84f,2.05f,.35f,2.16f,ivory,true);
    const ScopedMatrix ball;
    glTranslatef(0.0f, 3.27f, 0.0f);
    glRotatef(18.0f, 0.0f, 0.0f, 1.0f);
    glScalef(0.75f, 0.75f, 0.75f);
    const ScopedMaterial finish{polished};
    drawMesh(grounds.whiteBallPanels, ivory);
    drawMesh(grounds.blackBallPanels, {0.08f, 0.09f, 0.10f});
}

<<<<<<< HEAD
// A cross-section runs from the walk towards the lawn. Successive stations
// define the paving, planting and shadow receivers from the same boundaries.
struct Station {
    glm::vec2 inner, outward;
    float depth;
    glm::vec2 at(float distance) const { return inner + distance*outward; }
};

void plantGardens(StadiumGrounds& grounds, const StadiumLayout& layout) {
    const float scale = layout.outerSize.x/112.f;
    const auto point = [scale](glm::vec2 p,float y) { return glm::vec3{p.x*scale,y,p.y*scale}; };
    auto& beds = grounds.planting;
    const auto tree = [&](glm::vec2 p,bool tall,float ground = .10f) {
        const auto index = grounds.trees.size();
        const float growth = scale*(.94f + .055f*float((index*7)%3));
        grounds.trees.push_back({p*scale,(tall ? 6.45f : 4.85f)*growth,
            (tall ? 4.35f : 3.55f)*growth,(tall ? 2.35f : 1.85f)*growth,
            (tall ? .30f : .23f)*growth,float(index*137%360),ground});
    };
    const auto border = [&](glm::vec2 a,glm::vec2 b,glm::vec2 c,glm::vec2 d) {
        addQuad(beds.edging,point(a,.012f),point(b,.012f),point(c,.10f),point(d,.10f));
    };
    // A row of smaller street trees frames the drive without screening the entrance.
    for (float x : {31.f,41.f,51.f,61.f}) {
        tree({x,47.68f},false,.01f);
    }
    const auto plant = [&](int count,int trees,bool tall,bool walk,const auto& station) {
        for (int i=0; i<count; ++i) {
            const auto a = station(float(i)/count), b = station(float(i+1)/count);
            const auto band = [&](Mesh& mesh,float l,float r,float y,float top) {
                addQuad(mesh,point(a.at(l),y),point(b.at(l),y),point(b.at(r),top),point(a.at(r),top));
            };
            const auto outerA = a.at(a.depth), outerB = b.at(b.depth);
            border(a.at(-.15f),b.at(-.15f),b.inner,a.inner);
            border(b.at(b.depth+.15f),a.at(a.depth+.15f),outerA,outerB);
            if (i == 0) border(a.at(a.depth+.15f),a.at(-.15f),a.inner,outerA);
            if (i+1 == count) border(b.at(-.15f),b.at(b.depth+.15f),outerB,b.inner);
            // Dark bark under the clipped hedge, with a broad meadow behind.
            band(beds.mulch,0,1.12f,.10f,.10f);
            addQuad(beds.meadow,point(a.at(1.12f),.10f),point(b.at(1.12f),.10f),
                    point(outerB,.10f),point(outerA,.10f));
            grounds.gardens.push_back({a.inner*scale,outerA*scale,outerB*scale,b.inner*scale});
            band(beds.hedge,.45f,.53f,.10f,.58f);
            band(beds.hedge,.53f,.94f,.58f,.58f);
            band(beds.hedge,.94f,1.02f,.58f,.10f);
            const auto endCap = [&](const Station& s,bool first) {
                const auto a0 = point(s.at(.45f),.10f), a1 = point(s.at(.53f),.58f);
                const auto b0 = point(s.at(1.02f),.10f), b1 = point(s.at(.94f),.58f);
                if (first) addQuad(beds.hedge,b0,a0,a1,b1);
                else addQuad(beds.hedge,a0,b0,b1,a1);
            };
            if (!i) endCap(a,true);
            if (i+1 == count) endCap(b,false);
            // Tufts alternate with drifts of white and carmine perennials.
            for (int j=0;j<3;++j) {
                const float fraction = (j+.5f)/3.f;
                const Station s{glm::mix(a.inner,b.inner,fraction),
                                glm::normalize(glm::mix(a.outward,b.outward,fraction)),0};
                const auto base = point(s.at(.24f),.10f);
                const glm::vec3 lateral{s.outward.y*scale,0,-s.outward.x*scale};
                const glm::vec3 across{s.outward.x*scale,0,s.outward.y*scale};
                for (int k=-1;k<=1;++k) {
                    const auto tip = base + lateral*(k*.27f) - across*(k ? .09f : .02f) + glm::vec3{0,k ? .27f : .38f,0};
                    addTriangle(beds.sedges,base+lateral*.105f,base-lateral*.105f,tip);
                }
                if (j==1) continue;
                auto& flowers = (i/2)%2 ? beds.white : beds.red;
                const auto head = base + glm::vec3{0,.32f,0};
                const auto peak = head + glm::vec3{0,.09f,0};
                const auto left = head-lateral*.16f, right = head+lateral*.16f;
                const auto lip = head-across*.16f-glm::vec3{0,.075f,0};
                addTriangle(flowers,left,lip,peak);
                addTriangle(flowers,lip,right,peak);
                const auto back = head+across*.12f;
                addTriangle(flowers,right,back,peak);
                addTriangle(flowers,back,left,peak);
            }
            if (walk) {
                const auto left = a.at(a.depth+.19f), right = b.at(b.depth+.19f);
                const auto farA = a.at(a.depth+2.85f), farB = b.at(b.depth+2.85f);
                addQuad(beds.walk,point(left,.106f),point(right,.106f),point(farB,.106f),point(farA,.106f));
                grounds.walkway.push_back({left*scale,farA*scale,farB*scale,right*scale});
            }
        }
        for (int i=0;i<trees;++i) {
            const auto s = station((i+.65f)/(trees+.3f));
            tree(s.at(1.12f+(s.depth-1.12f)*.53f),tall);
            if (i == 0 || i+1 == trees) continue;
            // Small understorey groups on the grass side of the trunk line.
            for (int j : {-1,1}) {
                const auto offset = glm::vec2{-s.outward.y,s.outward.x}*(j*.58f);
                const auto p = point(s.at(s.depth-.91f)+offset,.10f);
                const float radius = scale*(j<0 ? .61f : .48f);
                const auto edge = [&](int k) {
                    const auto v = ovalPoint({radius,radius},glm::two_pi<float>()*(k%5)/5.f);
                    return p+glm::vec3{v.x,.22f,v.y};
                };
                for (int k=0;k<5;++k) {
                    const auto l = edge(k), r = edge(k+1);
                    addTriangle(beds.shrubs,l,p+glm::vec3{0,radius,0},r);
                    const auto foot = [&](glm::vec3 v) {
                        return p+glm::vec3{v.x-p.x,0,v.z-p.z}*.78f;
                    };
                    addQuad(beds.shrubs,l,r,foot(r),foot(l));
                }
            }
        }
    };
    const glm::vec2 center{layout.stadiumCenter.x,layout.stadiumCenter.z};
    const auto innerEdge = layout.outerSize*.5f/scale + glm::vec2{4.90f};
    const auto arc = [&](float start,float end,float width,int count,int trees,bool walk) {
        const auto station = [&](float t) {
            const float angle = glm::radians(glm::mix(start,end,t));
            const auto unit = ovalPoint({1,1},angle);
            return Station{center/scale + innerEdge*unit,unit,
                           1.45f+width*std::sin(glm::pi<float>()*t)};
        };
        plant(count,trees,true,walk,station);
        for (int i=0;i<count;i+=3) {
            const auto s = station((i+.5f)/count);
            grounds.pathLights.push_back({s.at(-.72f)*scale,0,scale,.106f});
        }
        if (walk) {
            for (float t : {.10f,.25f,.48f,.62f,.88f}) {
                const auto s = station(t);
                grounds.pathLights.push_back({s.at(s.depth+.40f)*scale,0,scale,.106f});
            }
            for (float t : {.32f,.69f}) {
                const auto s = station(t);
                const auto ahead = station(t+.001f);
                const auto p = s.at(s.depth+2.27f);
                const auto tangent = glm::normalize(ahead.at(ahead.depth+2.27f)-p);
                const float yaw = glm::degrees(std::atan2(-tangent.y,tangent.x));
                grounds.benches.push_back({p*scale,yaw,scale,.106f});
                grounds.bins.push_back({(p+tangent*1.4f)*scale,yaw,scale,.106f});
            }
            // Flare the ends of the garden walk into the main concourse.
            for (float t : {0.f,1.f}) {
                const auto s = station(t);
                const auto e = station(t+(t ? .075f : -.075f));
                const auto a = s.at(s.depth+.19f), b = s.at(s.depth+2.85f);
                const auto c = e.at(-1.15f), d = e.at(-3.7f);
                if (t) addQuad(beds.walk,point(a,.106f),point(d,.102f),point(c,.102f),point(b,.106f));
                else addQuad(beds.walk,point(d,.102f),point(a,.106f),point(b,.106f),point(c,.102f));
            }
        }
    };
    arc(100,153,6.5f,16,7,true);
    arc(203,248,5.8f,9,5,false);
    arc(292,328,5.2f,8,4,false);
    arc(22,38,3.8f,6,2,false);
    // Two matching bow-shaped groves beside the parking and shop walks.
    for (float z : {-6.9f,7.f}) {
        plant(9,3,false,false,[=](float t) {
            const float bow = std::sin(glm::pi<float>()*t);
            return Station{{66.25f-19.8f*t,z-1.55f*bow},{0,1},1.55f+(z<0?3.25f:6.5f)*bow};
        });
    }
    // Include height in the UVs so the vertical hedge faces also carry leaf detail.
    for (auto& face : beds.hedge) for (auto& v : face.vertices) {
        const auto p = v.position;
        v.uv = glm::vec2{p.x+p.y,p.z-p.y}/1.2f;
    }
    mapGroundUv(beds.meadow,4.f);
    mapGroundUv(beds.mulch,.82f);
    mapGroundUv(beds.walk,2.f);
    mapGroundUv(beds.edging,1.25f);
}

void drawTree(const LandscapeTree& tree) {
=======
void drawTree(const LandscapeTree& tree, const citylab::PlotInfo& plot) {
>>>>>>> 38a16aa223148eb1a2d114c0b78f0de212133f0e
    const ScopedMatrix frame;
    glTranslatef(tree.position.x,tree.ground,tree.position.y);
    glRotatef(tree.yaw,0,1,0);

    constexpr int sides = 6;
    const float trunkRadius = tree.trunkDiameter*.5f;
    const float width = tree.crownWidth*.5f;
    const float height = tree.height - tree.crownBase;
    Mesh trunk, crown;
    const auto axis = [](int i) { return ovalPoint({1,1}, (i%sides)*glm::two_pi<float>()/sides); };
    const auto trunkVertex = [&](int i, float y, float radius) -> SurfaceVertex {
        const auto p = axis(i);
        const float taper = .36f*trunkRadius/(tree.crownBase+.45f);
        return {{p.x*radius,y,p.y*radius},glm::normalize(glm::vec3{p.x,taper,p.y})};
    };
    const auto section = [&](Mesh& mesh, SurfaceVertex a, SurfaceVertex b, SurfaceVertex c, SurfaceVertex d) {
        addSmoothTriangle(mesh,a,b,c);
        addSmoothTriangle(mesh,a,c,d);
    };
    for (int i=0; i<sides; ++i) {
        section(trunk, trunkVertex(i,0,trunkRadius), trunkVertex(i,tree.crownBase+.45f,.64f*trunkRadius),
                trunkVertex(i+1,tree.crownBase+.45f,.64f*trunkRadius), trunkVertex(i+1,0,trunkRadius));
    }
    constexpr std::array<glm::vec2,3> profile{{{.56f,.075f},{1.f,.43f},{.74f,.82f}}};
    constexpr std::array<float,sides> lobes{{1.0f,.88f,.97f,.92f,1.02f,.88f}};
    const auto crownVertex = [&](int i, std::size_t level) -> SurfaceVertex {
        const auto radial = ovalPoint({1,1}, (i%sides)*glm::two_pi<float>()/sides + level*.12f);
        const auto here = profile[level];
        const auto prev = level ? profile[level-1] : glm::vec2{0,0};
        const auto next = level+1 < profile.size() ? profile[level+1] : glm::vec2{0,1};
        const auto tangent = (next-prev)*glm::vec2{width,height};
        const auto normal = glm::normalize(glm::vec3{radial.x*tangent.y,-tangent.x,radial.y*tangent.y});
        const float r = here.x*width*lobes[i%sides];
        return {{radial.x*r+here.y*.09f*width, tree.crownBase+here.y*height, .88f*radial.y*r},normal};
    };
    const SurfaceVertex bottom{{0,tree.crownBase,0},{0,-1,0}};
    const SurfaceVertex leader{{.09f*width,tree.height,0},{0,1,0}};
    for (int i=0; i<sides; ++i) {
        addSmoothTriangle(crown,bottom,crownVertex(i,0),crownVertex(i+1,0));
        for (std::size_t level=0; level+1<profile.size(); ++level)
            section(crown,crownVertex(i,level),crownVertex(i,level+1),
                    crownVertex(i+1,level+1),crownVertex(i+1,level));
        addSmoothTriangle(crown,crownVertex(i,profile.size()-1),leader,crownVertex(i+1,profile.size()-1));
    }
    drawMesh(trunk, wood);
    const float tone = .5f+.5f*std::cos(glm::radians(tree.yaw));
    const auto leaf = glm::mix(glm::vec3{.12f,.30f,.15f},glm::vec3{.32f,.45f,.16f},tone);
    drawMesh(crown,leaf);
    if (tree.height < 5.5f) return;
<<<<<<< HEAD
    // Two offset secondary crowns break the silhouette and shade the lower branches.
    for (float side : {-1.f,1.f}) {
        Mesh cluster;
        const auto center = glm::vec3{side*.61f*width,tree.crownBase+(.41f+side*.095f)*height,.24f*width};
        const auto rim = [&](int i) -> SurfaceVertex {
            const auto direction = ovalPoint({1,1},(i%5)*glm::two_pi<float>()/5);
            const glm::vec3 normal{direction.x,0,direction.y};
            return {center+normal*(.62f*width),normal};
=======
    // Bound the additional crowns after yaw without moving the planted trunk.
    constexpr glm::vec2 branchOffset{.61f,.24f};
    constexpr float branchRadius = .62f;
    const auto room = glm::vec2{plot.width,plot.depth}*.5f-glm::abs(tree.position);
    const float reach = width*(glm::length(branchOffset)+branchRadius);
    const float branchWidth = width*glm::clamp((std::min(room.x,room.y)-.02f)/reach,0.f,1.f);
    for (float side : {-1.f,1.f}) {
        Mesh cluster;
        const auto center = glm::vec3{side*branchOffset.x*branchWidth,
                                     tree.crownBase+(.41f+side*.095f)*height,
                                     branchOffset.y*branchWidth};
        const auto rim = [&](int i) -> SurfaceVertex {
            const auto direction = ovalPoint({1,1},(i%5)*glm::two_pi<float>()/5);
            const glm::vec3 normal{direction.x,0,direction.y};
            return {center+normal*(branchRadius*branchWidth),normal};
>>>>>>> 38a16aa223148eb1a2d114c0b78f0de212133f0e
        };
        const SurfaceVertex high{center+glm::vec3{0,.39f*height,0},{0,1,0}};
        const SurfaceVertex low{center-glm::vec3{0,.29f*height,0},{0,-1,0}};
        for (int i=0;i<5;++i) {
            addSmoothTriangle(cluster,rim(i),high,rim(i+1));
            addSmoothTriangle(cluster,rim(i),rim(i+1),low);
        }
        drawMesh(cluster,leaf*(.98f+side*.09f));
    }

}

void drawBicycle(glm::vec3 paint) {
    if (showingNormals()) return;
    constexpr float radius = .31f;
    constexpr float wheelbase = 1.08f;
    constexpr int sides = 10;
    const glm::vec3 rear{0,radius,-wheelbase*.5f}, front{0,radius,wheelbase*.5f};
    constexpr glm::vec3 crank{0,.32f,-.09f}, seat{0,.79f,-.24f}, fork{0,.73f,.34f};
    glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT | GL_LINE_BIT);
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glColor3f(.11f,.13f,.16f);
    glLineWidth(2.f);
    for (const auto hub : {rear,front}) {
        glBegin(GL_LINE_LOOP);
        for (int i = 0; i < sides; ++i) {
            const auto rim = ovalPoint(glm::vec2{radius},glm::two_pi<float>()*i/sides);
            glVertex3f(hub.x,hub.y-rim.x,hub.z+rim.y);
        }
        glEnd();
    }
    glColor3fv(&paint.x);
    glBegin(GL_LINES);
    for (const auto p : {rear,seat, seat,fork, fork,crank, crank,seat, rear,crank, fork,front})
        glVertex3fv(&p.x);
    glEnd();
    glColor3f(.49f,.54f,.58f);
    glLineWidth(1.f);
    glBegin(GL_LINES);
    for (const auto hub : {rear,front}) {
        for (int i = 0; i < sides; i += 2) {
            const auto rim = ovalPoint(glm::vec2{radius},glm::two_pi<float>()*i/sides);
            glVertex3fv(&hub.x);
            glVertex3f(hub.x,hub.y-rim.x,hub.z+rim.y);
        }
    }
    glVertex3fv(&fork.x);
    glVertex3f(0,.91f,.37f);
    glVertex3f(-.23f,.91f,.42f);
    glVertex3f(.23f,.91f,.42f);
    glVertex3f(0,.91f,.37f);
    glVertex3f(0,.91f,.42f);
    glVertex3f(0,seat.y-.03f,seat.z);
    glVertex3f(0,seat.y+.08f,seat.z-.03f);
    glEnd();
    glColor3f(.12f,.14f,.16f);
    glLineWidth(3.f);
    glBegin(GL_LINES);
    glVertex3f(0,seat.y+.08f,seat.z-.16f);
    glVertex3f(0,seat.y+.08f,seat.z+.04f);
    glEnd();
    glPopAttrib();
}

void drawLamp() {
    drawBox({0,0.11f,0}, {0.42f,0.22f,0.42f}, palette::steel);
    {
        const ScopedMaterial finish{polished};
        drawBox({0,1.49f,0}, {0.13f,2.65f,0.13f}, palette::steel);
    }
    drawBox({0,2.86f,0.22f}, {0.26f,0.14f,0.58f}, palette::steel);

}

void drawBollard() {
    drawBox({0,0.07f,0}, {0.30f,0.14f,0.30f}, palette::steel);
    constexpr int sides = 10;
    constexpr float base = 0.14f;
    constexpr float shoulder = 0.72f;
    constexpr float top = 0.815f;
    Mesh shaft, cap;
    const auto vertex = [](glm::vec2 radial, float y, float radius) -> SurfaceVertex {
        return {{radial.x * radius, y, radial.y * radius}, {radial.x, 0, radial.y}};
    };
    for (int i = 0; i < sides; ++i) {
        const auto a = ovalPoint({1, 1}, i * glm::two_pi<float>() / sides);
        const auto b = i + 1 == sides ? glm::vec2{1, 0} :
                       ovalPoint({1, 1}, (i + 1) * glm::two_pi<float>() / sides);
        const auto wall = [&](Mesh& mesh, float bottom, float upper, float r0, float r1) {
            auto loA = vertex(a, bottom, r0), loB = vertex(b, bottom, r0);
            auto hiA = vertex(a, upper, r1), hiB = vertex(b, upper, r1);
            const float slope = (r0 - r1) / (upper - bottom);
            hiA.normal = loA.normal = glm::normalize(glm::vec3{a.x, slope, a.y});
            hiB.normal = loB.normal = glm::normalize(glm::vec3{b.x, slope, b.y});
            addSmoothTriangle(mesh, loA, hiA, hiB);
            addSmoothTriangle(mesh, loA, hiB, loB);
        };
        wall(shaft, base, shoulder, 0.085f, 0.085f);
        wall(cap, shoulder, top, 0.085f, 0.095f);
        addTriangle(cap, {0, top, 0}, vertex(b, top, 0.095f).position, vertex(a, top, 0.095f).position);
    }
    drawMesh(shaft, {0.48f, 0.51f, 0.53f});
    const ScopedMaterial finish{polished};
    drawMesh(cap, palette::facadeRed);
}

template<class Draw>
void drawObjects(const std::vector<LandscapeObject>& objects, const Draw& draw) {
    for (const auto& object : objects) {
        const ScopedMatrix matrix;
        glTranslatef(object.position.x, object.ground, object.position.y);
        glRotatef(object.yaw, 0.0f, 1.0f, 0.0f);
        glScalef(object.scale, object.scale, object.scale);
        draw();
    }
}

}  // namespace

StadiumGrounds makeGrounds(const StadiumLayout& layout, citylab::Context& ctx) {
    StadiumGrounds grounds;
    const float scale = layout.outerSize.x / 112.0f;
    const auto apron = layout.paths[1];
    grounds.plazaApron = {{19*scale,39.05f*scale},{86*scale,1.5f*scale}};
    plantGardens(grounds,layout);
    for (const auto& tree : grounds.trees) {
        const auto p = tree.position;
        const float r = tree.trunkDiameter*.5f;
        ctx.addCollider({p.x-r,0,p.y-r},{p.x+r,tree.crownBase,p.y+r});
    }
    for (const auto& bin : grounds.bins) {
        const auto p = bin.position;
        const float r = .24f*scale;
        ctx.addCollider({p.x-r,0,p.y-r},{p.x+r,bin.ground+.85f*scale,p.y+r});
    }
    for (const float x : {-23.f,-8.f,17.f,36.f,46.f,61.f}) {
        grounds.lamps.push_back({glm::vec2{x,38.8f} * scale, 180.0f, (x < 0 ? 1.0f : 0.88f) * scale,.09f});
    }
    for (const float z : {-18.0f,-3.0f,13.0f,27.0f}) {
        grounds.lamps.push_back({glm::vec2{45.8f,z} * scale, -90.0f, 0.92f * scale});
    }
    for (const float x : {-21.f,21.f,32.f,49.f}) {
        grounds.benches.push_back({glm::vec2{x,39.05f} * scale, 180.0f, scale,.09f});
    }
    const glm::vec2 benchPosition{-22.9f*scale,40.2f*scale};
    const float promenadeEdge = apron.center.y + apron.size.y*.5f;
    const float bayEnd = benchPosition.y + 1.20f*scale;
    grounds.entranceBenchBay = {{benchPosition.x,(promenadeEdge+bayEnd)*.5f},
                                 {2.7f*scale,bayEnd-promenadeEdge}};
    constexpr float benchPavingHeight = .121f;
    grounds.benches.push_back({benchPosition,180.0f,scale,benchPavingHeight});
    for (float x : {18.f,31.f}) {
        grounds.benches.push_back({{x*scale,29.f*scale},x < 19 ? 90.f : -90.f,scale,.12f});
    }
    for (const auto& bench : grounds.benches) {
        const auto axis = glm::abs(ovalPoint({1,1},glm::radians(bench.yaw)));
        const auto half = (axis*.90f + glm::vec2{axis.y,axis.x}*.27f)*scale;
        const auto p = bench.position;
        ctx.addCollider({p.x-half.x,0,p.y-half.y},{p.x+half.x,1,p.y+half.y});
    }
    for (float x : {21.0f, 24.5f, 28.0f}) {
        grounds.bollards.push_back({glm::vec2{x, 33.65f} * scale, 0.0f, scale, .12f});
    }
    const auto monument = layout.monument.center;
    const auto half = layout.monument.size * 0.48f;
    ctx.addCollider({monument.x - half.x, 0.0f, monument.y - half.y},
                    {monument.x + half.x, 3.0f, monument.y + half.y});
    buildFootball(grounds.whiteBallPanels, grounds.blackBallPanels);
    return grounds;
}

void drawLandscapeGround(const StadiumLayout& layout, const StadiumGrounds& grounds, GLuint pavingTexture, GLuint lawnTexture, GLuint concrete) {
    const float halfWidth = layout.plot.width*.5f, halfDepth = layout.plot.depth*.5f;
    const float splitX = -halfWidth*.38f, splitZ = halfDepth*.30f;
    StripMesh grass{StripTopology::Quads};
    const auto groundPatch = [&](float left, float right, float back, float front, float step) {
        addGrid(grass, {left,.010f,front}, {right-left,0,0}, {0,0,back-front}, step);
    };
<<<<<<< HEAD
    groundPatch(-halfWidth, halfWidth, -halfDepth, splitZ, 18.f);
    groundPatch(-halfWidth, splitX, splitZ, halfDepth, 15.f);
    groundPatch(splitX, halfWidth, splitZ, halfDepth, 8.f);
    mapGroundUv(grass, 4.0f);
=======
    groundPatch(-halfWidth, halfWidth, -halfDepth, splitZ, 9.5f);
    groundPatch(-halfWidth, splitX, splitZ, halfDepth, 9.5f);
    groundPatch(splitX, halfWidth, splitZ, halfDepth, 5.75f);
    for (auto& vertex : grass.vertices)
        vertex.uv = {vertex.position.x/4.f,-vertex.position.z/4.f};
>>>>>>> 38a16aa223148eb1a2d114c0b78f0de212133f0e
    drawTexturedMesh(grass, palette::ground, lawnTexture);
    const auto& beds = grounds.planting;
    drawTexturedMesh(beds.hedge,foliage,lawnTexture,{.60f,.86f,.67f});
    drawTexturedMesh(beds.walk,palette::paving,pavingTexture,{.89f,.89f,.87f});
    drawTexturedMesh(beds.edging,palette::concrete,concrete,{.76f,.73f,.68f});
    drawTexturedMesh(beds.meadow,lawn,lawnTexture,{1.09f,1.16f,.98f});
    drawTexturedMesh(beds.mulch,wood,lawnTexture,{.89f,.44f,.42f});
    for (std::size_t i = 0; i < layout.paths.size(); ++i) {
        const auto& path = layout.paths[i];
        const auto height = .12f + .0006f * static_cast<float>(i);
        const float spacing = i == 4 ? 1.45f : i == 0 || i == 1 || i == 2 || i == 5 ? 2.5f : 200.0f;
        drawTiledGround(path, height, palette::paving, pavingTexture, 2.0f, spacing);
    }
    drawTiledGround(layout.playerRoute, .12f, palette::concrete, concrete, 3.f, 200.f);
    const float scale = layout.outerSize.x/112.0f;
    const auto plaza = [&](float x,float z,float w,float d,float y,glm::vec3 color) {
        const float spacing = (z > 28.0f && z < 30.0f) ? 1.5f : z == 33.5f ? 2.4f : 200.0f;
        drawTiledGround({glm::vec2{x,z}*scale,glm::vec2{w,d}*scale},std::min(y,.109f),color,pavingTexture,2.0f,spacing);
    };
    // Continuous ring serves all four spectator portals.
    Mesh loop;
    const auto edge = [&](int i,float offset) {
        const auto p = ovalPoint(layout.outerSize*.5f+glm::vec2{offset*scale},
                                 glm::two_pi<float>()*i/80);
        return layout.stadiumCenter + glm::vec3{p.x,.106f,p.y};
    };
    for (int i=0;i<80;++i) {
        const auto p = edge(i,2.05f);
        const auto lamp = entranceLampPosition(layout);
        const float distance = glm::length(glm::vec2{p.x-lamp.x,p.z-lamp.z});
        if (distance < 22.0f) {
            addQuad(loop,edge(i,-.3f),edge(i+1,-.3f),edge(i+1,2.05f),edge(i,2.05f));
            addQuad(loop,edge(i,2.05f),edge(i+1,2.05f),edge(i+1,4.45f),edge(i,4.45f));
        } else {
            addQuad(loop,edge(i,-.3f),edge(i+1,-.3f),edge(i+1,4.45f),edge(i,4.45f));
        }
    }
    mapGroundUv(loop, 2.0f);
    drawTexturedMesh(loop,palette::paving,pavingTexture);
    plaza(-21.5f,36.15f,3,4.3f,.112f,palette::paving);
    // Fill the wedge between the curved concourse and the straight promenade.
    Mesh forecourt;
    const auto ground = [scale](float u,float v) {
        return glm::vec3{glm::mix(-4.f,17.f,u)*scale,.109f,glm::mix(34.f,glm::mix(32.f,26.f,u),v)*scale};
    };
    constexpr int columns = 9, rows = 4;
    for (int i=0;i<columns;++i) for (int j=0;j<rows;++j) {
        const float u=float(i)/columns, v=float(j)/rows;
        const float nextU=float(i+1)/columns, nextV=float(j+1)/rows;
        addQuad(forecourt,ground(u,v),ground(nextU,v),ground(nextU,nextV),ground(u,nextV));
    }
    mapGroundUv(forecourt, 2.0f);
    drawTexturedMesh(forecourt,palette::paving,pavingTexture);
    plaza(40.5f,-5,1,3.8f,.114f,palette::paving);
    plaza(24.5f,29,15,10,.12f,palette::paving);
    plaza(36.5f,28.5f,9,11,.112f,palette::paving);
    plaza(56.1f,2,22.2f,3.6f,.113f,palette::paving);
    plaza(69,19,3.6f,37.6f,.114f,palette::paving);
    plaza(64.1f,35.9f,6.2f,3.8f,.116f,palette::paving);
    plaza(59.1f,33.5f,16.2f,1,.115f,palette::paving);
    plaza(56,-12.25f,22,3.5f,.108f,palette::paving);
    drawPad(grounds.plazaApron, 0.09f, {0.53f,0.51f,0.48f});
    drawPaving(grounds.entranceBenchBay, .121f, {.68f,.70f,.71f});
    const auto bikeCourt = layout.fanShop.center + glm::vec2{-4.8f, 11.05f} * scale;
    drawPaving({bikeCourt, glm::vec2{6.5f, 1.45f} * scale}, .12f, palette::paving);
}

<<<<<<< HEAD
void drawLandscape(const StadiumLayout& layout, const StadiumGrounds& grounds, GLuint timber, GLuint stone) {
    const auto& beds = grounds.planting;
    drawMesh(beds.shrubs,{.27f,.43f,.17f});
    drawMesh(beds.sedges,{.44f,.56f,.22f});
    drawMesh(beds.red,{.81f,.065f,.105f});
    drawMesh(beds.white,ivory);
    for (const auto& tree : grounds.trees) drawTree(tree);
    drawObjects(grounds.bins,drawPlazaBin);
    drawObjects(grounds.pathLights,[] {
        drawBox({0,.29f,0},{.16f,.58f,.16f},palette::steel);
    });
=======
void drawLandscape(const StadiumLayout& layout, const StadiumGrounds& grounds, GLuint wood, GLuint stone) {
    for (const auto& tree : grounds.trees) {
        for (const auto& path : layout.paths) {
            const auto d = glm::abs(tree.position-path.center);
            const float margin = .46f;
            if (d.x+margin < path.size.x*.5f && d.y+margin < path.size.y*.5f) {
                const ScopedMatrix treePit;
                glTranslatef(tree.position.x,.127f,tree.position.y);
                glColor3f(.32f,.26f,.20f);
                citylab::shapes::disk(margin,12);
                break;
            }
        }
        drawTree(tree, layout.plot);
    }
>>>>>>> 38a16aa223148eb1a2d114c0b78f0de212133f0e
    const float scale = layout.outerSize.x / 112.0f;
    // Low clipped planting frames the two courts without narrowing the walk.
    for (float x : {18.f,31.f}) {
        for (float z : {25.6f,32.4f}) {
            if (x < 20 && z < 29) continue;  // Keep the curved approach open.
            drawBox({x*scale,.255f,z*scale},{1.4f*scale,.27f,2.4f*scale},palette::steel);
            drawBox({x*scale,.55f,z*scale},{1.27f*scale,.32f,2.27f*scale},foliage);
        }
    }
    drawObjects(grounds.lamps, drawLamp);
    drawObjects(grounds.benches, [&] { drawPlazaBench(timber); });
    drawObjects(grounds.bollards, drawBollard);
    const auto bikeCourt = layout.fanShop.center + glm::vec2{-4.8f, 11.05f} * scale;
    for (float x : {-2.25f,-.75f,.75f,2.25f}) {
        const ScopedMatrix hoop;
        glTranslatef(bikeCourt.x+x*scale,.12f,bikeCourt.y);
        for (float z : {-.31f,.31f}) drawBox({0,.31f,z},{.06f,.62f,.06f},plazaPalette::metal);
        drawBox({0,.62f,0},{.065f,.07f,.67f},plazaPalette::metal);
        if (x == -2.25f || x == .75f) {
            glTranslatef(.16f,0,0);
            glScalef(scale,scale,scale);
            glRotatef(12.f,0,0,1);
            drawBicycle(x < 0 ? glm::vec3{.85f,.085f,.11f} : glm::vec3{.07f,.48f,.67f});
        }
    }
    for (float run : {.18f,.43f,.68f,.90f}) {
        const auto gatePath = layout.paths[0];
        const auto p = gatePath.center + glm::vec2{gatePath.size.x*.5f-.32f, (run-.5f)*gatePath.size.y};
        drawBox({p.x,.28f,p.y},{.11f,.37f,.11f},palette::steel);
    }
    for (int i=0;i<3;++i) {
        const auto p = layout.monument.center + ovalPoint(glm::vec2{layout.monument.size.x*.36f},
                                                         i*glm::two_pi<float>()/3);
        drawBox({p.x,.51f,p.y},{.22f,.083f,.20f},palette::steel);
    }
    drawMonument(layout, grounds, stone);
}

void drawLampPool(glm::vec3 center, float radius, float night) {
    if (night <= 0 || showingNormals()) return;
    constexpr int slices = 10;
    glPushAttrib(GL_ENABLE_BIT | GL_COLOR_BUFFER_BIT | GL_CURRENT_BIT | GL_DEPTH_BUFFER_BIT | GL_LIGHTING_BIT);
    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    glShadeModel(GL_SMOOTH);
    glBegin(GL_TRIANGLE_FAN);
    glColor4f(.98f,.66f,.34f,.18f*night);
    glVertex3fv(&center.x);
    glColor4f(.98f,.66f,.34f,0);
    for (int i = 0; i <= slices; ++i) {
        const auto p = ovalPoint(glm::vec2{radius},-i*glm::two_pi<float>()/slices);
        glVertex3f(center.x+p.x,center.y,center.z+p.y);
    }
    glEnd();
    glPopAttrib();
}

void drawLandscapeLights(const StadiumLayout& layout, const StadiumGrounds& grounds, float night) {
    const float scale = layout.outerSize.x/112.0f;
    for (const auto& lamp : grounds.lamps) {
        const float yaw = glm::radians(lamp.yaw);
        const auto p = lamp.position + .36f*lamp.scale*glm::vec2{std::sin(yaw),std::cos(yaw)};
        // The promenade apron and the shop-side walkway have different surface heights.
        const float paving = lamp.ground >= .09f ? .09f : .109f;
        drawLampPool({p.x,paving+.004f,p.y},2.6f*scale,night);
    }
    for (const auto& lamp : grounds.pathLights)
        drawLampPool({lamp.position.x,.113f,lamp.position.y},1.55f*scale,night);
    {
        const ScopedMaterial diffuser{emissive,glm::vec3{.89f,.58f,.27f}*night};
        drawObjects(grounds.pathLights,[] { drawBox({0,.635f,0},{.145f,.11f,.145f},ivory); });
    }
    const ScopedMaterial glow{emissive, glm::vec3{.48f, .32f, .16f} * night};
    drawObjects(grounds.lamps, [] { drawBox({0,2.76f,.36f}, {.20f,.07f,.26f}, ivory); });
    for (float run : {.18f,.43f,.68f,.90f}) {
        const auto gatePath = layout.paths[0];
        const auto p = gatePath.center + glm::vec2{gatePath.size.x*.5f-.32f, (run-.5f)*gatePath.size.y};
        drawBox({p.x,.51f,p.y},{.105f,.12f,.105f},ivory);
    }
    const ScopedMatrix monument;
    glTranslatef(layout.monument.center.x, 2.289f, layout.monument.center.y);
    const float radius = layout.monument.size.x * .15f;
    Mesh collar;
    for (int i=0; i<16; ++i) {
        const auto point = [&](int index, float r, float y) {
            const auto p = ovalPoint(glm::vec2{r}, (index%16)*glm::two_pi<float>()/16);
            return glm::vec3{p.x,y,p.y};
        };
        addQuad(collar,point(i,radius,0),point(i,radius-.035f,.065f),
                       point(i+1,radius-.035f,.065f),point(i+1,radius,0));
    }
    drawMesh(collar,{.42f,.32f,.22f});
    for (int i=0;i<3;++i) {
        const auto p = ovalPoint(glm::vec2{layout.monument.size.x*.36f},i*glm::two_pi<float>()/3);
        drawBox({p.x,-1.74f,p.y},{.18f,.034f,.16f},ivory);
    }
}

}  // namespace team12
