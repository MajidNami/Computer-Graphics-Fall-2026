#include <array>
#include <cmath>
#include <initializer_list>

#include "Shadows.h"
#include <citylab/CityLab.h>

namespace team19 {
namespace {

using citylab::Context;
using citylab::PlotInfo;
namespace shapes = citylab::shapes;
using glm::vec3;

constexpr vec3 kIvory{0.92f, 0.92f, 0.84f};
constexpr vec3 kWhite{0.99f, 0.98f, 0.91f};
constexpr vec3 kNavy{0.11f, 0.20f, 0.29f};
constexpr vec3 kGlass{0.25f, 0.58f, 0.69f};
constexpr vec3 kTeal{0.08f, 0.47f, 0.48f};
constexpr vec3 kCoral{0.78f, 0.20f, 0.18f};
constexpr vec3 kGold{0.96f, 0.69f, 0.26f};
constexpr vec3 kGrass{0.36f, 0.52f, 0.31f};
constexpr vec3 kGarden{0.41f, 0.57f, 0.37f};
constexpr vec3 kHedge{0.22f, 0.41f, 0.28f};
constexpr vec3 kPavers{0.76f, 0.75f, 0.67f};
constexpr vec3 kRamp{0.48f, 0.47f, 0.43f};
constexpr vec3 kAsphalt{0.30f, 0.34f, 0.36f};
constexpr vec3 kWood{0.57f, 0.34f, 0.20f};
constexpr vec3 kSteel{0.52f,0.59f,0.62f};
constexpr vec3 kWardPanel{0.14f,0.34f,0.43f};
constexpr glm::vec4 kPaneFoot{0.09f,0.45f,0.61f,0.47f};
constexpr glm::vec4 kPaneTop{0.58f,0.91f,1,0.24f};
constexpr vec3 kPoolWater{0.10f,0.43f,0.57f};
constexpr vec3 kRipple{0.36f,0.70f,0.76f};
constexpr vec3 kSpray{0.20f,0.78f,1.0f};
constexpr vec3 kPromenade{0.66f,0.68f,0.65f};
constexpr vec3 kPathGlow{0.25f,0.69f,0.8f};

// A view lasts for one draw call. It reads simulation state and owns only
// the temporary debug line list, never the animation clocks or GL resources.
struct Scene {
    const citylab::Frame& frame;
    const Motion& motion_;
    const Options& options;
    const Textures& textures;
    const Grid& basin;
    const std::array<Grid,2>& roofs;
    const std::array<Structure,3>& structures_;
    float width_,depth_,gateWidth_,dark;
    NormalLines debug;

    void render() {
        nightLights(motion_.van,dark,options);
        State state(GL_LIGHTING_BIT | GL_TEXTURE_BIT | GL_CURRENT_BIT | GL_ENABLE_BIT);
        drawGround();
        shadows::ground(structures_,motion_.van,frame.sunDirection,dark);
        drawGardens();
        drawBuildings();
        lobbyPosts();
        drawForecourt();
        medevac(motion_);
        // The reference is valid at local noon only, independently of cast().
        if (options.marks && std::abs(frame.timeOfDay-12)<0.02f)
            marker({19.2f,0.055f,-8.524f},0.22f);
        glassPass();
    }

    void tiled(float x,float z,float w,float d,float level,vec3 tint,Tile tile,
               float metres,int nx,int nz) {
        State state(GL_TEXTURE_BIT | GL_ENABLE_BIT);
        textures.bind(tile,options.mipmaps);
        color(tint);
        glNormal3f(0,1,0);
        for (int j=0;j<nz;++j) {
            glBegin(GL_QUAD_STRIP);
            for (int i=0;i<=nx;++i) {
                for (int k : {0,1}) {
                    float px=w*(float(i)/nx-0.5f), pz=d*(float(j+k)/nz-0.5f);
                    glTexCoord2f((x+px)/metres,(z+pz)/metres);
                    glVertex3f(x+px,level,z+pz);
                }
            }
            glEnd();
        }
    }

    void lightBox(vec3 center,vec3 size,vec3 tint,vec3 glow) {
        material(kSatin,dark*glow);
        box(center,size,tint);
        material(kMatte);
    }

    // A small illuminated wayfinding alphabet, drawn in one plane.
    void sign(const char* label, float y, float z, float pixel) {
        auto glyph=[](char letter)->std::array<int,7> {
            switch(letter) {
                case 'A': return {14,17,17,31,17,17,17};
                case 'C': return {15,16,16,16,16,16,15};
                case 'E': return {31,16,16,30,16,16,31};
                case 'G': return {15,16,16,23,17,17,15};
                case 'H': return {17,17,17,31,17,17,17};
                case 'I': return {31,4,4,4,4,4,31};
                case 'L': return {16,16,16,16,16,16,31};
                case 'M': return {17,27,21,21,17,17,17};
                case 'N': return {17,25,25,21,19,19,17};
                case 'O': return {14,17,17,17,17,17,14};
                case 'P': return {30,17,17,30,16,16,16};
                case 'R': return {30,17,17,30,20,18,17};
                case 'S': return {15,16,16,14,1,1,30};
                case 'T': return {31,4,4,4,4,4,4};
                case 'Y': return {17,17,10,4,4,4,4};
                default: return {};
            }
        };
        float x0=-(3.f*std::char_traits<char>::length(label)-0.5f)*pixel;
        material(kMatte,dark*kWhite);
        color(kWhite);
        normal({0,0,1});
        glBegin(GL_QUADS);
        for (;*label;++label,x0+=6*pixel) {
            auto rows=glyph(*label);
            for (int r=0;r<7;++r) for (int c=0;c<5;++c) if (rows[r]&(16>>c)) {
                float x=x0+c*pixel,h=y+(2.5f-r)*pixel;
                glVertex3f(x,h,z); glVertex3f(x+pixel,h,z);
                glVertex3f(x+pixel,h+pixel,z); glVertex3f(x,h+pixel,z);
            }
        }
        glEnd();
        material(kMatte);
    }

