#include "Geometry.h"
#include "Mechanisms.h"
#include "Inspection.h"
#include "Backwash.h"

namespace team27 {
namespace {
constexpr Vec tower{-14,0,32}, hall{0,0,-36}, station{19,0,32};
constexpr float tankX=20, tankZ=7, filterX=22, filterZ=-24;
constexpr float rimRadius=11.8f, bridgeAngle=27;
constexpr int railCount=38;
constexpr float sides[] = {-1,1};

void waterTower() {
    drum(steel,{},4,0.5f);
    drum(concrete,{0,0.5f,0},2,12);
    for (int i=0; i<8; ++i) {
        beginAt({});
        glRotatef(45*i,0,1,0);
        box(graphite,{0,6,2},{0.45f,11.8f,0.55f});
        glPopMatrix();
    }
    vessel(graphite,{{0,11},{2.5f,11},{5.8f,14},{6,15},{6,19},{5,20},{0,20.6f}});
    drum(marineBlue,{0,15,0},6.04f,3.8f,36);
    drum(safetyOrange,{0,14.7f,0},6.08f,0.32f,36);
    drum(steel,{0,20.5f,0},0.8f,0.6f);
    beginAt({0,15.4f,6});
    glScalef(1,1,0.32f);
    vessel(enamel,{{0,0},{0.66f,0.2f},{1,0.9f},{0.9f,1.5f},{0,3}});
    glPopMatrix();
}

void railPost() {
    box(steel,{0,0.5f,0},{0.1f,1,0.1f});
    box(safetyOrange,{0,1,0},{0.15f,0.12f,1.95f});
}

void clarifier() {
    drum(concrete,{},12,1.15f,48);
    drum(marineBlue,{0,0.85f,0},12.03f,0.18f,48);
    drum(water,{0,1.15f,0},11.6f,0.03f,48);
    beginAt({0,1.2f,0});
    paint(zinc);
    shapes::torus(rimRadius,0.22f,48,8);
    for (int i=0; i<railCount; ++i) {
        beginAt({});
        glRotatef(i*360.0f/railCount,0,1,0);
        glTranslatef(rimRadius,0,0);
        railPost();
        glPopMatrix();
    }
    glPopMatrix();
}

void bridge() {
    // Cantilever from the central drive, clear of the fixed rim and rail.
    box(steel,{0,0.3f,0},{22.6f,0.32f,1.45f});
    for (float side : sides) {
        box(safetyOrange,{0,1.45f,side*0.68f},{22.6f,0.09f,0.09f});
        for (int i=-6; i<=6; ++i)
            box(zinc,{1.86f*i,0.93f,side*0.68f},{0.08f,1,0.08f});
    }
    drum(zinc,{},1.55f,1.9f);
    drum(marineBlue,{0,1.9f,0},1.7f,0.3f);
    drum(safetyOrange,{0,2.2f,0},0.66f,0.6f);
}

void joint() {
    beginAt({0,0,-0.41f});
    glRotatef(90,1,0,0);
    drum(steel,{},0.35f,0.82f,16);
    drum(safetyOrange,{0,0.82f,0},0.22f,0.04f,16);
    drum(safetyOrange,{0,-0.04f,0},0.22f,0.04f,16);
    glPopMatrix();
}

void samplingArm(const Mechanisms& m) {
    // Inherit the bridge yaw. Reach out perpendicular to the walkway.
    beginAt({0,3,0});
    glRotatef(90,0,1,0);
    glRotatef(m.shoulder,0,0,1);
    joint();
    box(safetyOrange,{1.6f,0,0},{3.2f,0.42f,0.52f});
    box(enamel,{1.6f,0,0},{1.6f,0.16f,0.54f});
    glTranslatef(3.2f,0,0);
    glRotatef(m.elbow,0,0,1);
    joint();
    box(zinc,{1.595f,0,0},{3.19f,0.23f,0.24f});
    glTranslatef(3.19f,0,0);
    glRotatef(-90,0,0,1);
    drum(marineBlue,{},0.26f,0.32f,16);
    drum(safetyOrange,{0,0.32f,0},0.27f,0.08f,16);
    glPopMatrix();
}

void filterBeds() {
    box(concrete,{0,0.5f,0},{18,1,32});
    for (int i=-2; i<=2; ++i) {
        beginAt({0,1,i*6.2f});
        box(i<0 ? deepWater : water,{0,0.03f,0},{17,0.06f,5.6f});
        for (float side : sides) {
            box(zinc,{0,0.16f,side*2.9f},{18,0.32f,0.2f});
            drum(marineBlue,{side*8.6f,0,0},0.38f,1,12);
        }
        beginAt({-8.6f,1,0});
        glRotatef(-90,0,0,1);
        drum(steel,{},0.23f,17.2f,12);
        for (int j=0; j<9; ++j)
            drum(safetyOrange,{0,0.5f+2*j,0},0.31f,0.14f,10);
        glPopMatrix();
        glPopMatrix();
    }
}

void windowBay() {
    box(steel,{},{2.8f,2.35f,0.2f});
    box(glass,{0,0,0.12f},{2.57f,2.1f,0.1f});
    box(zinc,{0,0,0.2f},{0.09f,2.1f,0.08f});
    box(zinc,{0,1.2f,0.25f},{2.9f,0.12f,0.7f});
}

void controlHall() {
    constexpr float storey=3.9f;
    for (int floor=0; floor<2; ++floor) {
        beginAt({0,floor*storey,0});
        box(graphite,{0,storey/2,0},{21,storey,16});
        box(steel,{0,3.8f,0},{21.6f,0.2f,16.6f});
        for (int i=-3; i<=3; ++i) {
            if (floor==0 && i==0) continue;
            beginAt({i*3.0f,1.95f,8});
            windowBay();
            glPopMatrix();
        }
        for (float side : sides) {
            for (int i=-2; i<=2; ++i) {
                beginAt({side*10.5f,1.95f,i*3.0f});
                glRotatef(side*90,0,1,0);
                windowBay();
                glPopMatrix();
            }
        }
        glPopMatrix();
    }
    box(marineBlue,{0,1.2f,8.1f},{2.6f,2.4f,0.2f});
    box(steel,{0,1.2f,8.24f},{0.1f,2.4f,0.1f});
    // Shear the canopy down towards the street, keeping its wall edge fixed.
    constexpr GLfloat slope[16] = {
        1, 0, 0, 0,
        0, 1, 0, 0,
        0, -0.15f, 1, 0,
        0, 0, 0, 1
    };
    beginAt({0,3,8});
    glMultMatrixf(slope);
    box(safetyOrange,{0,0,1},{4,0.2f,2});
    glPopMatrix();
    for (int i=-1; i<=1; ++i) {
        box(concrete,{i*6.5f,8.5f,0},{5,1.4f,9});
        for (float z : {-2.2f,2.2f})
            drum(steel,{i*6.5f,9.2f,z},1.9f,0.3f);
    }
}

// Centre of the dial in each pump's local frame. The face looks towards +z.
constexpr Vec gaugeCenter{0,3.05f,-0.23f};

void pressureGauge() {
    beginAt(gaugeCenter);
    beginAt({0,0,-0.72f});
    glRotatef(90,1,0,0);
    drum(steel,{},0.92f,0.64f,24);
    drum(zinc,{0,0.64f,0},0.95f,0.06f,24);
    drum(enamel,{0,0.70f,0},0.84f,0.02f,24);
    glPopMatrix();
    for (int i=-4; i<=4; ++i) {
        glPushMatrix();
        glRotatef(20.f*i,0,0,1);
        box(i==-4 ? safetyOrange : steel,{0,0.69f,0.012f},
            {0.055f,i%2==0 ? 0.19f : 0.11f,0.02f});
        glPopMatrix();
    }
    box(marineBlue,{0,-0.43f,0.015f},{0.6f,0.09f,0.02f});
    glPopMatrix();
}

void pumpStation() {
    box(concrete,{0,0.25f,0},{21,0.5f,10});
    for (int i=-2; i<=2; ++i) {
        beginAt({4.f*i,0.5f,0});
        drum(marineBlue,{0,0,-2},1.45f,4);
        drum(zinc,{0,3.6f,-2},1.49f,0.28f);
        drum(steel,{0,4,-2},0.8f,0.6f);
        pressureGauge();
        box(graphite,{0,0.6f,2},{2.4f,1.2f,2.4f});
        glPopMatrix();
    }
}

void pumps(const Mechanisms& m) {
    beginAt(station);
    for (int i=-2; i<=2; ++i) {
        beginAt({4.f*i,0.5f,0});
        beginAt(gaugeCenter);
        glRotatef(m.needleAngle[i+2],0,0,1);
        box(safetyOrange,{0,0.24f,0.05f},{0.09f,0.84f,0.04f});
        glRotatef(90,1,0,0);
        drum(steel,{},0.13f,0.1f,12);
        glPopMatrix();
        float lidAngle=i==0 ? m.middle.angle : m.automatic;
        // Rear hinge p=(0,1.2,1) in the pump frame.
        glPushMatrix();
        glTranslatef(0,1.2f,1);    // T(p)
        glRotatef(lidAngle,1,0,0);      // R
        glTranslatef(0,-1.2f,-1);  // T(-p)
        glTranslatef(0,1.2f,2);
        lid();
        glPopMatrix();
        glPopMatrix();
    }
    glPopMatrix();
}

void tree() {
    drum({0.36f,0.26f,0.2f},{},0.22f,2,8);
    paint({0.075f,0.195f,0.145f});
    beginAt({0,1.3f,0});
    shapes::cone(1.7f,3.8f,9);
    glTranslatef(0,1.45f,0);
    paint({0.145f,0.30f,0.205f});
    shapes::cone(1.28f,3.3f,9);
    glPopMatrix();
}

// Each fork starts at its parent tip. Alternate fork planes to fill the crown.
void branch(int depth, float length) {
    float width = length * 0.14f;
    box({0.36f,0.26f,0.2f},{0,length/2,0},{width,length,width});
    beginAt({0,length,0});
    if (depth == 0) {
        paint({0.16f,0.31f,0.175f});
        shapes::sphere(1.05f,6,4);
    } else {
        for (float side : sides) {
            glPushMatrix();
            glRotatef(90,0,1,0);
            glRotatef(side*32,0,0,1);
            branch(depth-1,length*0.72f);
            glPopMatrix();
        }
    }
    glPopMatrix();
}

void lamp() {
    drum(steel,{},0.14f,3.4f,8);
    // Only the lens glows. Restore the default emission before drawing the cap.
    constexpr GLfloat warm[] = {0.86f, 0.60f, 0.30f, 1};
    constexpr GLfloat off[] = {0, 0, 0, 1};
    glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, warm);
    drum({0.35f,0.31f,0.22f},{0,3.4f,0},0.34f,0.48f,8);
    glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, off);
    drum(steel,{0,3.88f,0},0.44f,0.12f,8);
}

