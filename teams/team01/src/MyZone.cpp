#include "Plot.h"
#include "ObservatoryVisit.h"
#include "Visitors.h"
#include "Flight.h"
#include "PlanetariumDetails.h"
#include "PhaseThree.h"

#include <optional>

namespace team01 {
namespace {

void drawCampus(const PlotLayout& layout, const Flight& flight, const night::Textures& textures, bool distant) {
    glPushMatrix();
    glTranslatef(layout.observatoryX, 0.0f, layout.observatoryZ);
    glPushAttrib(GL_LIGHTING_BIT | GL_ENABLE_BIT | GL_POLYGON_BIT);
    glEnable(GL_CULL_FACE);
    night::setLegacyFinish({.32f,.38f,.46f}, 15);
    drawObservatory();
    glPopAttrib();
    glPopMatrix();

    glPushMatrix();
    glTranslatef(layout.planetariumX, 0.0f, layout.planetariumZ);
    glPushAttrib(GL_LIGHTING_BIT | GL_ENABLE_BIT | GL_POLYGON_BIT);
    glEnable(GL_CULL_FACE);
    night::setLegacyFinish({.29f,.36f,.44f}, 12);
    drawPlanetarium();
    glPopAttrib();
    glPopMatrix();

    glPushAttrib(GL_ENABLE_BIT | GL_POLYGON_BIT);
    glEnable(GL_CULL_FACE);
    drawSite(layout, textures[night::Pattern::Paving],distant);
    glPopAttrib();
    drawCourtInstrument(layout);
    drawRail(flight);
    glPushAttrib(GL_ENABLE_BIT | GL_POLYGON_BIT);
    glEnable(GL_CULL_FACE);
    drawCampusGrounds(layout,distant);
    glPopAttrib();
}

}  // namespace

class ObservatoryZone : public citylab::Zone {
public:
    ~ObservatoryZone() override {
        if (interior_) glDeleteLists(interior_, 1);
        if (orrery_) glDeleteLists(orrery_, orbitingPlanetMeshCount);
        if (dayWayfinding_) glDeleteLists(dayWayfinding_, 1);
        if (approach_) glDeleteLists(approach_, 2);
        if (head_) glDeleteLists(head_,1);
        if (trackingLists_) glDeleteLists(trackingLists_,trackingPartCount);
        if (staticCampus_ != 0) glDeleteLists(staticCampus_, 2);
    }

    void init(citylab::Context& ctx) override {
        const auto& layout = layout_.emplace(ctx.plot());
        flight_.init(ctx,layout);
        shadows_.emplace(layout);
        observatoryVisit_.init(ctx);
        visitors_.init(layout);
        textures_ = night::loadTextures(ctx);
        orrery_ = cacheOrbitingPlanetMeshes();
        night::addApproachColliders(ctx, layout);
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
        staticCampus_ = glGenLists(2);
        if (staticCampus_) {
            for (unsigned distant = 0; distant < 2; ++distant) {
                glNewList(staticCampus_+distant,GL_COMPILE);
                drawCampus(layout,flight_,textures_,distant != 0);
                glEndList();
            }
        }
        approach_ = glGenLists(2);
        if (approach_) {
            for (unsigned flat = 0; flat < 2; ++flat) {
                glNewList(approach_ + flat, GL_COMPILE);
                night::drawApproach(layout, textures_, flat != 0);
                glEndList();
            }
        }
        dayWayfinding_ = glGenLists(1);
        if (dayWayfinding_) {
            glNewList(dayWayfinding_, GL_COMPILE);
            night::drawWayfinding(layout, 0, textures_[night::Pattern::Gate]);
            night::drawCanopyLighting(layout, 0);
            glEndList();
        }
    }

