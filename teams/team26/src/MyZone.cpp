#include <citylab/CityLab.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <utility>
#include <vector>

#include "Furniture.h"
#include "CustomGeometry.h"
#include "Turbine.h"
#include "Structures.h"
#include "Mechanisms.h"
#include "Bonus.h"
#include "TurbineMotion.h"
#include "SiteMotion.h"
#include "InspectionPath.h"
#include "WindParticles.h"
#include "Bird.h"
#include "GateWorks.h"
#include "BuildingDoors.h"
#include "En1Solar.h"

namespace team26 {
using namespace citylab;

constexpr float kGrassY = 0.01f;
constexpr float kRoadY = 0.025f;
constexpr float kPavingY = 0.035f;
constexpr float kPoolY = 0.06f;
constexpr float kRoadWidth = 4.0f;
constexpr float kCrossRoadSpacing = 22.0f;
constexpr float kEdgeInset = 1.0f;
constexpr float kBuildingXFraction = 0.56f;
// Bonus 1: switch to false to draw the same scene without the display list (timing comparison).
constexpr bool kUseDisplayList = true;
// Night lamps look like the boulevard lamps: glowing head, additive pool on the ground, halo.
constexpr float kEntrancePoolRadius = 7.0f;
constexpr float kServicePoolRadius = 5.5f;
constexpr float kHaloSize = 1.0f;
constexpr int kGlowTextureSize = 64;
// Aviation beacons: on for kBeaconOnSeconds at the start of every kBeaconPeriodSeconds.
constexpr float kBeaconPeriodSeconds = 1.5f;
constexpr float kBeaconOnSeconds = 0.4f;
constexpr float kBeaconHaloSize = 1.8f;

const glm::vec3 kGrassColor{0.26f, 0.45f, 0.21f};
const glm::vec3 kRoadColor{0.23f, 0.29f, 0.32f};
const glm::vec3 kPavingColor{0.77f, 0.79f, 0.72f};

struct Surface {
    glm::vec3 center;
    glm::vec2 size;
    glm::vec3 color;
};

struct Placement {
    glm::vec3 position;
    float yaw = 0.0f;
    float scale = 1.0f;
};

struct BuildingSite {
    Placement root;
    glm::vec2 footprint;
};

// One lamp's light: where the head is, and how wide its pool of light on the ground is.
struct LampLight {
    glm::vec3 head;
    float poolRadius;
};

struct Rail {
    glm::vec3 center;
    glm::vec3 size;
};

void applyPlacement(const Placement& placement) {
    glTranslatef(placement.position.x, placement.position.y, placement.position.z);
    glRotatef(placement.yaw, 0.0f, 1.0f, 0.0f);
    glScalef(placement.scale, placement.scale, placement.scale);
}

void drawSurface(const Surface& surface) {
    glColor3f(surface.color.r, surface.color.g, surface.color.b);
    glPushMatrix();
    glTranslatef(surface.center.x, surface.center.y, surface.center.z);
    glScalef(surface.size.x, 1.0f, surface.size.y);
    shapes::plane(1.0f, 1.0f);
    glPopMatrix();
}

glm::mat4 placementMatrix(const Placement& placement) {
    glm::mat4 matrix = glm::translate(glm::mat4(1.0f), placement.position);
    matrix = glm::rotate(matrix, glm::radians(placement.yaw), glm::vec3(0.0f, 1.0f, 0.0f));
    return glm::scale(matrix, glm::vec3(placement.scale));
}

// Init only: transform all eight corners, including for rotated roots.
void addLocalCollider(Context& ctx, const glm::mat4& root,
                      const glm::vec3& low, const glm::vec3& high) {
    glm::vec3 minimum(1.0e6f);
    glm::vec3 maximum(-1.0e6f);
    for (float x : {low.x, high.x}) {
        for (float y : {low.y, high.y}) {
            for (float z : {low.z, high.z}) {
                const glm::vec3 point(root * glm::vec4(x, y, z, 1.0f));
                minimum = glm::min(minimum, point);
                maximum = glm::max(maximum, point);
            }
        }
    }
    ctx.addCollider(minimum, maximum);
}

class WindFarmZone : public Zone {
public:
    void init(Context& ctx) override {
        const auto& plot = ctx.plot();
        halfWidth_ = plot.width * 0.5f;
        halfDepth_ = plot.depth * 0.5f;
        gateWidth_ = plot.gateWidth;
        surfaces_.clear();
        crossRoadZ_.clear();
        buildGroundLayout();
        buildSites();
        buildFurnitureLayout();
        buildTurbineLayout();
        bladeExhibit_ = {{gateWidth_ * 0.5f + 7.0f, 0.0f, halfDepth_ * 0.62f}, 0.0f, 1.0f};
        solarRoot_ = {{10.0f, 0.0f, 9.2f}, 0.0f, 1.0f};
        surfaces_.push_back({{10.1f, 0.02f, 9.2f}, {9.6f, 7.8f}, {0.56f, 0.51f, 0.39f}});
        solarSupports_ = prepareSolarSupports();
        vertexMarker_ = glm::vec3(placementMatrix(solarRoot_) * glm::vec4(kHandCalculatedVertex, 1.0f));
        buildFeatureLayout();
        buildSiteDetails();
        glowTexture_ = createGlowTexture(ctx);
        beacons_.clear();
        for (const auto& turbine : turbines_) {
            const glm::mat4 root = placementMatrix(farmRoot_) *
                                   placementMatrix(Placement{turbine.position, turbine.yaw, 1.0f});
            beacons_.push_back(glm::vec3(root * glm::vec4(aviationBeaconLocal(turbine), 1.0f)));
        }
        turbineMotion_.capture(turbines_);
        siteMotion_.reset();
        initInspectionPath(path_, halfWidth_, halfDepth_, gateWidth_);
        loadCameraKeyframes(path_, ctx);
        initWindParticles(particles_, halfWidth_, halfDepth_);
        bird_.reset(turbines_[0]);
        gate_.init(halfDepth_, buildings_[3].root.position);
        doors_.init(buildings_[0].root.position, buildings_[2].root.position);
        applyMotion();
        refreshBeacons();
        registerColliders(ctx);
        // Static parts only. Anything that moves is drawn after the list.
        staticList_ = glGenLists(1);
        glNewList(staticList_, GL_COMPILE);
        drawStaticScene();
        glEndList();
    }