    void canopy(float front) {
        glPushMatrix();
        glTranslatef(0,0,front);
        {
            State scope(GL_TEXTURE_BIT | GL_ENABLE_BIT);
            textures.bind(Tile::Roof,options.mipmaps);
            material(kSatin);
            color(kTeal);
            for (const Grid& patch : roofs) patch.draw(options.flat,debug);
            material(kMatte);
        }
        // A continuous luminous front fascia follows the sampled lip.
        for (const auto& patch : roofs) {
            material(kSatin,dark*kIce*0.87f);
            color(kWhite);
            glBegin(GL_QUAD_STRIP);
            for (int i=0;i<=patch.cols;++i) {
                vec3 p=patch.samples[patch.rows*(patch.cols+1)+i].p;
                normal({0,0,1});
                vertex(p); vertex(p-vec3{0,0.17f,0});
            }
            glEnd();
            material(kMatte);
        }
        if (options.marks) marker({-3,3.71875f,2.5f},0.12f);
        glPopMatrix();
    }

    void marker(vec3 p,float radius) {
        State state(GL_ENABLE_BIT | GL_CURRENT_BIT);
        glDisable(GL_LIGHTING);
        glPushMatrix();
        glTranslatef(p.x,p.y,p.z);
        color({1,0.045f,0.44f});
        shapes::sphere(radius,10,6);
        glPopMatrix();
    }

    void lobbyPosts() {
        for (float side : {-1.f,1.f}) {
            glPushMatrix();
            glTranslatef(side*2.7f,0,-7);
            prism({0,0.18f,0},{0.6f,0.36f,0.6f},kPavers);
            material(kSatin);
            rod({0,0.36f,0},0.22f,0.53f,kTeal);
            material(kChrome);
            rod({0,0.89f,0},0.245f,0.13f,kIvory);
            glTranslatef(0,1.08f,0);
            color(kSteel);
            shapes::sphere(0.23f,14,9);
            material(kMatte);
            glPopMatrix();
        }
    }

    // Transparent panes are coplanar within each facade and have opaque
    // backing behind them. The freestanding windbreaks are sorted by eye.
    void glassPass() {
        State scope(GL_ENABLE_BIT | GL_DEPTH_BUFFER_BIT | GL_COLOR_BUFFER_BIT |
                    GL_LIGHTING_BIT | GL_CURRENT_BIT);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE);
        material(kChrome,0.06f*dark*kIce);
        auto pane=[](float x,float y,float z,float w,float h) {
            normal({0,0,1});
            glBegin(GL_QUADS);
            glColor4fv(&kPaneFoot.x);
            glVertex3f(x-w,y-h,z); glVertex3f(x+w,y-h,z);
            glColor4fv(&kPaneTop.x);
            glVertex3f(x+w,y+h,z); glVertex3f(x-w,y+h,z);
            glEnd();
        };
        for (const Structure& b : structures_) {
            glPushMatrix();
            glTranslatef(b.x,0,b.z+b.depth/2);
            auto glass=[&](float x,float y) {
                for (float dx : {-0.64f,0.64f}) pane(x+dx,y,0.31f,0.58f,0.82f);
            };
            if (b.height>10) {
                for (int j=-4;j<=4;++j) {
                    for (float h : {1.97f,5.7f,9.34f})
                        if (h>2 || std::abs(j)>1) glass(3.75f*j,h);
                }
            } else {
                for (float x : {-7.1f,-4.1f,4.1f,7.1f}) glass(x,2.08f);
            }
            glPopMatrix();
        }
        const float farSide=frame.cameraPosition.x>0 ? -1.f : 1.f;
        for (float side : {farSide,-farSide}) {
            glPushMatrix();
            glTranslatef(side*4.1f,1.56f,-12.1f);
            glRotatef(90*side,0,1,0);
            pane(0,0,0,1.18f,1.45f);
            glPopMatrix();
        }
    }

    void color(vec3 value) {
        glColor3f(value.x, value.y, value.z);
    }

    void box(vec3 center, vec3 size, vec3 tint) {
        glPushMatrix();
        glTranslatef(center.x, center.y, center.z);
        glScalef(size.x, size.y, size.z);
        color(tint);
        shapes::box(1.0f, 1.0f, 1.0f);
        glPopMatrix();
    }

    void paving(float x, float z, float width, float depth, float elevation, vec3 tint) {
        glPushMatrix();
        glTranslatef(x, elevation, z);
        color(tint);
        shapes::plane(width, depth);
        glPopMatrix();
    }

    void rod(vec3 base, float radius, float height, vec3 tint) {
        glPushMatrix();
        glTranslatef(base.x, base.y, base.z);
        color(tint);
        shapes::cylinder(radius, height, 10);
        glPopMatrix();
    }

    void face(std::initializer_list<vec3> vertices) {
        const vec3* v = vertices.begin();
        const vec3 n = glm::normalize(glm::cross(v[1] - v[0], v[2] - v[0]));
        glNormal3f(n.x, n.y, n.z);
        const float lineLength=vertices.size()==3 && glm::length(v[1]-v[0])<0.24f ? 0.045f : 0.18f;
        for (const vec3& point : vertices) {
            vertex(point);
            debug.add(point,n,lineLength);
        }
    }

    // An eight-sided solid with two caps. The caps are triangulated.
    void chamferedPrism(vec3 size) {
        constexpr std::array<glm::vec2, 8> rim{{
            {-0.5f, -0.3f}, {-0.3f, -0.5f}, {0.3f, -0.5f}, {0.5f, -0.3f},
            {0.5f, 0.3f}, {0.3f, 0.5f}, {-0.3f, 0.5f}, {-0.5f, 0.3f},
        }};
        const auto at = [&rim,size](size_t index, float y) {
            return size * vec3{rim[index].x, y, rim[index].y};
        };
        glBegin(GL_QUADS);
        for (size_t i = 0; i < rim.size(); ++i) {
            const size_t next = (i + 1) % rim.size();
            face({at(i, -0.5f), at(i, 0.5f), at(next, 0.5f), at(next, -0.5f)});
        }
        glEnd();
        // One normal per rim vertex on each coplanar cap.
        for (float side : {-1.f,1.f}) {
            const vec3 n{0,side,0};
            normal(n);
            glBegin(GL_TRIANGLE_FAN);
            for (size_t i=0;i<rim.size();++i) {
                vec3 p=at(side<0 ? i : rim.size()-1-i,0.5f*side);
                vertex(p);
                debug.add(p,n,0.18f);
            }
            glEnd();
        }
    }

