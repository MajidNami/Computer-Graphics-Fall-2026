#include "Materials.h"
#include "AnimatedFacilities.h"
#include "Plaza.h"

#include <cmath>

#include <citylab/Shapes.h>

namespace team12 {
namespace {

constexpr float shutterOpenDegrees = 70.f;
constexpr double firstParkingStart = .55;
constexpr double scheduledPause = 8.0;

void drawShutter(const Footprint& office, float angle) {
    const ScopedMatrix booth;
    glTranslatef(office.center.x, 0.0f, office.center.y);
    glRotatef(ticketOfficeYaw, 0.0f, 1.0f, 0.0f);
    const float scale = office.size.x / ticketOfficeSize.x;
    glScalef(scale, scale, scale);
    const glm::vec3 p{-1.215f, 2.12f, 1.675f};  // Hinge in ticket office coordinates.
    drawBox(p, {1.99f, 0.085f, 0.10f}, palette::steel);
    {
        const ScopedMatrix shutter;
        glTranslatef(p.x, p.y, p.z);  // T(p)
        glRotatef(angle, 1.0f, 0.0f, 0.0f);  // R
        glTranslatef(-p.x, -p.y, -p.z);  // T(-p)
        drawBox(p + glm::vec3{0, -0.53f, 0.0f}, {1.99f, 1.04f, 0.055f}, palette::steel);
        for (float offset : {0.22f, 0.43f, 0.64f, 0.85f}) {
            drawBox(p + glm::vec3{0, -offset, 0.034f}, {1.97f, 0.045f, 0.025f}, palette::concrete);
        }
        drawBox(p + glm::vec3{0, -0.95f, 0.068f}, {0.32f, 0.06f, 0.10f}, palette::facadeWhite);
    }
}

// Public traffic enters along -Z between x=74 and x=77. The reader
// sits on the driver's left, upstream of the arm and clear of the crossing.
constexpr glm::vec3 reader{74.f,.126f,-4.25f};
constexpr glm::vec3 cabinet{77.47f,.143f,-7.f};

void drawEntryGate(EntryGateState state, float scale) {
    using namespace plazaPalette;
    const ScopedMatrix frame;
    glScalef(scale,1,scale);
    const auto light = [](glm::vec3 p,glm::vec3 size,glm::vec3 color) {
        glPushAttrib(GL_ENABLE_BIT | GL_CURRENT_BIT);
        glDisable(GL_LIGHTING);
        drawBox(p,size,color);
        glPopAttrib();
    };
    const glm::vec3 stop = state.green ? glm::vec3{.24f,.04f,.04f} : glm::vec3{1,.055f,.025f};
    const glm::vec3 go = state.green ? glm::vec3{.08f,1,.33f} : glm::vec3{.02f,.18f,.09f};
    {
        const ScopedMatrix terminal;
        glTranslatef(reader.x,reader.y,reader.z);
        drawBox({0,.05f,0},{.42f,.10f,1.25f},palette::concrete);
        drawBox({0,.51f,0},{.16f,.82f,.18f},graphite);
        drawBox({.04f,1.15f,0},{.31f,.46f,.35f},red);
        drawBox({.21f,1.15f,0},{.03f,.40f,.31f},graphite);
        light({.228f,1.23f,0},{.006f,.115f,.23f},{.32f,.82f,.93f});
        drawBox({.232f,1.06f,0},{.014f,.025f,.19f},metal);
        light({.04f,1.29f,.18f},{.23f,.045f,.01f},state.green ? go : stop);
    }
    drawPad({{75.55f,-3.3f},{2.63f,.18f}},.147f,white);
    glTranslatef(cabinet.x,cabinet.y,cabinet.z);
    drawBox({0,.055f,0},{.48f,.11f,.54f},graphite);
    drawBox({0,.68f,0},{.40f,1.14f,.44f},white);
    drawBox({0,1.30f,0},{.44f,.10f,.47f},red);
    drawBox({0,.56f,.23f},{.32f,.68f,.02f},graphite);
    light({0,.71f,.247f},{.23f,.125f,.014f},stop);
    light({0,.51f,.247f},{.23f,.125f,.014f},go);
    for (float y : {.29f,.33f,.37f}) drawBox({0,y,.244f},{.21f,.014f,.008f},metal);

    // The spindle projects beyond the front panel so the arm clears the cabinet.
    glTranslatef(0,1.09f,.22f);
    const auto spindle = [](float z,float radius,float length,glm::vec3 color) {
        const ScopedMatrix axis;
        glTranslatef(0,0,z);
        glRotatef(90,1,0,0);
        glColor3f(color.r,color.g,color.b);
        citylab::shapes::cylinder(radius,length,12);
    };
    spindle(0,.14f,.095f,graphite);
    spindle(.095f,.115f,.105f,metal);
    spindle(.20f,.056f,.018f,graphite);
    glRotatef(-state.degrees,0,0,1);
    drawBox({-.155f,0,.147f},{.16f,.166f,.098f},graphite);
    // Adjacent painted sections share end planes, with no overlapping sleeves.
    for (int i=0;i<11;++i) {
        drawBox({-.375f-.28f*i,0,.147f},{.28f,.126f,.082f},i%2 ? red : white);
    }
}

void drawValidationPedestal(float railSide) {
    drawBox({0,.45f,0},{.31f,.90f,.48f},palette::steel);
    drawBox({0,.91f,0},{.34f,.09f,.48f},palette::facadeRed);
    drawBox({railSide,.43f,0},{.095f,.86f,.095f},palette::steel);
    drawBox({railSide,.88f,0},{.10f,.08f,1.55f},palette::steel);
}

void drawTurnstileRotor() {
    drawBox({}, {.23f,.16f,.23f}, palette::facadeRed);
    for (float degrees : {0.0f, 120.0f, 240.0f}) {
        const ScopedMatrix arm;
        glRotatef(degrees,0,1,0);
        drawBox({.30f,0,0},{.59f,.085f,.085f},palette::facadeWhite);
    }
}

}  // namespace

void AnimatedFacilities::init(citylab::Context& ctx, const StadiumLayout& layout) {
    if (!admission_.load(ctx.assetPath("assets/turnstile-keyframes.txt"))) {
        ctx.log("Could not read turnstile keyframes. Using the default admission cycle.");
    }

    const float scale = layout.outerSize.x / 112.0f;
    for (std::size_t i = 0; i < layout.turnstiles.size(); ++i) {
        const auto center = layout.turnstiles[i];
        const float side = i == 0 ? -1.0f : 1.0f;
        const glm::vec3 origin{center.x,.12f,center.y};
        ctx.addCollider(origin + glm::vec3{-.16f,0,-.24f}*scale,
                        origin + glm::vec3{.16f,.97f,.24f}*scale);
        const auto rail = origin + glm::vec3{side*.88f*scale,0,0};
        ctx.addCollider(rail + glm::vec3{-.055f,0,-.78f}*scale,
                        rail + glm::vec3{.055f,.93f,.78f}*scale);
    }
    ctx.addCollider({(reader.x-.21f)*scale,0,(reader.z-.625f)*scale},
                    {(reader.x+.23f)*scale,1.52f,(reader.z+.625f)*scale});
    validationPedestalLeft_.compile([] { drawValidationPedestal(-.88f); });
    validationPedestalRight_.compile([] { drawValidationPedestal(.88f); });
    turnstileRotor_.compile(drawTurnstileRotor);
    parkingTrip_.init(layout);
    movingCar_.init();
    reset();
}

void AnimatedFacilities::reset() {
    shutter_ = EasedAngle{};
    admissionElapsed_ = 0.0f;
    admissionBaseAngle_ = 0.0f;
    admissionActive_ = false;
    tripElapsed_ = -firstParkingStart;
    completedWheelDistance_ = 0.f;
    parkingRequested_ = false;
    parking_ = parkingTrip_.sample(tripElapsed_);
}

void AnimatedFacilities::update(const citylab::Frame& frame, bool toggleShutter, bool admit, bool requestVehicle) {
    if (toggleShutter) shutter_.toggle(shutterOpenDegrees);
    shutter_.update(frame.dt);

    if (admit && !admissionActive_) {
        admissionActive_ = true;
        admissionElapsed_ = 0.0f;
    }
    if (admissionActive_) {
        admissionElapsed_ += frame.dt;
        if (admissionElapsed_ >= admission_.duration()) {
            admissionBaseAngle_ = std::fmod(admissionBaseAngle_ + admission_.travel(), 360.0f);
            admissionElapsed_ = 0.0f;
            admissionActive_ = false;
        }
    }

    if (requestVehicle) {
        if (tripElapsed_ < 0) tripElapsed_ = 0;
        else parkingRequested_ = true;
    }
    const double duration = parkingTrip_.duration();
    tripElapsed_ += frame.dt;
    while (tripElapsed_ >= duration) {
        completedWheelDistance_ += parkingTrip_.sample(duration).car.wheelDistance;
        tripElapsed_ -= duration+(parkingRequested_ ? 0.0 : scheduledPause);
        parkingRequested_ = false;
    }
    parking_ = parkingTrip_.sample(tripElapsed_);
    parking_.car.wheelDistance += completedWheelDistance_;
}

std::array<glm::vec3,2> AnimatedFacilities::entryArm(const StadiumLayout& layout) const {
    const float scale = layout.outerSize.x/112.f;
    const glm::vec3 pivot{cabinet.x*scale,cabinet.y+1.09f,(cabinet.z+.367f)*scale};
    const float lift = glm::radians(parking_.gate.degrees);
    return {pivot,pivot+3.315f*glm::vec3{-scale*std::cos(lift),std::sin(lift),0}};
}

void AnimatedFacilities::draw(const StadiumLayout& layout, float night) const {
    drawShutter(layout.ticketOffice, shutter_.value());
    const float scale = layout.outerSize.x / 112.0f;
    drawEntryGate(parking_.gate,scale);
    const float angle = admissionBaseAngle_ + admission_.sample(admissionElapsed_);
    for (std::size_t i = 0; i < layout.turnstiles.size(); ++i) {
        const ScopedMatrix gate;
        const auto center = layout.turnstiles[i];
        glTranslatef(center.x,.123f,center.y);
        glScalef(scale,scale,scale);
        const bool left = i == 0;
        const auto& pedestal = left ? validationPedestalLeft_ : validationPedestalRight_;
        pedestal.draw([&] { drawValidationPedestal(left ? -.88f : .88f); });
        {
            const glm::vec3 green{.28f,.82f,.48f};
            const float flash = admissionActive_ ? 1.f-smoothUnit(admissionElapsed_/.85f) : 0.f;
            const ScopedMaterial readerLight{emissive, green*(night*flash*.65f)};
            drawBox({0,.962f,.09f},{.16f,.018f,.12f},glm::mix(green,glm::vec3{.62f,1.f,.75f},flash));
        }
        glTranslatef(0,.76f,-.265f);
        glRotatef(left ? 180.0f-angle : angle,0,1,0);
        const ScopedMaterial finish{polished};
        turnstileRotor_.draw(drawTurnstileRotor);
    }
    movingCar_.draw(parking_.car,night);
}

}  // namespace team12