    void update(const Frame& frame) override {
        turbineMotion_.advance(frame.dt, turbines_);
        siteMotion_.advance(frame.dt, frame.time);
        for (auto& turbine : turbines_) turbine.hatchAngle = siteMotion_.hatch.value;
        updateInspectionPath(path_, frame);
        updateWindParticles(particles_, frame, turbineMotion_.nacelle.value);
        bird_.advance(frame.dt, turbines_[0], frame.daylight);
        gate_.advance(frame.dt);
        doors_.advance(frame.dt);
        camera_ = frame.cameraPosition;
        officeFan_ += 32.0f * frame.dt;
        if (officeFan_ > 360.0f) officeFan_ -= 360.0f;
        refreshBeacons();
    }

    void reset() override {
        turbineMotion_.restoreHomes(turbines_);
        turbineMotion_.reset();
        siteMotion_.reset();
        resetInspectionPath(path_);
        resetWindParticles(particles_);
        bird_.reset(turbines_[0]);
        gate_.reset();
        doors_.reset();
        officeFan_ = 0.0f;
        applyMotion();
        refreshBeacons();
    }

    void onKey(int key) override {
        if (key == 'b') {
            const glm::vec3 lever{gate_.booth.x - 0.35f, 1.15f, gate_.booth.z + 0.15f};
            const float toBooth = glm::length(camera_ - lever);
            const float toCabinet = glm::length(camera_ - glm::vec3(gate_.cabinet.x, 1.1f, gate_.cabinet.z));
            const float nearestGate = std::min(toBooth, toCabinet);
            if (!doors_.press(camera_, nearestGate)) gate_.press(camera_);
            return;
        }
        onSiteKey(siteMotion_, key);
        onInspectionKey(path_, key);
    }

    void draw(const Context& ctx) const override {
        const float night = glm::clamp(1.6f * (1.0f - ctx.frame().daylight), 0.0f, 1.0f);
        if (kUseDisplayList) {
            glCallList(staticList_);
        } else {
            drawStaticScene();
        }
        drawFarm();
        drawSiteMotion(siteMotion_, ctx.frame().time);
        drawInspectionPath(path_);
        drawWindParticles(particles_);
        drawBirdAndNest(bird_, turbines_[0], ctx.frame().time);
        drawOfficeMotion(ctx.frame().time);
        drawGateWorks(gate_);
        drawBuildingDoors(doors_);
        drawLampHeads(night);  // the parts that change with the time of day
        drawLampGlow(night, ctx.frame().cameraPosition);
        drawBeacons(static_cast<float>(ctx.frame().time), ctx.frame().cameraPosition);
    }

private:
    // All static geometry, in one place so it can be recorded in a display list.
    void drawStaticScene() const {
        drawGroundAndPaths();
        drawFurniture();
        drawLearningExhibits();
        drawFeatures();
        drawBuildings();
        drawParkedCars();
        drawSiteDetails();
        drawBooth(gate_.booth);
        drawVertexMarker(vertexMarker_);
    }

    // A soft white radial gradient; alpha falls off with distance from the centre.
    static GLuint createGlowTexture(Context& ctx) {
        std::vector<unsigned char> pixels(static_cast<std::size_t>(kGlowTextureSize * kGlowTextureSize * 4));
        for (int y = 0; y < kGlowTextureSize; ++y) {
            for (int x = 0; x < kGlowTextureSize; ++x) {
                const float dx = (x + 0.5f) / kGlowTextureSize * 2.0f - 1.0f;
                const float dy = (y + 0.5f) / kGlowTextureSize * 2.0f - 1.0f;
                const float fade = glm::clamp(1.0f - std::sqrt(dx * dx + dy * dy), 0.0f, 1.0f);
                const std::size_t i = static_cast<std::size_t>((y * kGlowTextureSize + x) * 4);
                pixels[i] = pixels[i + 1] = pixels[i + 2] = 255;
                pixels[i + 3] = static_cast<unsigned char>(255.0f * fade * fade);
            }
        }
        TextureOptions options;
        options.repeat = false;
        options.mipmaps = false;
        return ctx.createTexture(kGlowTextureSize, kGlowTextureSize, pixels.data(), options);
    }