    // Closed wedge, rising from the plaza (+z) toward the entrance (-z).
    void rampMesh(float width) {
        const vec3 backLeft{-0.5f*width, 0, -1.75f};
        const vec3 backRight{0.5f*width, 0, -1.75f};
        const vec3 frontLeft{-0.5f*width, 0, 1.75f};
        const vec3 frontRight{0.5f*width, 0, 1.75f};
        const vec3 highLeft{-0.5f*width, 0.30f, -1.75f};
        const vec3 highRight{0.5f*width, 0.30f, -1.75f};
        glBegin(GL_QUADS);
        face({backLeft, backRight, frontRight, frontLeft});
        face({backLeft, highLeft, highRight, backRight});
        face({highLeft, frontLeft, frontRight, highRight});
        glEnd();
        glBegin(GL_TRIANGLES);
        face({backLeft, frontLeft, highLeft});
        face({backRight, highRight, frontRight});
        glEnd();
    }

    void prism(vec3 position, vec3 size, vec3 tint) {
        glPushMatrix();
        glTranslatef(position.x, position.y, position.z);
        color(tint);
        chamferedPrism(size);
        debug.flush();
        glPopMatrix();
    }

    void windowModule(int pattern=0) {
        box({0, 0, 0}, {2.65f, 1.90f, 0.14f}, kNavy);
        for (float dx : {-0.64f,0.64f}) {
            const vec3 lamp=pattern%3==0 ? kIce : kWarm;
            const float strength=(pattern%4==0 ? 0.14f : 0.78f);
            // Only the front of the recessed panel can be seen.
            material(kSatin,dark*strength*lamp);
            color(kWardPanel);
            normal({0,0,1});
            glBegin(GL_QUADS);
            glVertex3f(dx-0.575f,-0.82f,0.115f);
            glVertex3f(dx+0.575f,-0.82f,0.115f);
            glVertex3f(dx+0.575f,0.82f,0.115f);
            glVertex3f(dx-0.575f,0.82f,0.115f);
            glEnd();
            material(kMatte);
            color(kNavy);
            glBegin(GL_QUADS);
            glVertex3f(dx-0.575f,0.505f,0.135f);
            glVertex3f(dx+0.575f,0.505f,0.135f);
            glVertex3f(dx+0.575f,0.615f,0.135f);
            glVertex3f(dx-0.575f,0.615f,0.135f);
            glEnd();
        }
        box({0, -1.0f, 0.12f}, {2.85f, 0.11f, 0.37f}, kWhite);
    }

    void planterModule() {
        prism({0, 0.23f, 0}, {3.4f, 0.46f, 1.50f}, kIvory);
        prism({0, 0.51f, 0}, {3.05f, 0.27f, 1.22f}, kHedge);
        for (float x : {-1.03f, 0.0f, 1.03f}) {
            box({x,0.67f,0},{0.10f,0.18f,0.10f},kHedge);
            box({x, 0.77f, 0}, {0.25f, 0.15f, 0.24f}, x == 0 ? kCoral : kGold);
        }
    }

    void lampModule() {
        prism({0, 0.13f, 0}, {0.55f, 0.26f, 0.55f}, kNavy);
        rod({0, 0.22f, 0}, 0.09f, 3.4f, kNavy);
        box({0.36f, 3.55f, 0}, {0.8f, 0.12f, 0.12f}, kNavy);
        lightBox({0.77f,3.51f,0},{0.49f,0.18f,0.25f},kIvory,kWarm);
        box({0.77f, 3.62f, 0}, {0.56f, 0.07f, 0.31f}, kNavy);
    }

    void bench() {
        for (float x : {-0.86f, 0.86f}) {
            box({x, 0.24f, 0}, {0.14f, 0.48f, 0.55f}, kNavy);
            box({x, 0.66f, -0.28f}, {0.12f, 0.54f, 0.12f}, kNavy);
        }
        for (float z : {-0.18f, 0.0f, 0.18f}) {
            box({0, 0.51f, z}, {2.24f, 0.09f, 0.15f}, kWood);
        }
        for (float y : {0.72f, 0.87f}) box({0, y, -0.30f}, {2.24f, 0.11f, 0.07f}, kWood);
    }

    void tree() {
        rod({0, 0, 0}, 0.20f, 2.65f, kWood);
        for (const vec3 center : {vec3{-0.57f, 2.92f, 0}, {0.56f, 3.17f, 0.34f}, {0, 4.02f, -0.28f}}) {
            glPushMatrix();
            glTranslatef(center.x, center.y, center.z);
            glScalef(1.10f, 1.32f, 1.0f);
            color(center.y > 4 ? kGarden : kHedge);
            shapes::sphere(1.02f, 7, 4);
            glPopMatrix();
        }
    }

    struct Instance {
        float x, z, yaw, scale;
    };

    using DrawModel = void (Scene::*)();

    void instance(Instance pose, DrawModel model) {
        glPushMatrix();
        glTranslatef(pose.x, 0, pose.z);
        glRotatef(pose.yaw, 0, 1, 0);
        glScalef(pose.scale, pose.scale, pose.scale);
        (this->*model)();
        glPopMatrix();
    }

    void medicalCross(float x, float y, float z, float size, vec3 tint) {
        material(kSatin,dark*tint);
        box({x, y, z}, {size, size * 0.32f, 0.10f}, tint);
        box({x, y, z + 0.025f}, {size * 0.32f, size, 0.10f}, tint);
        material(kMatte);
    }

