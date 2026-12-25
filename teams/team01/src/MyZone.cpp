#include "Plot.h"
#include "Flight.h"
#include "PlanetariumDetails.h"

#include <optional>

namespace team01 {
namespace {

void drawCampus(const PlotLayout& layout,const Flight& flight) {
    drawSite(layout);
    drawCourtInstrument(layout);
    drawRail(flight);
    drawCampusGrounds(layout);

    glPushMatrix();
    glTranslatef(layout.observatoryX, 0.0f, layout.observatoryZ);
    drawObservatory();
    glPopMatrix();

    glPushMatrix();
    glTranslatef(layout.planetariumX, 0.0f, layout.planetariumZ);
    drawPlanetarium();
    glPopMatrix();
}

}  // namespace

class ObservatoryZone : public citylab::Zone {
public:
    ~ObservatoryZone() override {
        if (interior_) glDeleteLists(interior_, 1);
        if (head_) glDeleteLists(head_,1);
        if (trackingLists_) glDeleteLists(trackingLists_,trackingPartCount);
        if (staticCampus_ != 0) glDeleteLists(staticCampus_, 1);
    }

    void init(citylab::Context& ctx) override {
        const auto& layout = layout_.emplace(ctx.plot());
        flight_.init(ctx,layout);
        addSiteColliders(ctx, layout);
        addCampusColliders(ctx, layout);
        addObservatoryColliders(ctx, layout);
        addPlanetariumColliders(ctx, layout);
        trackingLists_ = glGenLists(trackingPartCount);
        if(trackingLists_) {
            for(int i=0;i<trackingPartCount;++i) {
                glNewList(trackingLists_+i,GL_COMPILE);
                drawTrackingPart(i);
                glEndList();
            }
        }
        interior_ = glGenLists(1);
        if (interior_) {
            glNewList(interior_, GL_COMPILE);
            drawTheaterInterior();
            glEndList();
        }
        head_ = glGenLists(1);
        if (head_) {
            glNewList(head_, GL_COMPILE);
            planetarium_detail::drawOpticalHead();
            glEndList();
        }
        staticCampus_ = glGenLists(1);
        if (staticCampus_ != 0) {
            glNewList(staticCampus_, GL_COMPILE);
            drawCampus(layout,flight_);
            glEndList();
        }
    }

    void draw(const citylab::Context& ctx) const override {
        const auto& layout = *layout_;
        if (staticCampus_ != 0) glCallList(staticCampus_);
        else drawCampus(layout,flight_);
        drawOrbitingPlanets(layout, solarSeconds_);

        glPushMatrix();
        glTranslatef(layout.planetariumX, 0.0f, layout.planetariumZ);
        const glm::vec3 origin{layout.planetariumX, 0, layout.planetariumZ};
        if (canSeePlanetariumInterior(ctx.frame().cameraPosition - origin)) {
            if (interior_) glCallList(interior_);
            else drawTheaterInterior();
            drawTheaterShow(flight_, head_);
        }
        drawPlanetariumShade(transformDemo_);
        glPopMatrix();
        glPushMatrix();
        glTranslatef(layout.observatoryX,0,layout.observatoryZ);
        drawTracking(flight_.time,flight_.shutter,trackingLists_);
        drawDust(flight_);
        glPopMatrix();
        drawFlight(flight_);
    }

    void update(const citylab::Frame& frame) override {
        flight_.update(frame.dt);
        // The planet cycles continue across the theater's 24-second restart.
        solarSeconds_ += frame.dt;
    }

    void onKey(int key) override {
        if (key == 'v') flight_.toggle();
        if (key == 'b') flight_.guides=!flight_.guides;
        if (key == 'm') transformDemo_.showVertex = !transformDemo_.showVertex;
        if (key == 'o') transformDemo_.swappedOrder = !transformDemo_.swappedOrder;
    }

    void reset() override {
        transformDemo_ = {};
        flight_.reset();
        solarSeconds_ = 0.0;
    }

private:
    GLuint trackingLists_=0;
    GLuint interior_ = 0;
    GLuint head_=0;
    Flight flight_;
    double solarSeconds_ = 0.0;
    GLuint staticCampus_ = 0;
    TransformDemo transformDemo_;
    std::optional<PlotLayout> layout_;
};

}  // namespace team01

CITYLAB_REGISTER_ZONE(team01::ObservatoryZone);