    // Additive light pools on the ground and halos around the lamp heads (no real lights).
    void drawLampGlow(float night, const glm::vec3& camera) const {
        if (night < 0.02f || glowTexture_ == 0) return;
        glDisable(GL_LIGHTING);
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, glowTexture_);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        glDepthMask(GL_FALSE);
        glEnable(GL_POLYGON_OFFSET_FILL);
        glPolygonOffset(-3.0f, -6.0f);

        glColor4f(1.0f, 0.86f, 0.64f, 0.55f * night);
        glBegin(GL_QUADS);
        for (const LampLight& lamp : lampLights_) {
            const float r = lamp.poolRadius;
            glTexCoord2f(0, 0); glVertex3f(lamp.head.x - r, kPoolY, lamp.head.z + r);
            glTexCoord2f(1, 0); glVertex3f(lamp.head.x + r, kPoolY, lamp.head.z + r);
            glTexCoord2f(1, 1); glVertex3f(lamp.head.x + r, kPoolY, lamp.head.z - r);
            glTexCoord2f(0, 1); glVertex3f(lamp.head.x - r, kPoolY, lamp.head.z - r);
        }
        glEnd();

        glColor4f(1.0f, 0.92f, 0.78f, 0.5f * night);
        glBegin(GL_QUADS);
        for (const LampLight& lamp : lampLights_) {
            // Billboard: the quad's right axis is perpendicular to the view direction.
            glm::vec3 toCamera = camera - lamp.head;
            toCamera.y = 0.0f;
            const float length = glm::length(toCamera);
            if (length < 0.001f) continue;
            const glm::vec3 right = glm::cross(glm::vec3(0.0f, 1.0f, 0.0f), toCamera / length) * kHaloSize;
            const glm::vec3 up(0.0f, kHaloSize, 0.0f);
            const glm::vec3 c = lamp.head;
            glTexCoord2f(0, 0); glVertex3f(c.x - right.x - up.x, c.y - up.y, c.z - right.z - up.z);
            glTexCoord2f(1, 0); glVertex3f(c.x + right.x - up.x, c.y - up.y, c.z + right.z - up.z);
            glTexCoord2f(1, 1); glVertex3f(c.x + right.x + up.x, c.y + up.y, c.z + right.z + up.z);
            glTexCoord2f(0, 1); glVertex3f(c.x - right.x + up.x, c.y + up.y, c.z - right.z + up.z);
        }
        glEnd();
    }

    // Red aviation lights on top of the turbine antennas; all blink together.
    void drawBeacons(float time, const glm::vec3& camera) const {
        const bool lit = std::fmod(time, kBeaconPeriodSeconds) < kBeaconOnSeconds;
        const GLfloat on[4] = {1.0f, 0.12f, 0.06f, 1.0f};
        const GLfloat off[4] = {0.10f, 0.0f, 0.0f, 1.0f};
        glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, lit ? on : off);
        glColor3f(0.55f, 0.05f, 0.05f);
        for (const glm::vec3& p : beacons_) {
            glPushMatrix();
            glTranslatef(p.x, p.y, p.z);
            shapes::sphere(turbine_detail::kBeaconRadius, 10, 6);
            glPopMatrix();
        }
        const GLfloat none[4] = {0.0f, 0.0f, 0.0f, 1.0f};
        glMaterialfv(GL_FRONT_AND_BACK, GL_EMISSION, none);
        if (!lit || glowTexture_ == 0) return;