    void fixedDoorLeaf() {
        constexpr vec3 pivot{-0.62f, 0, 0};
        glPushMatrix();
        glTranslatef(pivot.x, pivot.y, pivot.z);  // T(p): hinge on the left jamb
        glRotatef(-32.0f, 0, 1, 0);              // R
        glTranslatef(-pivot.x, -pivot.y, -pivot.z);  // T(-p)
        box({0, 0, 0}, {1.24f, 2.16f, 0.12f}, kNavy);
        box({0, 0.08f, 0.077f}, {1.04f, 1.79f, 0.08f}, kGlass);
        box({0.47f, -0.03f, 0.18f}, {0.08f, 0.29f, 0.13f}, kIvory);
        glPopMatrix();
    }

    void ramp(float x, float z, float width) {
        glPushMatrix();
        glTranslatef(x, 0.028f, z);
        color(kRamp);
        rampMesh(width);
        debug.flush();
        glPopMatrix();
    }

    void shell(const Structure& building) {
        const float front = building.depth / 2;
        {
            State scope(GL_TEXTURE_BIT | GL_ENABLE_BIT);
            textures.bind(Tile::Wall,options.mipmaps);
            glPushMatrix();
            glTranslatef(0,building.height/2,0);
            color(kIvory);
            shapes::box(building.width,building.height,building.depth,0.5f);
            glPopMatrix();
        }
        box({0, 0.20f, 0}, {building.width + 0.22f, 0.36f, building.depth + 0.20f}, kNavy);
        box({0, building.height, 0}, {building.width + 0.48f, 0.35f, building.depth + 0.48f}, building.accent);
        box({0, building.height - 0.69f, front + 0.06f}, {building.width, 0.58f, 0.17f}, kWhite);
        for (float side : {-1.0f, 1.0f}) {
            box({side * (building.width / 2 - 0.70f), building.height / 2, front + 0.12f},
                {0.86f, building.height - 0.5f, 0.45f}, building.accent);
        }
    }

    void entrance(const Structure& building, bool hinged, float opening) {
        const float front = building.depth / 2;
        const float width = hinged ? 5.7f : 8.8f;
        box({0, 1.48f, front + 0.12f}, {width - 1.0f, 2.70f, 0.34f}, kNavy);
        if (hinged) {
            box({0.71f, 1.42f, front + 0.33f}, {1.27f, 2.13f, 0.13f}, kGlass);
            glPushMatrix();
            glTranslatef(-0.66f, 1.42f, front + 0.40f);
            fixedDoorLeaf();
            glPopMatrix();
        } else {
            for (float side : {-1.0f,1.0f}) {
                const float x = side*(0.71f + opening);
                box({x, 1.45f, front+0.38f}, {1.41f, 2.26f, 0.12f}, kIvory);
                box({x, 1.49f, front+0.46f}, {1.27f, 2.04f, 0.06f}, kGlass);
                box({x, 1.25f, front+0.50f}, {1.32f, 0.10f, 0.04f}, building.accent);
            }
        }
        if (building.height>10) {
            canopy(front);
            lightBox({0,4,front+3.7f},{2.5f,0.15f,0.32f},kIvory,kWarm);
            for (float side : {-1.f,1.f})
                box({0.97f*side,4.14f,front+3.7f},{0.06f,0.18f,0.06f},kNavy);
        } else {
            box({0,2.99f,front+1.57f},{width,0.32f,3.30f},building.accent);
            lightBox({0,2.94f,front+3.25f},{width,0.15f,0.16f},kWhite,kIce);
        }
        for (float side : {-1.0f, 1.0f}) {
            const float h=building.height>10 ? 3.25f : 2.96f;
            if (building.height>10)
                box({side*4.1f,3.27f,front+2.83f},{0.08f,0.065f,0.12f},kNavy);
            box({side*(width/2-0.30f),h/2,front+2.83f},{0.29f,h,0.40f},kNavy);
        }
        ramp(0, front + 1.75f, 3.40f);
    }

    void hospitalFloor(float z, float y, bool lower) {
        glPushMatrix();
        glTranslatef(0, y, z);
        for (int bay = -4; bay <= 4; ++bay) {
            if (lower && bay >= -1 && bay <= 1) continue;
            glPushMatrix();
            glTranslatef(static_cast<float>(bay) * 3.75f, 0, 0);
            windowModule(bay+4+int(y));
            glPopMatrix();
        }
        glPopMatrix();
    }

    void mainHospital(const Structure& building, float opening) {
        const float front = building.depth / 2;
        shell(building);
        box({0, 3.88f, front + 0.15f}, {building.width - 1.5f, 0.38f, 0.48f}, kTeal);
        hospitalFloor(front + 0.14f, 1.97f, true);
        hospitalFloor(front + 0.14f, 5.70f, false);
        hospitalFloor(front + 0.14f, 9.34f, false);
        entrance(building, false, opening);
        for (float side : {-1.0f, 1.0f}) {
            for (float z : {-8.0f, -3.0f, 2.0f, 7.0f}) {
                glPushMatrix();
                glTranslatef(side * (building.width / 2 + 0.10f), 6.22f, z);
                glRotatef(90.0f * side, 0, 1, 0);
                windowModule(int(z)+10);
                glPopMatrix();
            }
        }
        box({0,building.height+1.04f,front-0.2f},{14,1.90f,0.38f},kNavy);
        sign("HOSPITAL",building.height+1.04f,front+0.03f,0.195f);
        for (float side : {-1.f,1.f})
            medicalCross(5.8f*side,building.height+1.04f,front+0.05f,1.21f,kIce);
        box({-6.2f, building.height + 0.91f, -4.3f}, {7.0f, 1.8f, 4.4f}, kNavy);
        box({-6.2f, building.height + 1.92f, -4.3f}, {7.4f, 0.27f, 4.8f}, kTeal);
        for (float x : {6.2f, 8.6f, 11.0f}) {
            box({x, building.height + 0.56f, -3}, {1.8f, 1.12f, 2.4f}, kGlass);
        }
    }