void grounds(const PlotInfo& plot) {
    constexpr Vec pad{0.29f,0.31f,0.32f};
    constexpr Vec road{0.18f,0.20f,0.22f};
    float edge=plot.width/2, gate=plot.depth/2;
    paint({0.205f,0.295f,0.18f});
    shapes::plane(plot.width,plot.depth);
    box(road,{0,0,0},{10,0.06f,plot.depth});
    for (float z : {-43.f,-6.f,22.f,39.f})
        box(road,{0,0,z},{plot.width-8,0.04f,4});
    for (float side : sides) {
        box(concrete,{side*4.6f,0.04f,0},{0.6f,0.04f,plot.depth});
        box(safetyOrange,{side*4,0.04f,0},{0.25f,0.03f,plot.depth});
        for (float z : {tankZ,31.f,filterZ})
            box(road,{side*8.5f,0,z},{7,0.04f,3});
        box(pad,{side*tankX,0,tankZ},{26,0.03f,26});
        box(pad,{side*filterX,0,filterZ},{21,0.03f,34});
        box(pad,{side*19,0,31},{25,0.03f,12});
        for (int i=0; i<10; ++i) {
            beginAt({side*(edge-3),0,gate-5-i*10});
            float scale=0.85f+0.15f*(i%3);
            glScalef(scale,scale,scale);
            tree();
            glPopMatrix();
        }
        for (int i=0; i<6; ++i) {
            beginAt({side*4.6f,0,35.f-11*i});
            lamp();
            glPopMatrix();
        }
        for (int i=0; i<4; ++i) {
            beginAt({side*(10+7.f*i),0,gate-5});
            branch(2,2.1f);
            glPopMatrix();
        }
    }
}

