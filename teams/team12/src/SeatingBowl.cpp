#include "Materials.h"
#include "Plaza.h"
#include "Seating.h"
#include "Roof.h"
#include "Textures.h"

#include <algorithm>
#include <cassert>
#include <cmath>
#include <random>
#include <string_view>
#include <glm/gtc/constants.hpp>

namespace team12 {
namespace {

constexpr std::array<glm::vec3, 8> spectatorColors{{
    {0.82f, 0.065f, 0.13f}, {0.57f, 0.025f, 0.09f}, {0.85f, 0.83f, 0.77f},
    {0.14f, 0.20f, 0.29f}, {0.30f, 0.27f, 0.29f},
    {0.81f, 0.60f, 0.46f}, {0.57f, 0.37f, 0.25f}, {0.38f, 0.24f, 0.17f},
}};
constexpr float maxTreadSliceAngle = 0.28f;
constexpr int southAisle = 1;

Footprint accessibleBay(const StadiumLayout& layout);

void registerTread(citylab::Context& ctx, const StadiumLayout& layout,
                   const std::array<glm::vec2, 4>& points, float height) {
    glm::vec2 low = points[0], high = points[0];
    for (const auto point : points) {
        low = glm::min(low, point);
        high = glm::max(high, point);
    }
    // A wedge's axis-aligned SDK collider can reach farther infield than its mesh.
    // Cut those corners back to keep the pitch, runoff and goal reservations walkable.
    struct Bounds {
        glm::vec2 low;
        glm::vec2 high;
    };
    constexpr float walkerMargin = 0.35f;
    const auto halfPitch = layout.pitch.size * 0.5f;
    const glm::vec2 sidelineHalf = halfPitch+glm::vec2{0,layout.sidelineClearance}+glm::vec2{walkerMargin};
    const glm::vec2 goalHalf{halfPitch.x+layout.goalClearance.x+walkerMargin,
                            layout.goalClearance.y*.5f+walkerMargin};
    const auto bay = accessibleBay(layout);
    const float laneCenter = layout.spectatorCorridors[spectatorOpeningIndex(southAisle)].center.x;
    const auto bayHigh = bay.center+bay.size*.5f;
    const auto bayLow = bay.center-bay.size*.5f;
    const std::array<Bounds,3> clearZones{{
        {layout.pitch.center-sidelineHalf,layout.pitch.center+sidelineHalf},
        {layout.pitch.center-goalHalf,layout.pitch.center+goalHalf},
        // Lower-row AABBs overlap the lane-to-bay transition even where the
        // physical seat edge remains behind the floor markings.
        {{glm::mix(laneCenter,bayLow.x,.28f),bayLow.y-.16f},{bayHigh.x+.16f,bayHigh.y+.04f}}
    }};
    std::vector<Bounds> boxes{{low, high}};
    for (const auto& clear : clearZones) {
        const auto clearLow = clear.low, clearHigh = clear.high;
        std::vector<Bounds> remainder;
        const auto add = [&](glm::vec2 lo, glm::vec2 hi) {
            if (lo.x < hi.x && lo.y < hi.y) remainder.push_back({lo, hi});
        };
        for (const auto& box : boxes) {
            const auto cutLow = glm::max(box.low, clearLow);
            const auto cutHigh = glm::min(box.high, clearHigh);
            if (cutLow.x >= cutHigh.x || cutLow.y >= cutHigh.y) {
                remainder.push_back(box);
                continue;
            }
            add(box.low, {cutLow.x, box.high.y});
            add({cutHigh.x, box.low.y}, box.high);
            add({cutLow.x, box.low.y}, {cutHigh.x, cutLow.y});
            add({cutLow.x, cutHigh.y}, {cutHigh.x, box.high.y});
        }
        boxes.swap(remainder);
    }
    const auto origin = layout.stadiumCenter;
    for (const auto& box : boxes) {
        ctx.addCollider({origin.x + box.low.x, 0.0f, origin.z + box.low.y},
                        {origin.x + box.high.x, height, origin.z + box.high.y});
    }
}

struct DeckProfile {
    float front, back, base, crest;
    float crowdSamplingOffset; // Keep the original angular distribution and RNG sequence.
};

// The 48-sided inner wall starts at offset 6.86 m and loses up to
// 0.12 m at chord midpoints. Align all crests with the lower deck,
// translating both edges equally to retain each tier's pan depth.
constexpr float rearLimit = 6.30f;
constexpr std::array<DeckProfile,3> deckProfiles{{
    {.16f,rearLimit,.58f,4.52f,0.f},
    {rearLimit-4.80f,rearLimit,6.50f,11.40f,7.15f-rearLimit},
    {rearLimit-4.47f,rearLimit,12.70f,18.05f,7.62f-rearLimit},
}};

constexpr int atlasWidth = 1024;
constexpr int atlasHeight = 512;
constexpr int tileHeight = 168;
constexpr int tilePadding = 3;
constexpr int seatRows = 8;
constexpr int fasciaSegments = 12;
constexpr float corridorFloor = .021f;
constexpr float firstStairDistance = -1.25f;
constexpr float stairLaneEdge = .25f;
constexpr float panDepth = .62f;
constexpr float panUvDepth = .20f;
constexpr int seatColumns = 128;

bool hasAisle(float u) {
    return u < .027f || u > .973f || std::abs(u-.145f) < .017f || std::abs(u-.855f) < .017f;
}

bool hasDoor(float u, float v) {
    const bool nearDoor = std::min(std::abs(u-.145f),std::abs(u-.855f)) < .027f;
    return nearDoor && v > .18f && v < .38f;
}

GLuint makeSeatAtlas(citylab::Context& ctx) {
    const std::array<std::string_view,3> titles{"M@NCHEN","BAYERN","FC"};
    std::vector<unsigned char> pixels(atlasWidth*atlasHeight*4,255);
    for (int y = 0; y < atlasHeight; ++y) {
        const int deck = std::min(y/tileHeight,2);
        const auto text = titles[deck];
        const float v = std::clamp(float(y-deck*tileHeight-tilePadding)/(tileHeight-2*tilePadding-1),0.f,1.f);
        const int cellWidth = 12;
        const int cellHeight = 16;
        const int left = (atlasWidth-int(6*text.size()-1)*cellWidth)/2;
        const int letterY = int(v*(tileHeight-2*tilePadding-1)) - 26;
        for (int x = 0; x < atlasWidth; ++x) {
            const float u = (x+.5f)/atlasWidth;
            const int letterX = x-left;
            bool lettering = false;
            if (letterX >= 0 && letterX < int(6*text.size()-1)*cellWidth &&
                letterY >= 0 && letterY < 7*cellHeight) {
                const auto glyph = stadiumGlyph(text[letterX/(6*cellWidth)]);
                const int column = (letterX/cellWidth)%6;
                lettering = column < 5 && (glyph[6-letterY/cellHeight] & (16u >> column));
            }
            const float row = v*seatRows-std::floor(v*seatRows);
            const int cushion = x%(atlasWidth/seatColumns);
            const bool edge = cushion == 0 || cushion == 7 || row < .18f;
            glm::vec3 color = lettering ? glm::vec3{.93f,.93f,.90f} : glm::vec3{.78f,.064f,.113f};
            color *= edge ? .46f : .91f + .07f*row;
            if (hasAisle(u)) color = row < .17f ? glm::vec3{.39f,.050f,.056f} : glm::vec3{.68f,.108f,.13f};
            if (hasDoor(u,v)) {
                const bool frame = v < .201f || v > .358f ||
                    std::min(std::abs(u-.145f),std::abs(u-.855f)) > .022f;
                color = frame ? glm::vec3{.82f,.092f,.12f} : glm::vec3{.07f,.037f,.043f};
            }
            const auto offset = 4*(y*atlasWidth+x);
            for (int channel = 0; channel < 3; ++channel) {
                pixels[offset+channel] = static_cast<unsigned char>(255.f*color[channel]+.5f);
            }
        }
    }
    return ctx.createTexture(atlasWidth,atlasHeight,pixels.data(),{false,true,false});
}

RowSpans grandstandSpans(const StadiumLayout& layout, int tier, int sector) {
    constexpr float quarter = glm::half_pi<float>();
    const auto& deck = deckProfiles[tier];
    const auto middle = layout.innerSize*.5f+glm::vec2{(deck.front+deck.back)*.5f};
    return tier == 0 ? seatingSpans(layout,sector,middle,deck.back-deck.front)
                     : RowSpans{{{sector*quarter,(sector+1)*quarter},{}}};
}

int stripSegments(RowSpan span, glm::vec2 inner, bool coarse) {
    const float length = (span.end-span.start)*glm::length(inner)*.72f;
    return std::max(3,int(std::ceil(length/(coarse ? 9.f : 5.f))));
}

float segmentAngle(RowSpan span, int index, int segments) {
    return glm::mix(span.start,span.end,float(index)/segments);
}

float deckUv(int tier, float v) {
    return (tier*tileHeight+tilePadding+.5f+v*(tileHeight-2*tilePadding-1))/atlasHeight;
}

void buildGrandstandSector(GrandstandTier& tier, const StadiumLayout& layout, int tierIndex, int sector) {
    constexpr float quarter = glm::half_pi<float>();
    const auto& profile = deckProfiles[tierIndex];
    const auto inner = layout.innerSize*.5f;
    const auto radii = [&](float offset) { return inner+glm::vec2{offset}; };
    const auto center = ovalPoint(radii((profile.front+profile.back)*.5f),(sector+.5f)*quarter);
    const glm::vec3 origin{center.x,0,center.y};
    auto& stand = tier.sectors.emplace_back();
    stand.origin = origin;
    tier.base = profile.base;
    const auto pointOnStrip = [&](float angle,float offset,float y) {
        const auto p = ovalPoint(radii(offset),angle);
        return glm::vec3{p.x,y,p.y}-origin;
    };
    const float depth = (profile.back-profile.front)/seatRows;
    const float rise = (profile.crest-profile.base)/seatRows;
    for (const auto span : grandstandSpans(layout,tierIndex,sector)) {
        if (span.end <= span.start) continue;
        for (std::size_t level = 0; level < stand.strips.size(); ++level) {
            auto& mesh = stand.strips[level];
            const int segments = stripSegments(span,inner,level != 0);
            if (tierIndex == 0) {
                auto& concrete = stand.lowerWalls[level];
                const float ground = -tier.base;
                const float crest = profile.crest-tier.base;
                for (int i = 0; i < segments; ++i) {
                    const float a = segmentAngle(span,i,segments);
                    const float b = segmentAngle(span,i+1,segments);
                    addQuad(concrete,pointOnStrip(a,profile.front,ground),
                            pointOnStrip(b,profile.front,ground),pointOnStrip(b,profile.front,0.f),
                            pointOnStrip(a,profile.front,0.f));
                    addQuad(concrete,pointOnStrip(b,profile.back,ground),
                            pointOnStrip(a,profile.back,ground),pointOnStrip(a,profile.back,crest),
                            pointOnStrip(b,profile.back,crest));
                }
                // Follow the seat profile beside each opening without spanning the passage.
                const auto cheeks = [&](float front, float back, float bottom, float top) {
                    addQuad(concrete,pointOnStrip(span.start,front,ground),
                            pointOnStrip(span.start,front,bottom),pointOnStrip(span.start,back,top),
                            pointOnStrip(span.start,back,ground));
                    addQuad(concrete,pointOnStrip(span.end,front,bottom),
                            pointOnStrip(span.end,front,ground),pointOnStrip(span.end,back,ground),
                            pointOnStrip(span.end,back,top));
                };
                for (int row = 0; row < seatRows; ++row) {
                    const float front = profile.front+row*depth;
                    const float hinge = front+panDepth*depth;
                    cheeks(front,hinge,row*rise,row*rise);
                    cheeks(hinge,front+depth,row*rise,(row+1)*rise);
                }
            }
            for (int i = 0; i < segments; ++i) {
                const float a = segmentAngle(span,i,segments);
                const float b = segmentAngle(span,i+1,segments);
                const float u = a/quarter-sector, nextU = b/quarter-sector;
                const auto panel = [&](float front, float back, float bottom, float top,
                                       float v0, float v1) {
                    const auto low = pointOnStrip(a,front,bottom);
                    const auto nextLow = pointOnStrip(b,front,bottom);
                    const auto high = pointOnStrip(a,back,top);
                    const auto nextHigh = pointOnStrip(b,back,top);
                    const auto n = glm::normalize(glm::cross(nextLow-low,high-low));
                    addSmoothTriangle(mesh,{low,n,{u,v0}},{nextLow,n,{nextU,v0}},{nextHigh,n,{nextU,v1}});
                    addSmoothTriangle(mesh,{low,n,{u,v0}},{nextHigh,n,{nextU,v1}},{high,n,{u,v1}});
                };
                for (int row = 0; row < seatRows; ++row) {
                    const float front = profile.front+row*depth;
                    const float hinge = front+panDepth*depth;
                    const float bottom = deckUv(tierIndex,float(row)/seatRows);
                    const float fold = deckUv(tierIndex,(row+panUvDepth)/seatRows);
                    const float top = deckUv(tierIndex,float(row+1)/seatRows);
                    panel(front,hinge,row*rise,row*rise,bottom,fold);
                    panel(hinge,front+depth,row*rise,(row+1)*rise,fold,top);
                }
            }
        }
    }
    if (tierIndex == 0) return;
    const auto& below = deckProfiles[tierIndex-1];
    const auto point = [&](float angle,float y,float inset = 0.f) {
        const auto p = ovalPoint(radii(profile.front-inset),angle);
        return glm::vec3{p.x,y,p.y}-origin;
    };
    constexpr float fasciaDepth = .86f;
    for (int i = 0; i < fasciaSegments; ++i) {
        const float a = (sector+float(i)/fasciaSegments)*quarter;
        const float b = (sector+float(i+1)/fasciaSegments)*quarter;
        const float soffitBack = below.crest-tier.base;
        addQuad(stand.fascia,point(a,-fasciaDepth),point(b,-fasciaDepth),point(b,.08f),point(a,.08f));
        addQuad(stand.soffit,point(b,-fasciaDepth),point(a,-fasciaDepth),
                point(a,soffitBack,profile.front-below.back),point(b,soffitBack,profile.front-below.back));
    }
    for (float slot : {.25f,.75f}) {
        const float centerAngle = (sector+slot)*quarter;
        const auto position = [&](float angularOffset,float y,float depth) {
            return point(centerAngle+angularOffset,y,depth);
        };
        addAdvertText(stand.fasciaWords,position,"ALLIANZ",.20f,.52f,-.37f,.14f);
    }
}

void drawGrandstand(const SeatingBowl& bowl, bool coarse) {
    const ScopedMaterial finish{semiGloss};
    for (const auto& tier : bowl.grandstand) {
        const ScopedMatrix deck;
        glTranslatef(0,tier.base,0);
        for (const auto& stand : tier.sectors) {
            const ScopedMatrix sector;
            glTranslatef(stand.origin.x,0,stand.origin.z);
            if (!stand.lowerWalls[coarse].empty()) {
                const ScopedMaterial concrete{matte};
                drawMesh(stand.lowerWalls[coarse],palette::concrete);
            }
            drawTexturedMesh(stand.strips[coarse],palette::facadeRed,bowl.seatAtlas);
            drawMesh(stand.soffit,{.092f,.105f,.134f});
            drawMesh(stand.fascia,{.024f,.18f,.59f});
            drawAdvert(stand.fasciaWords,bowl.adverts,{.92f,.96f,1.f});
        }
    }
}

void addSpectators(SeatingBowl& bowl, const StadiumLayout& layout, int tier, int sector,
                   std::mt19937& random) {
    constexpr float quarter = glm::half_pi<float>();
    const auto& deck = deckProfiles[tier];
    const auto inner = layout.innerSize*.5f;
    for (const auto span : grandstandSpans(layout,tier,sector)) {
        if (span.end <= span.start) continue;
        const int rows = tier == 0 ? 6 : 5;
        for (int row = 0; row < rows; ++row) {
            const float v = (row+.6f)/rows;
            const auto radii = inner+glm::vec2{glm::mix(deck.front,deck.back,v)+deck.crowdSamplingOffset-.11f};
            const float spacing = tier == 0 ? 5.2f : 5.f;
            const int count = int(std::round((span.end-span.start)*(radii.x+radii.y)*.5f/spacing));
            for (int i = 0; i < count; ++i) {
                const float jitter = std::uniform_real_distribution<float>(-.32f,.32f)(random);
                const float angle = glm::mix(span.start,span.end,(i+.5f+jitter)/count);
                const float u = angle/quarter-sector;
                if (hasAisle(u) || hasDoor(u,v)) continue;
                const int seatRow = std::min(int(v*seatRows),seatRows-1);
                const float panCenter = (seatRow+panDepth*.52f)/seatRows;
                const auto seatRadii = inner+glm::vec2{glm::mix(deck.front,deck.back,panCenter)};
                const float floor = glm::mix(deck.base,deck.crest,float(seatRow)/seatRows);
                const float size = std::uniform_real_distribution<float>(.82f,1.12f)(random);
                const int color = std::uniform_int_distribution<int>(0,7)(random);
                for (std::size_t level = 0; level < bowl.spectators.size(); ++level) {
                    const int segments = stripSegments(span,inner,level != 0);
                    const float position = (angle-span.start)/(span.end-span.start)*segments;
                    const int index = std::min(int(position),segments-1);
                    const auto a = ovalPoint(seatRadii,segmentAngle(span,index,segments));
                    const auto b = ovalPoint(seatRadii,segmentAngle(span,index+1,segments));
                    const auto point = glm::mix(a,b,position-index);
                    const auto tangent = glm::normalize(b-a);
                    const auto vertex = [&](float offset, float y) {
                        const auto p = point+offset*tangent;
                        return glm::vec3{p.x,floor+y,p.y};
                    };
                    auto& mesh = bowl.spectators[level][color];
                    addQuad(mesh,vertex(-.18f*size,.02f),vertex(.18f*size,.02f),
                            vertex(.21f*size,.54f*size),vertex(-.21f*size,.54f*size));
                }
            }
        }
    }
}

// Retain the stepped lower collision floor independently of the continuous seat skin.
void registerBowlRow(const StadiumLayout& layout, int tierIndex, int rowIndex, int sector,
                     citylab::Context& ctx) {
    const auto& tier = layout.lowerTreadGroups[tierIndex];
    const auto radii = tier.firstRowRadii+glm::vec2{rowIndex*tier.rowDepth};
    const auto inner = radii-glm::vec2{tier.rowDepth*.5f};
    const auto outer = radii+glm::vec2{tier.rowDepth*.5f};
    const float tread = tier.firstRowHeight+rowIndex*tier.risePerRow-seatHeight;
    for (const auto span : seatingSpans(layout,sector,radii,tier.rowDepth)) {
        if (span.end <= span.start) continue;
        const int segments = static_cast<int>(std::ceil((span.end - span.start) / (tierIndex == 0 ? maxTreadSliceAngle : 0.22f)));
        const auto angle = [&](int i) { return span.start + (span.end - span.start) * i / segments; };
        const auto outlineOf = [&](int first, int last) -> std::array<glm::vec2, 4> {
            const float a = angle(first), b = angle(last);
            return {ovalPoint(outer, a), ovalPoint(inner, a), ovalPoint(inner, b), ovalPoint(outer, b)};
        };
        const auto concourseClearance = layout.outerSize * 0.5f + glm::vec2{2.55f};
        for (int i = 0; i < segments; ++i) {
            const auto outline = outlineOf(i, i + 1);
            if (i % 2 == 0) {
                const int end = std::min(i + 2, segments);
                const auto merged = outlineOf(i, end);
                glm::vec2 farthest{0.0f};
                for (const auto point : merged) farthest = glm::max(farthest, glm::abs(point));
                const auto extent = farthest / concourseClearance;
                // A wide axis-aligned pair can protrude through the shell into the walkway.
                if (end == i + 2 && glm::dot(extent, extent) > 1.0f) {
                    registerTread(ctx, layout, outline, tread);
                    registerTread(ctx, layout, outlineOf(i + 1, end), tread);
                } else {
                    registerTread(ctx, layout, merged, tread);
                }
            }
        }
    }
}
// The stair takes one side of the 4 m aisle, leaving a continuous ground-level lane.
void addRailBeam(SeatingBowl& bowl, glm::vec3 a, glm::vec3 b, glm::vec3 across, float width,
                 bool capStart = false, bool capEnd = false) {
    const auto halfSide = width*.5f*across;
    const auto halfFace = width*.5f*glm::normalize(glm::cross(b-a,across));
    const std::array<glm::vec3,4> section{
        -halfSide-halfFace,halfSide-halfFace,halfSide+halfFace,-halfSide+halfFace};
    for (std::size_t i = 0; i < section.size(); ++i) {
        const auto first = section[i], next = section[(i+1)%section.size()];
        bowl.railFaces.push_back({a+first,a+next,b+next,b+first});
    }
    if (capStart) bowl.railFaces.push_back({a+section[3],a+section[2],a+section[1],a+section[0]});
    if (capEnd) bowl.railFaces.push_back({b+section[0],b+section[1],b+section[2],b+section[3]});
}

void drawStairRails(const SeatingBowl& bowl) {
    const ScopedMaterial finish{semiGloss};
    const auto normal = [](const auto& face) {
        return glm::normalize(glm::cross(face[1]-face[0],face[3]-face[0]));
    };
    if (showingNormals()) {
        for (const auto& face : bowl.railFaces)
            drawFaceNormal((face[0]+face[2])*.5f,normal(face));
        return;
    }
    glColor3f(.24f,.27f,.30f);
    glBegin(GL_QUADS);
    for (const auto& face : bowl.railFaces) {
        const auto n = normal(face);
        glNormal3fv(&n.x);
        for (const auto& position : face) glVertex3fv(&position.x);
    }
    glEnd();
}

void buildStairs(SeatingBowl& bowl, const StadiumLayout& layout, citylab::Context& ctx) {

    const auto inner = layout.innerSize * 0.5f;
    for (int aisle = 0; aisle < seatingSectors; ++aisle) {
        const auto corridor = layout.spectatorCorridors[spectatorOpeningIndex(aisle)].size;
        const float stairOuterEdge = std::min(corridor.x, corridor.y) * 0.5f + stairOverlap;
        const float angle = aisle * glm::half_pi<float>();
        const glm::vec2 outward{std::round(std::cos(angle)), std::round(std::sin(angle))};
        const glm::vec2 across{-outward.y, outward.x};
        const auto foot = ovalPoint(inner, angle);
        const auto point = [&](float depth, float side) {
            return foot + outward * depth + across * side;
        };
        const auto railPoint = [&](float depth, float y, float side) {
            const auto p = point(depth, side);
            return glm::vec3{p.x, y, p.y};
        };
        constexpr float railInset = .065f;
        const float laneRail = stairLaneEdge+railInset;
        const float standRail = stairOuterEdge-railInset;
        const auto railAcross = glm::vec3{across.x,0,across.y};
        float start = firstStairDistance;
        float base = 0.0f;
        for (const float side : {laneRail,standRail}) {
            addRailBeam(bowl,railPoint(start+.05f,0,side),
                        railPoint(start+.05f,1.02f,side),railAcross,.055f);
        }
        for (const auto& tier : layout.lowerTreadGroups) {
            for (int row = 0; row < tier.rows; ++row) {
                const float landing = tier.firstRowRadii.x - inner.x + (row + 0.5f) * tier.rowDepth;
                const float height = tier.firstRowHeight + row * tier.risePerRow - seatHeight;
                constexpr float maxRiser = 0.30f;
                const int count = static_cast<int>(std::ceil((height - base) / maxRiser));
                const float run = (landing - start) / count;
                const float rise = (height - base) / count;
                for (int step = 0; step < count; ++step) {
                    const float a = start + run * step, b = a + run;
                    const float top = base + rise * (step + 1);
                    const std::array<glm::vec2, 4> outline{
                        point(a, stairLaneEdge), point(a, stairOuterEdge),
                        point(b, stairOuterEdge), point(b, stairLaneEdge)};
                    const auto v = [&](int i, float y) { return glm::vec3{outline[i].x, y, outline[i].y}; };
                    const float previous = top - rise;
                    addQuad(bowl.stairs, v(0,top), v(1,top), v(2,top), v(3,top));
                    addQuad(bowl.stairs, v(0,previous), v(1,previous), v(1,top), v(0,top));
                    addQuad(bowl.stairs, v(3,0), v(0,0), v(0,top), v(3,top));
                    addQuad(bowl.stairs, v(1,0), v(2,0), v(2,top), v(1,top));
                    const auto stripe = [&](Mesh& mesh, float lo, float hi, float offset, float width) {
                        addQuad(mesh,railPoint(a+offset,top+.004f,lo),
                                railPoint(a+offset,top+.004f,hi),
                                railPoint(a+offset+width,top+.004f,hi),
                                railPoint(a+offset+width,top+.004f,lo));
                    };
                    stripe(bowl.stairNosings,stairLaneEdge+.08f,stairOuterEdge-.08f,.012f,.056f);
                    stripe(bowl.treadLights,stairLaneEdge+.11f,stairLaneEdge+.31f,.078f,.027f);
                    registerTread(ctx, layout, outline, top);
                }
                const bool first = start == firstStairDistance;
                const bool last = &tier == &layout.lowerTreadGroups.back() && row == tier.rows-1;
                for (const float side : {laneRail,standRail}) {
                    addRailBeam(bowl,railPoint(start,base+1.02f,side),
                                railPoint(landing,height+1.02f,side),railAcross,.048f,first,last);
                    if (row%2 == 1 || row == tier.rows-1) {
                        addRailBeam(bowl,railPoint(landing-.035f,height,side),
                                    railPoint(landing-.035f,height+1.02f,side),railAcross,.055f);
                    }
                }
                addRailBeam(bowl,railPoint(start,base+.52f,laneRail),
                            railPoint(landing,height+.52f,laneRail),railAcross,.032f,first,last);
                start = landing;
                base = height;
            }
        }
        addQuad(bowl.stairs,railPoint(start,0.f,stairOuterEdge),
                railPoint(start,0.f,stairLaneEdge),railPoint(start,base,stairLaneEdge),
                railPoint(start,base,stairOuterEdge));
    }
}

Footprint accessibleBay(const StadiumLayout& layout) {
    const auto& corridor = layout.spectatorCorridors[spectatorOpeningIndex(southAisle)];
    const float inside = corridor.center.y-corridor.size.y*.5f;
    const float edge = corridor.center.x+corridor.size.x*.5f-.06f;
    constexpr glm::vec2 size{4.20f,3.0f};
    const float seatEdge = inside + deckProfiles.front().front;
    return {{edge+size.x*.5f,seatEdge-.58f-size.y*.5f},size};
}

glm::vec2 companionSeat(const Footprint& bay) {
    return bay.center + glm::vec2{1.35f,1.10f};
}

void signAt(GLuint texture, Wayfinding label, glm::vec3 center, float yaw,
            float width, float height) {
    const ScopedMatrix frame;
    glTranslatef(center.x,center.y,center.z);
    glRotatef(yaw,0.f,1.f,0.f);
    drawWayfinding(texture,label,{0,0,0},width,height,false);
}

}  // namespace

void registerSpectatorCirculation(const StadiumLayout& layout, citylab::Context& ctx) {
    const auto center = companionSeat(accessibleBay(layout));
    const float yaw = glm::radians(layout.stadiumYawDegrees);
    const float c = std::cos(yaw), s = std::sin(yaw);
    const glm::mat2 rotation{{c,-s},{s,c}};
    const auto point = rotation*center;
    const auto half = glm::abs(rotation[0])*.55f+glm::abs(rotation[1])*.22f;
    const auto p = layout.stadiumCenter+glm::vec3{point.x,0.f,point.y};
    ctx.addCollider(p+glm::vec3{-half.x,0,-half.y},p+glm::vec3{half.x,.86f,half.y});
}

void drawSpectatorCirculation(const StadiumLayout& layout, GLuint paving) {
    for (int aisle = 0; aisle < seatingSectors; ++aisle) {
        const float angle = aisle*glm::half_pi<float>();
        const glm::vec2 outward{std::round(std::cos(angle)),std::round(std::sin(angle))};
        const glm::vec2 across{-outward.y,outward.x};
        const auto& corridor = layout.spectatorCorridors[spectatorOpeningIndex(aisle)];
        const float length = glm::dot(corridor.size,glm::abs(outward));
        const float half = glm::dot(corridor.size,glm::abs(across))*.5f;
        const float laneMin = -half+.06f, laneMax = stairLaneEdge-.14f;
        const auto low = corridor.center+outward*(firstStairDistance-length*.5f-.15f) + across*laneMin;
        const auto high = corridor.center+outward*(length*.5f+.01f) + across*laneMax;
        drawTiledGround({(low+high)*.5f,glm::abs(high-low)},corridorFloor,
                        palette::paving,paving,2.f,2.4f);
    }

    const auto bay = accessibleBay(layout);
    drawPaving(bay,corridorFloor,{.17f,.25f,.31f});
    // Two open-front wheelchair positions and a separate companion perch.
    for (float offset : {-.89f,.18f}) {
        const auto p = bay.center+glm::vec2{offset,.50f};
        for (float side : {-1.f,1.f}) {
            drawPaving({p+glm::vec2{side*.47f,0},{.047f,1.45f}},corridorFloor+.003f,
                       {.81f,.82f,.81f});
        }
        drawPaving({p+glm::vec2{0,.725f},{.98f,.047f}},corridorFloor+.003f,{.81f,.82f,.81f});
    }
    const auto seat = companionSeat(bay);
    const ScopedMaterial finish{semiGloss};
    for (float side : {-1.f,1.f}) {
        drawBox({seat.x+side*.41f,.23f,seat.y},{.08f,.42f,.34f},palette::steel);
        drawBox({seat.x+side*.41f,.625f,seat.y+.15f},{.055f,.32f,.048f},palette::steel);
    }
    drawBox({seat.x,.456f,seat.y},{1.10f,.068f,.44f},{.47f,.20f,.105f});
    drawBox({seat.x,.72f,seat.y+.16f},{1.10f,.28f,.09f},plazaPalette::graphite);
}

void drawSpectatorSigns(const StadiumLayout& layout, GLuint wayfinding) {
    if (showingNormals()) return;
    const auto outer = layout.outerSize*.5f;
    for (int aisle = 0; aisle < seatingSectors; ++aisle) {
        const auto& opening = layout.shellOpenings[spectatorOpeningIndex(aisle)];
        const float yaw = 90.f-glm::degrees(opening.angle);
        const auto front = ovalPoint(outer,opening.angle);
        const auto inner = ovalPoint(outer-glm::vec2{1.025f},opening.angle);
        const float height = opening.clearHeight+.206f;
        const auto inbound = static_cast<Wayfinding>(int(Wayfinding::EastSections)+aisle);
        const auto outbound = static_cast<Wayfinding>(int(Wayfinding::EastExit)+aisle);
        signAt(wayfinding,inbound,{front.x,height,front.y},yaw,2.30f,.29f);
        signAt(wayfinding,outbound,{inner.x,height,inner.y},yaw+180.f,1.94f,.29f);
    }

    // Sample the middle of a fascia chord, so even the narrow upper plaques
    // sit flush and keep clear of the seat skin and outer backing wall.
    constexpr float quarter = glm::half_pi<float>();
    for (int tier = 1; tier < static_cast<int>(deckProfiles.size()); ++tier) {
        const auto& deck = deckProfiles[tier];
        const auto radii = layout.innerSize*.5f+glm::vec2{deck.front};
        for (int sector = 0; sector < seatingSectors; ++sector) {
            const float angle = (sector+.5f)*quarter;
            const auto a = ovalPoint(radii,angle);
            const auto b = ovalPoint(radii,angle+quarter/fasciaSegments);
            const auto tangent = glm::normalize(b-a);
            const glm::vec2 inward{-tangent.y,tangent.x};
            const auto center = (a+b)*.5f+.024f*inward;
            const float yaw = glm::degrees(std::atan2(inward.x,inward.y));
            const auto label = static_cast<Wayfinding>(int(Wayfinding::Section201)
                                                        +(tier-1)*seatingSectors+sector);
            signAt(wayfinding,label,{center.x,deck.base-.37f,center.y},yaw,1.14f,.38f);
        }
    }
    const auto seat = companionSeat(accessibleBay(layout));
    signAt(wayfinding,Wayfinding::AccessibleView,
           {seat.x,.72f,seat.y+.113f},180.f,1.08f,.25f);
}

SeatingBowl makeSeatingBowl(const StadiumLayout& layout, citylab::Context& ctx, GLuint adverts) {
    SeatingBowl bowl;
    bowl.adverts = adverts;
    std::mt19937 random{1203};
    bowl.seatAtlas = makeSeatAtlas(ctx);
    for (int tier = 0; tier < static_cast<int>(layout.lowerTreadGroups.size()); ++tier) {
        for (int sector = 0; sector < seatingSectors; ++sector) {
            for (int row = 0; row < layout.lowerTreadGroups[tier].rows; ++row) {
                registerBowlRow(layout,tier,row,sector,ctx);
            }
        }
    }
    for (int tier = 0; tier < static_cast<int>(bowl.grandstand.size()); ++tier) {
        for (int sector = 0; sector < seatingSectors; ++sector) {
            buildGrandstandSector(bowl.grandstand[tier],layout,tier,sector);
            addSpectators(bowl,layout,tier,sector,random);
        }
    }
    buildStairs(bowl, layout, ctx);
    [[maybe_unused]] std::size_t vertices = 3*bowl.stairs.size()+4*bowl.railFaces.size();
    for (const auto& tier : bowl.grandstand)
        for (const auto& sector : tier.sectors)
            vertices += 3 * (sector.strips[0].size()+sector.lowerWalls[0].size()+sector.fascia.size()
                             +sector.soffit.size()+sector.fasciaWords.size());
    vertices += 3*(bowl.stairNosings.size()+bowl.treadLights.size());
    for (const auto& mesh : bowl.spectators.front()) vertices += 3 * mesh.size();
    assert(vertices <= vertexBudget::seating);
    return bowl;
}

void drawSeatingBowl(const SeatingBowl& bowl, bool coarseStrips) {
    drawMesh(bowl.stairs, palette::concrete);
    drawMesh(bowl.stairNosings,{.12f,.135f,.15f});
    drawStairRails(bowl);
    drawGrandstand(bowl,coarseStrips);
}

void drawTreadLights(const SeatingBowl& bowl) {
    drawMesh(bowl.treadLights,{.48f,.39f,.25f});
}

void drawSpectators(const SeatingBowl& bowl, bool coarseStrips) {
    const auto& crowd = bowl.spectators[coarseStrips];
    for (std::size_t i = 0; i < crowd.size(); ++i) {
        drawMesh(crowd[i],spectatorColors[i]);
    }
}

}  // namespace team12