    void annex(const Structure& building, bool emergency, float opening) {
        const float front = building.depth / 2;
        shell(building);
        entrance(building, !emergency, opening);
        for (float x : {-7.1f, -4.1f, 4.1f, 7.1f}) {
            glPushMatrix();
            glTranslatef(x, 2.08f, front + 0.13f);
            windowModule(int(x)+8);
            glPopMatrix();
        }
        box({0, 4.02f, front + 0.19f}, {8.25f, 0.89f, 0.31f}, building.accent);
        sign(emergency ? "EMERGENCY" : "CLINIC",4.02f,front+0.39f,0.096f);
        for (float side : {-1.f,1.f}) medicalCross(3.47f*side,4.02f,front+0.40f,0.56f,kWhite);
        box({3.5f, building.height + 0.48f, -2.2f}, {6.3f, 0.92f, 3.8f}, kNavy);
        if (emergency) {
            glPushMatrix();
            glTranslatef(0, 3.27f, front + 2.02f);
            glRotatef(8.0f, 1, 0, 0);
            box({0, 0, 0}, {9.85f, 0.16f, 3.20f}, kCoral);
            glPopMatrix();
        }
    }

    void raisedBarrier(float angle) {
        box({-1.36f, 0.78f, 0}, {0.45f, 1.55f, 0.54f}, kGold);
        box({-0.02f, 0.18f, 1.32f}, {3.1f, 0.27f, 0.29f}, kNavy);
        constexpr vec3 pivot{-1.30f, 1.4f, 0};
        glPushMatrix();
        glTranslatef(pivot.x, pivot.y, pivot.z);  // T(p): mounting pin
        glRotatef(angle, 0, 0, 1);               // Rz about the left pin
        glTranslatef(-pivot.x, -pivot.y, -pivot.z);  // T(-p)
        box({0.10f, 1.4f, 0}, {2.80f, 0.14f, 0.17f}, kWhite);
        for (float x : {-0.89f, -0.28f, 0.33f, 0.94f}) {
            box({x, 1.40f, 0.091f}, {0.29f, 0.14f, 0.035f}, kCoral);
        }
        glPopMatrix();
    }

    void ambulance(float wheel) {
        material(kChrome);
        box({0, 0.83f, 0}, {2.46f, 0.73f, 5.25f}, kNavy);
        box({0, 1.81f, -0.60f}, {2.50f, 2.10f, 4.32f}, kWhite);
        box({0, 1.35f, 2.08f}, {2.44f, 1.34f, 1.61f}, kWhite);
        box({0, 2.14f, 1.62f}, {2.22f, 0.65f, 0.12f}, kGlass);
        for (float side : {-1.0f, 1.0f}) {
            // The headlamp and tyres finish each side in the matte state.
            material(kChrome);
            box({side * 1.26f, 1.43f, -0.35f}, {0.06f, 0.24f, 4.35f}, kCoral);
            box({side * 1.26f, 2.13f, 1.01f}, {0.06f, 0.69f, 0.94f}, kGlass);
            box({side * 1.26f, 2.10f, -1.20f}, {0.06f, 0.93f, 0.31f}, kCoral);
            box({side * 1.26f, 2.10f, -1.20f}, {0.07f, 0.31f, 0.93f}, kCoral);
            lightBox({side*0.77f,1.32f,2.91f},{0.48f,0.32f,0.08f},kGold,kWhite);
            for (float z : {-1.76f, 1.90f}) {
                glPushMatrix();
                glTranslatef(side * 1.29f, 0.47f, z);
                glRotatef(wheel, 1, 0, 0);
                glRotatef(-90.0f * side, 0, 0, 1);
                color(kNavy);
                shapes::cylinder(Motion::kRadius, 0.22f, 12);
                rod({0,0.22f,0},0.25f,0.04f,kPavers);
                box({0,0.27f,0},{0.40f,0.03f,0.065f},kNavy);
                glPopMatrix();
            }
        }
        lightBox({0,2.91f,0.82f},{1.62f,0.22f,0.32f},kCoral,kCoral);
        medicalCross(0, 1.92f, -2.82f, 0.77f, kCoral);
    }

    // Modes 1 and 2 are temporary report builds; the normal scene uses mode 0.
    static constexpr int kReportMode = 0;
    static constexpr vec3 kBadgeOffset{0.88f, 4.30f, 0.46f};
    static constexpr vec3 kBadgeScale{0.46f, 0.90f, 1.30f};
    static constexpr float kBadgeYaw = 90.0f;
    // T(offset) Ry(90) S applied to the prism vertex (0.5, 0.5, 0.3).
    static constexpr vec3 kMeasuredCorner{1.27f, 4.75f, 0.23f};

    void badge() {
        glPushMatrix();
        if (kReportMode == 2) glRotatef(kBadgeYaw, 0, 1, 0);
        glTranslatef(kBadgeOffset.x, kBadgeOffset.y, kBadgeOffset.z);
        if (kReportMode != 2) glRotatef(kBadgeYaw, 0, 1, 0);
        color(kGold);
        chamferedPrism(kBadgeScale);
        debug.flush();
        glPopMatrix();
        if (kReportMode != 0) {
            glPushMatrix();
            glTranslatef(kMeasuredCorner.x, kMeasuredCorner.y, kMeasuredCorner.z);
            color({1.0f, 0.16f, 0.77f});
            shapes::sphere(0.12f, 12, 8);
            glPopMatrix();
        }
    }

    void beacon() {
        prism({0, 0.15f, 0}, {3.8f, 0.30f, 2.55f}, kPavers);
        prism({0, 0.46f, 0}, {2.95f, 0.39f, 1.90f}, kNavy);
        prism({0, 2.82f, 0}, {1.15f, 4.52f, 0.77f}, kTeal);
        box({0, 3.54f, 0.425f}, {1.63f, 2.48f, 0.21f}, kNavy);
        medicalCross(0, 3.72f, 0.59f, 1.40f, kWhite);
        lightBox({0,4.95f,0},{1.30f,0.19f,0.91f},kWhite,kIce);
        badge();
    }

    void place(const Pose& pose) {
        glTranslatef(pose.position.x, pose.position.y, pose.position.z);
        glRotatef(pose.yaw,0,1,0);
        glRotatef(pose.pitch,1,0,0);
    }