void scenery(const PlotInfo& plot) {
    grounds(plot);
    beginAt(tower);
    waterTower();
    glPopMatrix();
    beginAt(station);
    pumpStation();
    glPopMatrix();
    beginAt(hall);
    controlHall();
    glPopMatrix();
    for (float side : sides) {
        beginAt({side*tankX,0,tankZ});
        clarifier();
        glPopMatrix();
        // The feed line crosses above the service path with 3 m clearance.
        for (float z : {-10.f,-5.85f}) {
            drum(marineBlue,{side*tankX,0.55f,z},0.42f,2.95f);
            drum(safetyOrange,{side*tankX,2.6f,z},0.54f,0.18f);
        }
        beginAt({side*tankX,3.5f,-10.4f});
        glRotatef(90,1,0,0);
        drum(marineBlue,{},0.43f,4.95f);
        glPopMatrix();
        beginAt({side*tankX,0.6f,-6.25f});
        glRotatef(90,1,0,0);
        drum(marineBlue,{},0.4f,1.7f);
        glPopMatrix();
        beginAt({side*filterX,0,filterZ});
        filterBeds();
        glPopMatrix();
    }
}
}  // namespace

class MyZone : public Zone {
public:
    void init(Context& ctx) override {
        cycle_.load(ctx.assetPath("assets/covers.txt"));
        reset();
        scenery_ = glGenLists(1);
        glNewList(scenery_,GL_COMPILE);
        scenery(ctx.plot());
        glEndList();

        auto block = [&](Vec base, float x, float height, float z) {
            ctx.addCollider(base-Vec{x,0,z},base+Vec{x,height,z});
        };
        block(hall,10.5f,7.8f,8);
        block(tower,3,12,3);
        block(station,10.5f,5,5);
        for (float side : sides) {
            block({side*filterX,0,filterZ},9,2,16);
            // Three rectangles approximate a circular footprint.
            Vec center{side*tankX,0,tankZ};
            block(center,12,2,5);
            block(center,9,2,9);
            block(center,5,2,12);
        }
    }
    void reset() override {
        machines_=Mechanisms{};
        machines_.update(0,0,cycle_);
        patrol_.guides=false;
        patrol_.update(0);
        spray_.reset();
    }
    void onKey(int key) override {
        if (key=='l') machines_.middle.reverse();
        if (key=='b') patrol_.guides=!patrol_.guides;
    }
    void update(const Frame& frame) override {
        machines_.update(frame.time,frame.dt,cycle_);
        patrol_.update(frame.time);
        spray_.update(frame.dt);
    }
    void draw(const Context&) const override {
        glCallList(scenery_);
        pumps(machines_);
        patrol_.draw();
        beginAt({filterX,0,filterZ+12.4f});
        spray_.draw();
        glPopMatrix();
        for (float side : sides) {
            beginAt({side*tankX,1.2f,tankZ});
            glRotatef(side*(bridgeAngle+machines_.sweep),0,1,0);
            bridge();
            if (side<0) samplingArm(machines_);
            glPopMatrix();
        }
    }
private:
    CoverCycle cycle_;
    Mechanisms machines_;
    Patrol patrol_;
    Backwash spray_;
    GLuint scenery_=0;
};
}  // namespace team27

CITYLAB_REGISTER_ZONE(team27::MyZone);