        glDisable(GL_LIGHTING);
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, glowTexture_);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        glDepthMask(GL_FALSE);
        glColor4f(1.0f, 0.12f, 0.06f, 0.9f);
        glBegin(GL_QUADS);
        for (const glm::vec3& c : beacons_) {
            glm::vec3 toCamera = camera - c;
            toCamera.y = 0.0f;
            const float length = glm::length(toCamera);
            if (length < 0.001f) continue;
            const glm::vec3 right = glm::cross(glm::vec3(0.0f, 1.0f, 0.0f), toCamera / length) * kBeaconHaloSize;
            const float up = kBeaconHaloSize;
            glTexCoord2f(0, 0); glVertex3f(c.x - right.x, c.y - up, c.z - right.z);
            glTexCoord2f(1, 0); glVertex3f(c.x + right.x, c.y - up, c.z + right.z);
            glTexCoord2f(1, 1); glVertex3f(c.x + right.x, c.y + up, c.z + right.z);
            glTexCoord2f(0, 1); glVertex3f(c.x - right.x, c.y + up, c.z - right.z);
        }
        glEnd();
    }

    void drawLampHeads(float night) const {
        for (const auto& lamp : lamps_) {
            glPushMatrix(); applyPlacement(lamp); drawLampHead(night); glPopMatrix();
        }
    }

    // A road along z from zLow to zHigh, cut into pieces between the cross roads.
    void addVerticalRoad(float x, float width, float zLow, float zHigh) {
        std::vector<std::pair<float, float>> pieces{{zLow, zHigh}};
        for (float roadZ : crossRoadZ_) {
            const float bandLow = roadZ - kRoadWidth * 0.5f;
            const float bandHigh = roadZ + kRoadWidth * 0.5f;
            std::vector<std::pair<float, float>> next;
            for (const auto& piece : pieces) {
                if (bandHigh <= piece.first || bandLow >= piece.second) {
                    next.push_back(piece);
                    continue;
                }
                if (bandLow > piece.first) next.push_back({piece.first, bandLow});
                if (bandHigh < piece.second) next.push_back({bandHigh, piece.second});
            }
            pieces = next;
        }
        for (const auto& piece : pieces) {
            surfaces_.push_back({{x, kRoadY, (piece.first + piece.second) * 0.5f},
                                 {width, piece.second - piece.first}, kRoadColor});
        }
    }

    void buildGroundLayout() {
        surfaces_.push_back({{0.0f, kGrassY, 0.0f},
                             {2.0f * halfWidth_, 2.0f * halfDepth_}, kGrassColor});
        const float roadLength = 2.0f * (halfWidth_ - kEdgeInset);
        const float firstCrossRoad = halfDepth_ - 8.0f;
        for (float z = firstCrossRoad; z >= -halfDepth_ + 3.0f; z -= kCrossRoadSpacing) {
            crossRoadZ_.push_back(z);
            surfaces_.push_back({{0.0f, kRoadY, z}, {roadLength, kRoadWidth}, kRoadColor});
        }
        // Vertical roads stop at the cross roads, so no two road pieces ever overlap
        // (overlapping coplanar surfaces flicker).
        const float sideRoadX = halfWidth_ * 0.88f;
        const float lastCrossRoad = crossRoadZ_.back();
        for (float side : {-1.0f, 1.0f}) {
            addVerticalRoad(side * sideRoadX, kRoadWidth, lastCrossRoad, firstCrossRoad);
        }
        // The entrance axis ends at the landmark's approach.
        const float axisBack = -2.0f;
        addVerticalRoad(0.0f, gateWidth_, axisBack, halfDepth_);
        surfaces_.push_back({{0.0f, kPavingY, -6.2f}, {3.0f, 8.4f}, kPavingColor});
    }

    void buildSites() {
        const float x = halfWidth_ * kBuildingXFraction;
        const float roadFace = (halfDepth_ - 8.0f) - kRoadWidth * 0.5f - 1.1f;
        const float staffZ = roadFace - 6.0f;
        const float chiefZ = roadFace - 5.0f;
        const float serviceZ = halfDepth_ * 0.12f;
        buildings_ = {{
            {Placement{{-x, 0.0f, staffZ}}, {14.0f, 12.0f}},
            {Placement{{-x, 0.0f, serviceZ}}, {16.0f, 12.0f}},
            {Placement{{ x, 0.0f, chiefZ}}, {14.0f, 10.0f}},
            {Placement{{ x, 0.0f, serviceZ}}, {14.0f, 12.0f}}
        }};
        for (const auto& site : buildings_) {
            const auto& p = site.root.position;
            surfaces_.push_back({{p.x, kPavingY, p.z}, site.footprint + glm::vec2(1.0f), kPavingColor});
            const float doorZ = p.z + site.footprint.y * 0.5f;
            float roadZ = crossRoadZ_.front();
            for (float candidate : crossRoadZ_) {
                if (candidate >= doorZ && candidate < roadZ) roadZ = candidate;
            }
            addPavingUpToRoad(p.x, 3.0f, doorZ, roadZ);
        }
        addParking(buildings_[0].root.position.x,
                   buildings_[0].root.position.z - buildings_[0].footprint.y * 0.5f, true);
        addParking(buildings_[2].root.position.x,
                   buildings_[2].root.position.z - buildings_[2].footprint.y * 0.5f, false);
    }

    void addParking(float centerX, float buildingBackZ, bool leftSide) {
        (void)leftSide;
        const float roadEdge = 22.0f;  // rear edge of the cross road at z = 20
        const float nearZ = roadEdge;
        const float farZ = buildingBackZ - 0.20f;
        if (farZ - nearZ < 3.0f) return;
        const float depth = farZ - nearZ;
        const float z = (nearZ + farZ) * 0.5f;
        surfaces_.push_back({{centerX, 0.022f, z}, {12.4f, depth}, {0.42f, 0.43f, 0.41f}});
        for (int i = 0; i < 5; ++i) {
            const float x = centerX - 6.0f + i * 3.0f;
            surfaces_.push_back({{x, 0.045f, z}, {0.07f, depth - 0.15f}, {0.93f, 0.93f, 0.9f}});
        }
    }

    void drawGroundAndPaths() const {
        for (const auto& surface : surfaces_) drawSurface(surface);
    }

    void buildFurnitureLayout() {
        trees_.clear();
        lamps_.clear();
        lampLights_.clear();
        constexpr float kTreePitch = 16.0f;
        int index = 0;
        for (float side : {-1.0f, 1.0f}) {
            for (float z = halfDepth_ - 15.0f; z > -halfDepth_ + 5.0f; z -= kTreePitch) {
                trees_.push_back({{side * (halfWidth_ - 2.0f), 0.0f, z},
                                  17.0f * index, 0.80f + 0.08f * (index % 3)});
                ++index;
            }
            for (float z : {42.0f, 20.0f, -2.0f}) {
                lamps_.push_back({{side * 6.8f, 0.0f, z + 3.0f}, -side * 90.0f,
                                  0.95f + 0.05f * (index++ % 2)});
                lampLights_.push_back({glm::vec3(placementMatrix(lamps_.back()) *
                                                 glm::vec4(kLampLightLocal, 1.0f)),
                                       kEntrancePoolRadius});
            }
            for (float z : {-24.0f, -44.0f}) {
                lamps_.push_back({{side * (halfWidth_ * 0.88f - 3.0f), 0.0f, z},
                                  side * 90.0f, 0.95f});
                lampLights_.push_back({glm::vec3(placementMatrix(lamps_.back()) *
                                                 glm::vec4(kLampLightLocal, 1.0f)),
                                       kServicePoolRadius});
            }
        }
    }

    void drawFurniture() const {
        for (const auto& tree : trees_) {
            glPushMatrix(); applyPlacement(tree); drawTree(); glPopMatrix();
        }
        for (const auto& lamp : lamps_) {
            glPushMatrix(); applyPlacement(lamp); drawLampBody(); glPopMatrix();
        }
    }

    void drawLearningExhibits() const {
        glPushMatrix();
        applyPlacement(bladeExhibit_);
        glColor3f(0.70f, 0.73f, 0.69f);
        shapes::cylinder(1.2f, 0.25f, 16);
        glTranslatef(0.0f, 0.25f, 0.0f);
        glRotatef(-12.0f, 0.0f, 0.0f, 1.0f);
        glScalef(1.8f, 4.6f, 1.0f);
        glColor3f(0.93f, 0.96f, 0.91f);
        drawBladeSection();
        glPopMatrix();

        glPushMatrix();
        applyPlacement(solarRoot_);
        for (float x : {-2.45f, 2.45f}) {
            for (float z : {-1.85f, 1.85f}) {
                en1::drawPanelRack({x, en1::kPanelHeight, z}, 0.0f, 1.0f);
            }
        }
        glPopMatrix();
    }

    // Bonus objects: recursive trees, energy tanks (surface of revolution), shear sculpture.
    void buildFeatureLayout() {
        groves_.clear();
        tanks_.clear();
        const float gateEdge = gateWidth_ * 0.5f;
        // Recursive trees: a symmetric rule, two per row, one scale step per tree.
        int index = 0;
        for (float z : {-12.0f, -35.0f}) {
            for (float side : {-1.0f, 1.0f}) {
                groves_.push_back({{side * 12.0f, 0.0f, z}, 47.0f * index, 0.95f + 0.07f * (index % 3)});
                ++index;
            }
        }
        // Energy tanks beside the garage on a small paved service strip.
        tankSurface_ = buildRevolvedSurface(energyTankProfile(), kTankSlices);
        constexpr std::array<float, 2> kTankZ{{4.0f, 11.5f}};
        constexpr std::array<float, 2> kTankScale{{1.0f, 0.75f}};
        const float tankX = -(gateEdge + 6.0f);
        for (std::size_t i = 0; i < kTankZ.size(); ++i) {
            tanks_.push_back({{tankX, 0.0f, kTankZ[i]}, 0.0f, kTankScale[i]});
        }
        surfaces_.push_back({{tankX, kPavingY, 9.0f}, {4.6f, 18.0f}, kPavingColor});
        // Sculpture mirrors the blade exhibit on the other side of the entrance axis.
        sculpture_ = {{-(gateEdge + 7.0f), 0.0f, halfDepth_ * 0.62f}, 0.0f, 1.0f};
    }

    void drawFeatures() const {
        for (const auto& tree : groves_) {
            glPushMatrix(); applyPlacement(tree); drawRecursiveTree(); glPopMatrix();
        }
        for (const auto& tank : tanks_) {
            glPushMatrix(); applyPlacement(tank); drawEnergyTank(tankSurface_); glPopMatrix();
        }
        glPushMatrix();
        applyPlacement(sculpture_);
        drawWindSculpture();
        glPopMatrix();
    }

    void buildTurbineLayout() {
        const float sideX = halfWidth_ * 0.62f;
        const std::array<glm::vec3, 5> positions{{
            {0.0f, 0.0f, -halfDepth_ * 0.24f},
            {-sideX, 0.0f, -halfDepth_ * 0.36f},
            {sideX, 0.0f, -halfDepth_ * 0.36f},
            {-sideX, 0.0f, -halfDepth_ * 0.74f},
            {sideX, 0.0f, -halfDepth_ * 0.74f}
        }};
        constexpr std::array<float, 5> kHeights{{24.0f, 18.0f, 20.0f, 19.0f, 21.0f}};
        constexpr std::array<float, 5> kLengths{{8.0f, 6.2f, 6.5f, 6.3f, 6.6f}};
        constexpr std::array<float, 5> kYaws{{0.0f, 8.0f, -12.0f, 10.0f, -8.0f}};
        constexpr std::array<float, 5> kRotorAngles{{12.0f, 31.0f, -18.0f, 23.0f, -9.0f}};
        constexpr float kWidthRatio = 0.72f;
        constexpr float kDepthRatio = 2.0f / 3.0f;
        for (std::size_t i = 0; i < turbines_.size(); ++i) {
            auto& turbine = turbines_[i];
            turbine.position = positions[i];
            turbine.yaw = kYaws[i];
            turbine.towerHeight = kHeights[i];
            turbine.rotorAngle = kRotorAngles[i];
            turbine.showHatch = true;
            const float length = kLengths[i] / 4.0f;
            float width = 1.3f;
            float depth = 1.0f;
            for (std::size_t segment = 0; segment < turbine.segments.size(); ++segment) {
                turbine.segments[segment] = {{width, length, depth},
                                             {0.0f, length * static_cast<float>(segment), 0.0f}};
                width *= kWidthRatio;
                depth *= kDepthRatio;
            }
            prepareTurbine(turbine);
            if (i != 0) {
                const float frontOfBase = turbine.position.z + 1.6f;  // Overlap the pedestal rim.
                float roadZ = crossRoadZ_.front();
                for (float candidate : crossRoadZ_) {
                    if (candidate >= frontOfBase && candidate < roadZ) roadZ = candidate;
                }
                addPavingUpToRoad(turbine.position.x, 2.0f, frontOfBase, roadZ);
            }
        }
    }

    // Pale paving stops at the near edge of the road instead of running onto it.
    void addPavingUpToRoad(float x, float width, float fromZ, float roadCenterZ) {
        const float edge = roadCenterZ - kRoadWidth * 0.5f;
        if (edge - fromZ < 0.08f) return;
        surfaces_.push_back({{x, kPavingY, (fromZ + edge) * 0.5f},
                             {width, edge - fromZ}, kPavingColor});
    }

    void drawParkedCars() const {
        const auto place = [](float x, float z, int colour) {
            glPushMatrix();
            glTranslatef(x, 0.02f, z);
            glRotatef(180.0f, 0.0f, 1.0f, 0.0f);
            drawServiceVehicle(colour);
            glPopMatrix();
        };
        const auto& staff = buildings_[0];
        const auto& chief = buildings_[2];
        const auto padZ = [](float back) {
            const float nearZ = 22.0f;
            const float farZ = back - 0.20f;
            return (nearZ + farZ) * 0.5f;
        };
        const float staffZ = padZ(staff.root.position.z - staff.footprint.y * 0.5f);
        const float chiefZ = padZ(chief.root.position.z - chief.footprint.y * 0.5f);
        place(staff.root.position.x - 4.5f, staffZ, 0);
        place(staff.root.position.x - 1.5f, staffZ, 4);
        place(chief.root.position.x - 1.5f, chiefZ, 1);
        place(chief.root.position.x + 1.5f, chiefZ, 5);
    }

    void drawOfficeMotion(double time) const {
        glPushMatrix();
        applyPlacement(buildings_[2].root);
        drawOfficeFan(officeFan_);
        drawCigaretteSmoke(time);
        glPopMatrix();
    }

    void applyMotion() {
        for (auto& turbine : turbines_) turbine.hatchAngle = siteMotion_.hatch.value;
    }

    void refreshBeacons() {
        beacons_.clear();
        const glm::mat4 farm = placementMatrix(farmRoot_);
        for (const auto& turbine : turbines_) {
            glm::vec3 local = aviationBeaconLocal(turbine);
            const float a = glm::radians(turbine.nacelleYaw);
            const float c = std::cos(a);
            const float s = std::sin(a);
            const glm::vec3 turned(c * local.x + s * local.z, local.y, -s * local.x + c * local.z);
            const glm::mat4 root = farm * placementMatrix(Placement{turbine.position, turbine.yaw, 1.0f});
            beacons_.push_back(glm::vec3(root * glm::vec4(turned, 1.0f)));
        }
    }

    void drawFarm() const {
        glPushMatrix();
        applyPlacement(farmRoot_);
        for (const auto& turbine : turbines_) drawTurbine(turbine);
        glPopMatrix();
    }

    void drawBuildings() const {
        using DrawStructure = void (*)();
        constexpr std::array<DrawStructure, 4> kDrawers{{
            drawControlBuilding, drawMaintenanceGarage, drawVisitorCenter, drawSubstation
        }};
        for (std::size_t i = 0; i < buildings_.size(); ++i) {
            glPushMatrix();
            applyPlacement(buildings_[i].root);
            kDrawers[i]();
            glPopMatrix();
        }
    }

    void registerColliders(Context& ctx) const {
        constexpr std::array<glm::vec3, 3> kBodyMin{{
            {-6.2f, 0.18f, -4.9f}, {-7.0f, 0.18f, -5.0f}, {-6.0f, 0.18f, -4.2f}
        }};
        constexpr std::array<glm::vec3, 3> kBodyMax{{
            {6.2f, 7.18f, 3.7f}, {7.0f, 4.48f, 4.0f}, {6.0f, 3.08f, 2.8f}
        }};
        for (std::size_t i = 0; i < buildings_.size(); ++i) {
            const auto& site = buildings_[i];
            const glm::mat4 root = placementMatrix(site.root);
            const glm::vec2 half = site.footprint * 0.5f;
            addLocalCollider(ctx, root, {-half.x, 0.0f, -half.y}, {half.x, 0.18f, half.y});
            if (i == 1) addLocalCollider(ctx, root, kBodyMin[1], kBodyMax[1]);
            if (i == 0) {
                addLocalCollider(ctx, root, {-6.2f, 0.18f, -4.9f}, {6.2f, 7.18f, -4.55f});
                addLocalCollider(ctx, root, {-6.2f, 0.18f, -4.9f}, {-5.85f, 7.18f, 3.7f});
                addLocalCollider(ctx, root, {5.85f, 0.18f, -4.9f}, {6.2f, 7.18f, 3.7f});
                addLocalCollider(ctx, root, {-6.2f, 0.18f, 3.40f}, {-0.82f, 7.18f, 3.70f});
                addLocalCollider(ctx, root, {0.82f, 0.18f, 3.40f}, {6.2f, 7.18f, 3.70f});
            }
            if (i == 2) {
                addLocalCollider(ctx, root, {-6.0f, 0.18f, -4.2f}, {6.0f, 3.08f, -3.85f});
                addLocalCollider(ctx, root, {-6.0f, 0.18f, -4.2f}, {-5.65f, 3.08f, 2.85f});
                addLocalCollider(ctx, root, {5.65f, 0.18f, -4.2f}, {6.0f, 3.08f, 2.85f});
                addLocalCollider(ctx, root, {-6.0f, 0.18f, 2.58f}, {-0.82f, 3.08f, 2.88f});
                addLocalCollider(ctx, root, {0.82f, 0.18f, 2.58f}, {6.0f, 3.08f, 2.88f});
            }
            if (i == 0 || i == 2) {
                const float columnX = i == 0 ? 1.75f : 2.1f;
                const float columnZ = i == 0 ? 5.3f : 4.5f;
                for (float x : {-columnX, columnX}) {
                    addLocalCollider(ctx, root, {x - 0.08f, 0.18f, columnZ - 0.08f},
                                     {x + 0.08f, 2.6f, columnZ + 0.08f});
                }
            }
            if (i == 3) {
                for (float x : {-3.0f, 3.0f}) {
                    addLocalCollider(ctx, root, {x - 1.6f, 0.2f, -2.82f},
                                     {x + 1.6f, 3.46f, 1.22f});
                }
                addLocalCollider(ctx, root, {-1.0f, 0.2f, 3.2f}, {1.0f, 1.6f, 4.3f});
            }
        }
        {
            const glm::vec3 b = gate_.booth;
            addLocalCollider(ctx, glm::mat4(1.0f), {b.x - 1.2f, 0.0f, b.z + 0.95f}, {b.x + 1.2f, 2.3f, b.z + 1.1f});
            addLocalCollider(ctx, glm::mat4(1.0f), {b.x - 1.2f, 0.0f, b.z - 1.1f}, {b.x - 1.05f, 2.3f, b.z + 1.1f});
            addLocalCollider(ctx, glm::mat4(1.0f), {b.x + 1.05f, 0.0f, b.z - 1.1f}, {b.x + 1.2f, 2.3f, b.z + 1.1f});
            addLocalCollider(ctx, glm::mat4(1.0f), {b.x - 1.2f, 0.0f, b.z - 1.1f}, {b.x - 0.50f, 2.3f, b.z - 0.95f});
            addLocalCollider(ctx, glm::mat4(1.0f), {b.x + 0.50f, 0.0f, b.z - 1.1f}, {b.x + 1.2f, 2.3f, b.z - 0.95f});
        }
        for (const auto& turbine : turbines_) {
            const Placement turbineRoot{turbine.position, turbine.yaw, 1.0f};
            const glm::mat4 root = placementMatrix(farmRoot_) * placementMatrix(turbineRoot);
            addLocalCollider(ctx, root, {-1.8f, 0.0f, -1.8f}, {1.8f, 0.28f, 1.8f});
            addLocalCollider(ctx, root, {-1.05f, 0.28f, -1.05f}, {1.05f, turbine.towerHeight, 1.05f});
        }
        for (const auto& tank : tanks_) {
            const glm::mat4 root = placementMatrix(tank);
            addLocalCollider(ctx, root, {-kTankRadius, 0.0f, -kTankRadius}, {kTankRadius, kTankHeight, kTankRadius + 1.2f});
        }
        for (const auto& tree : groves_) {
            addLocalCollider(ctx, placementMatrix(tree), {-0.3f, 0.0f, -0.3f}, {0.3f, 2.0f, 0.3f});  // trunk only
        }
        {
            // Each sheared slab is boxed over the x range that the shear sweeps.
            const glm::mat4 root = placementMatrix(sculpture_);
            addLocalCollider(ctx, root, {-1.3f, 0.0f, -1.3f}, {1.3f, 0.3f, 1.3f});
            for (const SculptureSlab& slab : kSculptureSlabs) {
                const float top = slab.bottom + slab.height;
                const float xLow = std::min(kSculptureShear * slab.bottom, kSculptureShear * top) - slab.halfWidth;
                const float xHigh = std::max(kSculptureShear * slab.bottom, kSculptureShear * top) + slab.halfWidth;
                addLocalCollider(ctx, root, {xLow, slab.bottom, -slab.halfWidth}, {xHigh, top, slab.halfWidth});
            }
        }
    }

    void addFenceRun(const glm::vec3& start, const glm::vec3& finish) {
        constexpr float kPostSpacing = 6.0f;
        constexpr float kRailThickness = 0.065f;
        const glm::vec3 delta = finish - start;
        const int spans = static_cast<int>(std::ceil(glm::length(delta) / kPostSpacing));
        const glm::vec3 step = delta / static_cast<float>(spans);
        for (int i = 0; i <= spans; ++i) {
            const glm::vec3 position = start + step * static_cast<float>(i);
            bool duplicate = false;
            for (const auto& post : fencePosts_) {
                if (glm::length(post.position - position) < 0.1f) duplicate = true;
            }
            if (!duplicate) fencePosts_.push_back({position, 0.0f, 1.0f});
            if (i == spans) continue;
            const glm::vec3 center = position + step * 0.5f;
            const glm::vec3 size{std::abs(step.x) + kRailThickness, kRailThickness,
                                 std::abs(step.z) + kRailThickness};
            for (float y : {0.65f, 1.30f}) rails_.push_back({center + glm::vec3(0.0f, y, 0.0f), size});
        }
    }

    void buildSiteDetails() {
        fencePosts_.clear();
        rails_.clear();
        const float x = halfWidth_ - kEdgeInset;
        const float z = halfDepth_ - kEdgeInset;
        const float opening = gateWidth_ * 0.5f + 0.55f;
        addFenceRun({-x, 0.0f, z}, {-opening, 0.0f, z});
        addFenceRun({opening, 0.0f, z}, {x, 0.0f, z});
        addFenceRun({-x, 0.0f, -z}, {x, 0.0f, -z});
        addFenceRun({-x, 0.0f, -z}, {-x, 0.0f, z});
        addFenceRun({x, 0.0f, -z}, {x, 0.0f, z});
        constexpr float kMarkingY = 0.045f;
        for (float markZ = halfDepth_ - 5.0f; markZ > 0.0f; markZ -= 6.0f) {
            surfaces_.push_back({{0.0f, kMarkingY, markZ}, {0.14f, 2.2f}, kCream});
        }
    }

    void drawSiteDetails() const {
        for (const auto& post : fencePosts_) {
            glPushMatrix(); applyPlacement(post); drawFencePost(); glPopMatrix();
        }
        for (const auto& rail : rails_) furnitureBox(rail.center, rail.size, kMetal);
    }

    float halfWidth_ = 0.0f;
    float halfDepth_ = 0.0f;
    float gateWidth_ = 0.0f;
    std::vector<Surface> surfaces_;
    std::vector<float> crossRoadZ_;
    std::array<BuildingSite, 4> buildings_{};
    std::vector<Placement> trees_;
    std::vector<Placement> lamps_;
    std::vector<Placement> groves_;
    std::vector<Placement> tanks_;
    std::vector<LampLight> lampLights_;
    GLuint glowTexture_ = 0;
    std::vector<glm::vec3> beacons_;
    RevolvedSurface tankSurface_{};
    Placement sculpture_{};
    GLuint staticList_ = 0;
    Placement bladeExhibit_{};
    Placement solarRoot_{};
    SolarSupports solarSupports_{};
    glm::vec3 vertexMarker_{};
    // Change only this root to move or turn the complete turbine group.
    Placement farmRoot_{{0.0f, 0.0f, 0.0f}, 0.0f, 1.0f};
    std::array<TurbineData, 5> turbines_{};
    TurbineMotion turbineMotion_{};
    SiteMotion siteMotion_{};
    InspectionPath path_{};
    WindParticles particles_{};
    Bird bird_{};
    GateWorks gate_{};
    BuildingDoors doors_{};
    glm::vec3 camera_{0.0f};
    float officeFan_ = 0.0f;
    std::vector<Placement> fencePosts_;
    std::vector<Rail> rails_;
};
}  // namespace team26

CITYLAB_REGISTER_ZONE(team26::WindFarmZone);