    void rotor(float radius, float width, int blades, float angle) {
        glPushMatrix();
        glRotatef(angle,0,1,0);
        rod({0,-width*0.5f,0},width,width,kGold);
        for (int i = 0; i < blades; ++i) {
            glRotatef(360.0f/blades,0,1,0);
            box({radius*0.47f,0,0},{radius*0.94f,width*0.32f,width},kNavy);
            box({radius*0.97f,0,0},{radius*0.06f,width*0.32f,width},kGold);
        }
        glPopMatrix();
    }

    void medevac(const Motion& motion) {
        glPushMatrix();
        place(motion.helicopter);
        prism({0,0,0},{2.5f,2.1f,5.1f},kWhite);
        prism({0,-0.70f,0.12f},{2.56f,0.58f,5.28f},kCoral);
        prism({0,0.25f,1.56f},{2.55f,1.18f,2.48f},kNavy);
        box({0,0.25f,2.81f},{0.10f,1.19f,0.08f},kWhite);
        prism({0,1.18f,-0.48f},{1.6f,0.48f,2.55f},kCoral);
        for (float side : {-1.0f,1.0f}) {
            box({1.26f*side,0.24f,-0.63f},{0.06f,1.06f,0.34f},kCoral);
            box({1.26f*side,0.24f,-0.63f},{0.07f,0.34f,1.06f},kCoral);
            for (float z : {-1.2f,1.2f})
                box({0.91f*side,-1.23f,z},{0.13f,0.55f,0.16f},kNavy);
            box({0.91f*side,-1.5f,0},{0.16f,0.15f,4.35f},kNavy);
        }
        glPushMatrix();
        glTranslatef(0,1.4f,0);
        rod({0,0,0},0.12f,0.52f,kNavy);
        glTranslatef(0,0.52f,0);
        rotor(5.2f,0.26f,3,motion.rotor);
        glPopMatrix();

        glTranslatef(0,0.15f,-2.36f);
        prism({0,0,-2.1f},{0.5f,0.54f,4.6f},kCoral);
        box({0,0.40f,-4.04f},{0.22f,1.84f,0.78f},kWhite);
        box({0,1.23f,-4.04f},{0.26f,0.24f,0.80f},kCoral);
        box({0,0.04f,-2.52f},{2.28f,0.11f,0.56f},kNavy);
        glTranslatef(0.39f,0.55f,-4.04f);
        glRotatef(-90,0,0,1);
        rod({0,-0.32f,0},0.10f,0.32f,kNavy);
        rotor(0.93f,0.14f,4,motion.tail);
        glPopMatrix();
    }

    // The pan yoke carries a horizontal axle. The camera pitches at that axle,
    // so rotating the mast also rotates the pitch axis and the lens.
    void securityCamera(const Motion& motion) {
        glPushMatrix();
        glTranslatef(-6.3f,0,38);
        prism({0,0.19f,0},{0.88f,0.38f,0.88f},kNavy);
        rod({0,0.24f,0},0.14f,3.8f,kTeal);
        rod({0,3.83f,0},0.26f,0.20f,kGold);

        glTranslatef(0,4.03f,0);
        glRotatef(motion.pan,0,1,0);
        box({0,0.10f,0},{1.08f,0.2f,0.62f},kNavy);
        for (float side : {-1.0f,1.0f}) {
            box({side*0.46f,0.60f,0},{0.16f,1.08f,0.27f},kTeal);
            box({side*0.46f,1.02f,0},{0.25f,0.19f,0.19f},kGold);
        }
        glTranslatef(0,1.02f,0);
        glRotatef(motion.tilt,1,0,0);
        box({0,0,0.08f},{0.70f,0.56f,1.18f},kWhite);
        box({0,0.30f,0.18f},{0.73f,0.09f,1.48f},kTeal);
        glTranslatef(0,0,0.67f);
        glRotatef(90,1,0,0);
        rod({0,0,0},0.24f,0.19f,kNavy);
        rod({0,0.19f,0},0.15f,0.02f,kGlass);
        glPopMatrix();
    }

    void signedLamp(Instance pose, float swing) {
        glPushMatrix();
        glTranslatef(pose.x,0,pose.z);
        glRotatef(pose.yaw,0,1,0);
        glScalef(pose.scale,pose.scale,pose.scale);
        lampModule();
        glTranslatef(0.77f,3.43f,0);
        glRotatef(-pose.yaw,0,1,0);
        glRotatef(swing,1,0,0);
        box({0,-0.24f,0},{0.065f,0.48f,0.065f},kGold);
        box({0,-0.84f,0},{0.92f,1.22f,0.09f},kTeal);
        medicalCross(0,-0.79f,0.04f,0.61f,kIvory);
        box({0,-1.36f,0},{0.93f,0.10f,0.11f},kGold);
        glPopMatrix();
    }

    void gardenFountain(const Fountain& fountain) {
        glPushMatrix();
        glTranslatef(8.7f,0,39.0f);
        {
            State scope(GL_TEXTURE_BIT | GL_ENABLE_BIT);
            textures.bind(Tile::Mosaic,options.mipmaps);
            material(kSatin);
            color(kWhite);
            basin.draw(options.flat,debug);
        }
        material(kChrome,dark*0.17f*kIce);
        rod({0,0.48f,0},2.66f,0.028f,kPoolWater);
        for (float radius : {0.91f,1.58f,2.38f}) {
            color(kRipple);
            glBegin(GL_QUAD_STRIP);
            glNormal3f(0,1,0);
            for (int j=0; j<=48; ++j) {
                const float a = -j*kPi/24;
                for (float r : {radius,radius+0.031f})
                    glVertex3f(r*std::cos(a),0.518f,r*std::sin(a));
            }
            glEnd();
        }
        material(kMatte);
        rod({0,0.5f,0},0.52f,0.27f,kNavy);
        rod({0,0.77f,0},0.27f,0.25f,kGold);
        material(kSatin,dark*0.38f*kIce);
        // Small octahedra in one batch keep the spray visible from all angles.
        glBegin(GL_TRIANGLES);
        for (const auto& drop : fountain.drops) {
            float age = drop.age/drop.life;
            const vec3 p = drop.position;
            const float r = 0.073f - 0.037f*age;
            color((1-age)*kSpray + age*kWhite);
            const vec3 x{r,0,0}, z{0,0,r}, y{0,1.8f*r,0};
            face({p+y,p+z,p+x}); face({p+y,p+x,p-z});
            face({p+y,p-z,p-x}); face({p+y,p-x,p+z});
            face({p-y,p+x,p+z}); face({p-y,p-z,p+x});
            face({p-y,p-x,p-z}); face({p-y,p+z,p-x});
        }
        glEnd();
        debug.flush();
        material(kMatte);
        glPopMatrix();
    }