    void draw(const citylab::Context& ctx) const override {
        const auto& layout = *layout_;
        const auto& frame = ctx.frame();
        const float dusk = night::nightLevel(frame.daylight);
        night::setLights(layout, frame, flight_, diagnostics_);
        const auto paving = textures_[night::Pattern::Paving];
        if (diagnostics_.noMip && paving) {
            glBindTexture(GL_TEXTURE_2D, paving);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        }
        // Preserve the detailed gates and fabric when walking through the lot.
        // Only tessellation of the small decorations changes in the wide city view.
        const bool distant = glm::dot(frame.cameraPosition,frame.cameraPosition) > 76.f*76.f;
        if (staticCampus_) glCallList(staticCampus_ + distant);
        else drawCampus(layout,flight_,textures_,distant);
        if (diagnostics_.noMip && paving) {
            glBindTexture(GL_TEXTURE_2D, paving);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        }
        if (approach_) glCallList(approach_ + diagnostics_.flat);
        else night::drawApproach(layout, textures_, diagnostics_.flat);
        glPushAttrib(GL_ENABLE_BIT | GL_POLYGON_BIT);
        glEnable(GL_CULL_FACE);
        drawOrbitingPlanets(layout, solarSeconds_, dusk, orrery_);
        glPopAttrib();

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
        // The enclosed theater blocks the observatory and rear rail from view.
        if (!insidePlanetariumTheater(ctx.frame().cameraPosition - origin)) {
            glPushMatrix();
            glTranslatef(layout.observatoryX,0,layout.observatoryZ);
            glPushAttrib(GL_LIGHTING_BIT | GL_ENABLE_BIT | GL_POLYGON_BIT);
            glEnable(GL_CULL_FACE);
            night::setLegacyFinish({.87f,.88f,.90f}, 66);
            drawTracking(flight_.time,flight_.shutter,trackingLists_);
            glPopAttrib();
            observatoryVisit_.draw();
            if (observatoryVisit_.galleryVisible()) drawDust(flight_);
            glPopMatrix();
            drawFlight(flight_);
        }
        visitors_.draw(layout, frame.cameraPosition);
        if (dusk == 0.f && dayWayfinding_) glCallList(dayWayfinding_);
        else {
            night::drawWayfinding(layout, dusk, textures_[night::Pattern::Gate]);
            night::drawCanopyLighting(layout, dusk);
        }
        night::drawCarrierLamp(flight_, dusk);
        shadows_->draw(layout, frame, flight_, diagnostics_.markers);
        night::drawGlass(layout, dusk);
        night::drawSurfaceGuides(layout, diagnostics_);
        if (diagnostics_.normals) {
            glPushAttrib(GL_LIGHTING_BIT | GL_CURRENT_BIT | GL_LINE_BIT);
            glDisable(GL_LIGHTING);
            glColor3f(.36f,.88f,1);
            glLineWidth(1.7f);
            drawPavilionNormals(layout.pavilionZ);
            glPushMatrix();
            glTranslatef(layout.observatoryX,0,layout.observatoryZ);
            drawObservatoryNormals(flight_.time,flight_.shutter);
            glPopMatrix();
            glPushMatrix();
            glTranslatef(layout.planetariumX,0,layout.planetariumZ);
            drawPlanetariumNormals();
            glPopMatrix();
            glPopAttrib();
        }
    }

    void update(const citylab::Frame& frame) override {
        flight_.update(frame.dt);
        // The planet cycles continue across the theater's 24-second restart.
        solarSeconds_ += frame.dt;
        visitors_.update(frame.dt);
        observatoryVisit_.update(frame, *layout_);
    }

    void onKey(int key) override {
        diagnostics_.key(key);
        if (key == 't') observatoryVisit_.toggleView();
        if (key == 'l') observatoryVisit_.toggleSpectrum();
        if (key == 'c') observatoryVisit_.toggleImaging();
        if (key == 'v') flight_.toggle();
        if (key == 'b') flight_.guides=!flight_.guides;
        if (key == 'm') transformDemo_.showVertex = !transformDemo_.showVertex;
        if (key == 'o') transformDemo_.swappedOrder = !transformDemo_.swappedOrder;
    }

    void reset() override {
        transformDemo_ = {};
        diagnostics_ = {};
        flight_.reset();
        solarSeconds_ = 0.0;
        observatoryVisit_.reset();
        visitors_.reset();
    }

private:
    GLuint trackingLists_=0;
    GLuint interior_ = 0;
    GLuint orrery_ = 0;
    GLuint head_=0;
    GLuint approach_=0;
    GLuint dayWayfinding_=0;
    night::Textures textures_;
    night::Diagnostics diagnostics_;
    std::optional<night::Shadows> shadows_;
    Flight flight_;
    double solarSeconds_ = 0.0;
    observatory::Visit observatoryVisit_;
    Visitors visitors_;
    GLuint staticCampus_ = 0;
    TransformDemo transformDemo_;
    std::optional<PlotLayout> layout_;
};

}  // namespace team01

CITYLAB_REGISTER_ZONE(team01::ObservatoryZone);