    void routeMarker(vec3 p, float radius, vec3 tint) {
        glPushMatrix();
        glTranslatef(p.x,0.19f,p.z);
        color(tint);
        shapes::sphere(radius,6,4);
        glPopMatrix();
    }

    void roadGuides() {
        glPushAttrib(GL_ENABLE_BIT | GL_LINE_BIT | GL_CURRENT_BIT);
        glDisable(GL_LIGHTING);
        glLineWidth(3);
        for (const auto& curve : kRoad.segments) {
            color(kGold);
            glBegin(GL_LINE_STRIP);
            for (vec3 p : {curve.a,curve.b,curve.c,curve.d}) glVertex3f(p.x,0.16f,p.z);
            glEnd();
            color({0.12f,0.98f,1});
            glBegin(GL_LINE_STRIP);
            for (int j = 0; j <= 48; ++j) {
                const vec3 p = curve.point(float(j)/48);
                glVertex3f(p.x,0.19f,p.z);
            }
            glEnd();
            routeMarker(curve.a,0.22f,kWhite);
            routeMarker(curve.b,0.17f,kGold);
            routeMarker(curve.c,0.17f,kGold);
        }
        // Independent hand evaluation of segment 1 (zero-based) at u=0.5.
        routeMarker({-10.625f,0,21.125f},0.31f,{1,0.12f,0.62f});
        glPopAttrib();
    }

    void ambulanceLane() {
        tiled(-21,25,29.8f,16.3f,0.032f,kAsphalt,Tile::Road,3,40,22);
        // An inset garden and broken edge stripes follow the one-way drive.
        prism({-21,0.12f,25},{16.2f,0.19f,5.2f},kIvory);
        prism({-21,0.224f,25},{15.5f,0.08f,4.55f},kGarden);
        for (float x : {-26.0f,-21.0f,-16.0f}) {
            glPushMatrix();
            glTranslatef(x,0.26f,25);
            planterModule();
            glPopMatrix();
        }
        for (int i=0; i<32; ++i) {
            const Pose mark = kRoad.atDistance(kRoad.length()*i/32);
            glPushMatrix();
            place(mark);
            paving(2.18f,0,0.13f,1.12f,0.038f,kGold);
            glPopMatrix();
        }
    }

    void drawGround() {
        tiled(0,0,width_,depth_,0.009f,kGrass,Tile::Lawn,3,20,25);
        tiled(0,17.5f,gateWidth_*0.86f,65,0.022f,kPromenade,Tile::Paving,3.2f,6,40);
        for (float side : {-1.0f,1.0f}) {
            paving(side*3.94f,17.5f,0.25f,65,0.027f,kTeal);
            paving(side*3.69f,17.5f,0.085f,65,0.027f,kWhite);
        }
        tiled(0,19.6f,width_*0.922f,10.9f,0.023f,kPavers,Tile::Paving,3.2f,37,6);
        tiled(0,-7.9f,width_*0.46f,10.5f,0.024f,kPavers,Tile::Paving,3.2f,24,8);
        for (float side : {-1.0f, 1.0f}) {
            const float x = side * width_ * 0.315f;
            tiled(x,19.6f,18,10.5f,0.025f,kPavers,Tile::Paving,3.2f,12,8);
            paving(side * width_ * 0.176f, -depth_ * 0.169f, width_ * 0.044f,
                   depth_ * 0.28f, 0.018f, kPavers);
            tiled(side*width_*0.329f,34.3f,21.6f,15.4f,0.021f,kAsphalt,Tile::Road,3,12,8);
            paving(side * width_ * 0.315f, depth_ * 0.245f, width_ * 0.077f,
                   depth_ * 0.087f, 0.023f, kPavers);
            for (int i = -3; i <= 3; ++i) {
                paving(side * width_ * 0.329f + static_cast<float>(i) * width_ * 0.041f,
                       depth_ * 0.361f, 0.12f, depth_ * 0.103f, 0.024f, kIvory);
            }
            for (int stripe = 0; stripe < 6; ++stripe) {
                const float z = depth_ * 0.197f + static_cast<float>(stripe - 2) * 0.62f;
                paving(side * width_ * 0.197f, z, 3.1f, 0.27f, 0.028f, kWhite);
            }
        }
        // Inset ceramic wayfinding lights mark the accessible path.
        material(kMatte,dark*kPathGlow);
        for (int z=-6;z<50;z+=3) for (float side : {-1.f,1.f})
            paving(3.94f*side,float(z),0.14f,0.86f,0.034f,kPavers);
        material(kMatte);
        for (float t : {-0.09f, 0.033f, 0.12f, 0.28f, 0.40f}) {
            paving(0, depth_ * t, gateWidth_ * 0.83f, 0.13f, 0.030f, kIvory);
        }
        ambulanceLane();
    }

    void drawGardens() {
        for (float side : {-1.0f, 1.0f}) {
            for (float z : {-0.430f, -0.288f, -0.124f, 0.069f, 0.430f}) {
                const float x = side * width_ * 0.447f;
                paving(x, depth_ * z, 6.1f, 7.2f, 0.017f, kGarden);
                instance({x, depth_ * z, side * (28 + 180 * z), 0.91f + std::abs(z) * 0.30f}, &Scene::tree);
            }
            for (float z : {-0.397f, -0.325f, -0.228f, -0.159f, -0.044f}) {
                const float x = side * width_ * 0.328f;
                instance({x, depth_ * z, side * (15 + 130 * z), 0.92f + std::abs(z) * 0.42f}, &Scene::planterModule);
            }
            size_t sign = side < 0 ? 0 : 2;
            for (float z : {-0.10f, 0.024f, 0.142f, 0.293f, 0.445f}) {
                const Instance lamp{side * width_ * 0.079f, depth_ * z, side * 94 + 28 * z,
                                    0.94f + std::abs(z) * 0.30f};
                if (z > 0.25f) signedLamp(lamp, motion_.signs[sign++]);
                else instance(lamp, &Scene::lampModule);
            }
            for (float z : {-0.035f, 0.060f, side < 0 ? 0.362f : 0.304f}) {
                const float x = side * width_ * (z > 0.30f ? 0.172f : 0.141f);
                paving(x, depth_ * z, 6.45f, 6.0f, 0.019f, kGarden);
                instance({x + side * 1.2f, depth_ * z + 1.03f, side * 16.0f, 1.06f}, &Scene::tree);
                instance({x - side * 0.9f, depth_ * z - 1.05f, side * 90, 1.0f}, &Scene::bench);
                instance({x, depth_ * z + 2.64f, side * 9, 1.04f}, &Scene::planterModule);
            }
            for (int i = 0; i < 5; ++i) {
                const float x = side * width_ * (0.071f + 0.079f * static_cast<float>(i));
                instance({x, -depth_ * 0.464f, side * 90 + 13.0f * i, 0.78f + 0.07f * i}, &Scene::tree);
            }
        }
    }

    void drawBuildings() {
        for (size_t i = 0; i < structures_.size(); ++i) {
            const Structure& b = structures_[i];
            glPushMatrix();
            glTranslatef(b.x, 0, b.z);
            if (i == 0) mainHospital(b, motion_.entry);
            else annex(b, i == 1, motion_.emergency);
            glPopMatrix();
        }
    }

    void drawForecourt() {
        instance({width_ * 0.115f, depth_ * 0.325f, 0, 1}, &Scene::beacon);
        glPushMatrix();
        place(motion_.van);
        ambulance(motion_.wheel);
        glPopMatrix();
        glPushMatrix();
        glTranslatef(-29.68f,0,34.3f);
        raisedBarrier(motion_.barrier.angle);
        glPopMatrix();
        if (motion_.guides) roadGuides();
        securityCamera(motion_);
        gardenFountain(motion_.fountain);
        for (float side : {-1.0f, 1.0f}) {
            for (int i = 0; side > 0 && i < 4; ++i) {
                const float x = side * width_ * (0.258f + 0.055f * i);
                rod({x, 0.025f, depth_ * 0.262f}, 0.10f, 0.81f, kNavy);
                rod({x, 0.69f, depth_ * 0.262f}, 0.103f, 0.09f, kGold);
            }
            instance({side * width_ * 0.168f, depth_ * 0.421f, side * 28, 1.12f}, &Scene::planterModule);
            instance({side * width_ * 0.325f, depth_ * 0.444f, side * 10, 1.24f}, &Scene::planterModule);
        }
    }

};

class HospitalZone : public citylab::Zone {
public:
    void init(Context& ctx) override {
        const PlotInfo& plot = ctx.plot();
        width_ = plot.width;
        depth_ = plot.depth;
        gateWidth_ = plot.gateWidth;
        structures_ = {{
            {0, -depth_ * 0.262f, width_ * 0.48f, 11.1f, depth_ * 0.25f, kTeal},
            {-width_ * 0.315f, depth_ * 0.047f, width_ * 0.245f, 5.40f, depth_ * 0.17f, kCoral},
            {width_ * 0.315f, depth_ * 0.047f, width_ * 0.245f, 5.75f, depth_ * 0.17f, kTeal},
        }};
        for (const Structure& b : structures_) {
            ctx.addCollider({b.x - b.width / 2, 0, b.z - b.depth / 2},
                            {b.x + b.width / 2, b.height, b.z + b.depth / 2});
        }
        const float bx = width_ * 0.115f;
        const float bz = depth_ * 0.325f;
        ctx.addCollider({bx - 0.60f, 0, bz - 0.49f}, {bx + 0.60f, 5.04f, bz + 0.51f});
        ctx.addCollider({6.5f,0,36.8f},{10.9f,0.6f,41.2f});
        ctx.addCollider({-6.57f,0,37.73f},{-6.03f,4.0f,38.27f});
        if (!track_.load(ctx.assetPath("assets/entry.txt")))
            ctx.log("Check assets/entry.txt. The main doors will remain closed.");
        textures_.init(ctx);
        reset();
        ctx.log("Hospital campus ready on " + plot.id + " | B barrier | P route | N normals | F flat | M mipmaps | I ambient | K markers | L spot");
    }

    void reset() override {
        options_ = Options{};
        motion_ = Motion{};
        motion_.fountain.reset();
        motion_.advance(0,0,track_);
        toggleBarrier_ = toggleGuides_ = false;
    }

    void onKey(int key) override {
        options_.key(key);
        if (key == 'b') toggleBarrier_ = !toggleBarrier_;
        if (key == 'p') toggleGuides_ = !toggleGuides_;
    }

    void update(const citylab::Frame& frame) override {
        if (toggleBarrier_) motion_.barrier.reverse();
        if (toggleGuides_) motion_.guides = !motion_.guides;
        toggleBarrier_ = toggleGuides_ = false;
        motion_.advance(frame.time, frame.dt, track_);
    }

    void draw(const Context& ctx) const override {
        const auto& frame=ctx.frame();
        Scene scene{frame,motion_,options_,textures_,basin_,roofs_,structures_,
                    width_,depth_,gateWidth_,1-frame.daylight,{options_.normals,{}}};
        scene.render();
    }

private:
    Textures textures_;
    Options options_;
    const Grid basin_=basinMesh();
    const std::array<Grid,2> roofs_{{roofMesh(0),roofMesh(1)}};
    DoorTrack track_;
    Motion motion_;
    bool toggleBarrier_ = false, toggleGuides_ = false;
    float width_ = 0;
    float depth_ = 0;
    float gateWidth_ = 0;
    std::array<Structure, 3> structures_{};
};

}  // namespace
}  // namespace team19

CITYLAB_REGISTER_ZONE(team19::HospitalZone);
