#include "Materials.h"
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
    const std::array<glm::vec2, 2> clearHalfSizes{{
        halfPitch + glm::vec2{0.0f, layout.sidelineClearance} + glm::vec2{walkerMargin},
        {halfPitch.x + layout.goalClearance.x + walkerMargin,
         layout.goalClearance.y * 0.5f + walkerMargin},
    }};
    std::vector<Bounds> boxes{{low, high}};
    for (const auto halfSize : clearHalfSizes) {
        const auto clearLow = layout.pitch.center - halfSize;
        const auto clearHigh = layout.pitch.center + halfSize;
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

constexpr int highestWalkableTier = 2;
constexpr int northWestSector = 2;
constexpr float bridgeCenterX = -3.70f;
constexpr float bridgeHalfWidth = .825f;

RowSpan upperAisle(const StadiumLayout& layout, int tier) {
    const float frontRadius = layout.innerSize.x*.5f+deckProfiles[tier].front;
    const float center = 3.f*glm::half_pi<float>()+std::asin(bridgeCenterX/frontRadius);
    const float half = 1.07f/frontRadius;
    return {center-half,center+half};
}

constexpr int atlasWidth = 1024;
constexpr int atlasHeight = 512;
constexpr int tileHeight = 168;
constexpr int tilePadding = 3;
constexpr int seatRows = 8;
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
    if (tier == 0) return seatingSpans(layout,sector,middle,deck.back-deck.front);
    if (tier <= highestWalkableTier && sector == northWestSector) {
        const auto aisle = upperAisle(layout,tier);
        return {{{sector*quarter,aisle.start},{aisle.end,(sector+1)*quarter}}};
    }
    return {{{sector*quarter,(sector+1)*quarter},{}}};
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
        for (std::size_t level = 0; level < stand.pans.size(); ++level) {
            auto& pans = stand.pans[level];
            auto& risers = stand.risers[level];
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
            for (int row = 0; row < seatRows; ++row) {
                const float front = profile.front+row*depth;
                const float hinge = front+panDepth*depth;
                const float floor = row*rise;
                const float bottom = deckUv(tierIndex,float(row)/seatRows);
                const float fold = deckUv(tierIndex,(row+panUvDepth)/seatRows);
                const float top = deckUv(tierIndex,float(row+1)/seatRows);
                constexpr glm::vec3 up{0,1,0};
                // Each pan is horizontal, with identical joint normals and
                // UVs on both sides of each angular boundary.
                for (int i = segments; i >= 0; --i) {
                    const float angle = segmentAngle(span,i,segments);
                    const float u = angle/quarter-sector;
                    pans.vertices.push_back({pointOnStrip(angle,front,floor),up,{u,bottom}});
                    pans.vertices.push_back({pointOnStrip(angle,hinge,floor),up,{u,fold}});
                }
                pans.endStrip();
                for (int i = 0; i < segments; ++i) {
                    const float a = segmentAngle(span,i,segments);
                    const float b = segmentAngle(span,i+1,segments);
                    const float u = a/quarter-sector, nextU = b/quarter-sector;
                    const auto low = pointOnStrip(a,hinge,floor);
                    const auto nextLow = pointOnStrip(b,hinge,floor);
                    const auto high = pointOnStrip(a,front+depth,(row+1)*rise);
                    const auto nextHigh = pointOnStrip(b,front+depth,(row+1)*rise);
                    const auto n = glm::normalize(glm::cross(nextLow-low,high-low));
                    // The riser follows two different ellipse radii. Keep its
                    // original triangle diagonal and per-segment normal.
                    addSmoothTriangle(risers,{low,n,{u,fold}},{nextLow,n,{nextU,fold}},
                                      {nextHigh,n,{nextU,top}});
                    addSmoothTriangle(risers,{low,n,{u,fold}},{nextHigh,n,{nextU,top}},{high,n,{u,top}});
                }
            }
        }
    }
    if (tierIndex == 0) return;
    const auto& below = deckProfiles[tierIndex-1];
    constexpr int fasciaSegments = 12;
    const auto point = [&](float angle,float y,float inset = 0.f) {
        const auto p = ovalPoint(radii(profile.front-inset),angle);
        return glm::vec3{p.x,y,p.y}-origin;
    };
    constexpr float fasciaDepth = .86f;
    const auto band = [&](float a,float b) {
        if (b <= a) return;
        const float soffitBack = below.crest-tier.base;
        addQuad(stand.fascia,point(a,-fasciaDepth),point(b,-fasciaDepth),point(b,.08f),point(a,.08f));
        addQuad(stand.soffit,point(b,-fasciaDepth),point(a,-fasciaDepth),
                point(a,soffitBack,profile.front-below.back),point(b,soffitBack,profile.front-below.back));
    };
    for (int i = 0; i < fasciaSegments; ++i) {
        const float a = (sector+float(i)/fasciaSegments)*quarter;
        const float b = (sector+float(i+1)/fasciaSegments)*quarter;
        if (tierIndex <= highestWalkableTier && sector == northWestSector) {
            const auto aisle = upperAisle(layout,tierIndex);
            band(a,std::min(b,aisle.start));
            band(std::max(a,aisle.end),b);
        } else band(a,b);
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
            drawTexturedMesh(stand.pans[coarse],stand.risers[coarse],palette::facadeRed,bowl.seatAtlas);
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
void buildStairs(SeatingBowl& bowl, const StadiumLayout& layout, citylab::Context& ctx) {
    constexpr float stairSide = 0.25f;
    constexpr float firstDistance = -1.25f;
    const auto inner = layout.innerSize * 0.5f;
    for (int aisle = 0; aisle < seatingSectors; ++aisle) {
        const auto corridor = layout.spectatorCorridors[aisle].size;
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
        float start = firstDistance;
        float base = 0.0f;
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
                        point(a, stairSide), point(a, stairOuterEdge),
                        point(b, stairOuterEdge), point(b, stairSide)};
                    const auto v = [&](int i, float y) { return glm::vec3{outline[i].x, y, outline[i].y}; };
                    const float previous = top - rise;
                    addQuad(bowl.stairs, v(0,top), v(1,top), v(2,top), v(3,top));
                    addQuad(bowl.stairs, v(0,previous), v(1,previous), v(1,top), v(0,top));
                    addQuad(bowl.stairs, v(3,0), v(0,0), v(0,top), v(3,top));
                    addQuad(bowl.stairs, v(1,0), v(2,0), v(2,top), v(1,top));
                    registerTread(ctx, layout, outline, top);
                }
                addQuad(bowl.rails, railPoint(start, base + 0.87f, stairSide),
                        railPoint(landing, height + 0.87f, stairSide),
                        railPoint(landing, height + 0.94f, stairSide),
                        railPoint(start, base + 0.94f, stairSide));
                addQuad(bowl.rails, railPoint(landing - 0.06f, height, stairSide),
                        railPoint(landing, height, stairSide),
                        railPoint(landing, height + 0.9f, stairSide),
                        railPoint(landing - 0.06f, height + 0.9f, stairSide));
                start = landing;
                base = height;
            }
        }
        addQuad(bowl.stairs,railPoint(start,0.f,stairOuterEdge),
                railPoint(start,0.f,stairSide),railPoint(start,base,stairSide),
                railPoint(start,base,stairOuterEdge));
    }
}

struct NorthStairCore {
    float east = bridgeCenterX+bridgeHalfWidth;
    float start = bridgeCenterX-bridgeHalfWidth;
    float turn = start-3.0f;
    float west = turn-1.65f;
    float north;
    float divider;
    float south;
};

void addNorthStairs(SeatingBowl& bowl, const StadiumLayout& layout, citylab::Context& ctx) {
    const float northTouchline = -layout.innerSize.y*.5f;
    const NorthStairCore core{bridgeCenterX+bridgeHalfWidth,bridgeCenterX-bridgeHalfWidth,
                             bridgeCenterX-bridgeHalfWidth-3.f,bridgeCenterX-bridgeHalfWidth-4.65f,
                             northTouchline+2.1f,northTouchline+3.7f,northTouchline+5.3f};
    const auto origin = layout.stadiumCenter;
    const auto collider = [&](float x0,float x1,float z0,float z1,float low,float high) {
        ctx.addCollider(origin+glm::vec3{x0,low,z0},origin+glm::vec3{x1,high,z1});
    };
    const auto deck = [&](float x0,float x1,float z0,float z1,float y) {
        addQuad(bowl.stairs,{x0,y,z1},{x1,y,z1},{x1,y,z0},{x0,y,z0});
    };
    const auto solidTop = [&](float x0,float x1,float z0,float z1,float y) {
        deck(x0,x1,z0,z1,y);
        collider(x0,x1,z0,z1,y-.13f,y);
    };
    const auto platform = [&](float x0,float x1,float z0,float z1,float y) {
        solidTop(x0,x1,z0,z1,y);
        addQuad(bowl.stairs,{x1,y-.13f,z1},{x0,y-.13f,z1},{x0,y-.13f,z0},{x1,y-.13f,z0});
        addQuad(bowl.stairs,{x0,y-.13f,z1},{x1,y-.13f,z1},{x1,y,z1},{x0,y,z1});
        addQuad(bowl.stairs,{x1,y-.13f,z0},{x0,y-.13f,z0},{x0,y,z0},{x1,y,z0});
        addQuad(bowl.stairs,{x0,y-.13f,z0},{x0,y-.13f,z1},{x0,y,z1},{x0,y,z0});
        addQuad(bowl.stairs,{x1,y-.13f,z1},{x1,y-.13f,z0},{x1,y,z0},{x1,y,z1});
    };
    const auto guard = [&](glm::vec3 a,glm::vec3 b) {
        const glm::vec3 up{0,1,0};
        addQuad(bowl.rails,a+up*.91f,b+up*.91f,b+up,a+up);
        addQuad(bowl.rails,b+up*.91f,a+up*.91f,a+up,b+up);
        const int posts = std::max(1,int(std::ceil(glm::length(b-a)/1.25f)));
        const auto delta = glm::normalize(b-a);
        const auto side = glm::normalize(glm::cross(up,delta))*.025f;
        for (int i = 0; i <= posts; ++i) {
            const auto p = glm::mix(a,b,float(i)/posts);
            addQuad(bowl.rails,p-side,p+side,p+side+up,p-side+up);
            addQuad(bowl.rails,p+side,p-side,p-side+up,p+side+up);
        }
    };
    const auto flight = [&](float from,float to,float z0,float z1,float bottom,float top,int steps) {
        const glm::vec3 a0{from,bottom-.14f,z0}, a1{from,bottom-.14f,z1};
        const glm::vec3 b0{to,top-.14f,z0}, b1{to,top-.14f,z1};
        if (to > from) addQuad(bowl.stairs,a0,b0,b1,a1);
        else addQuad(bowl.stairs,a1,b1,b0,a0);
        const float rise = (top-bottom)/steps;
        for (int i = 0; i < steps; ++i) {
            const float a = glm::mix(from,to,float(i)/steps);
            const float b = glm::mix(from,to,float(i+1)/steps);
            const float y = bottom+rise*(i+1);
            const float x0 = std::min(a,b), x1 = std::max(a,b);
            solidTop(x0,x1,z0,z1,y);
            const float underside = y-rise-.14f;
            addQuad(bowl.stairs,{x0,underside,z1},{x1,underside,z1},{x1,y,z1},{x0,y,z1});
            addQuad(bowl.stairs,{x1,underside,z0},{x0,underside,z0},{x0,y,z0},{x1,y,z0});
            const glm::vec3 left{a,y,z0},right{a,y,z1},drop{0,rise,0};
            if (to > from) addQuad(bowl.stairs,left-drop,right-drop,right,left);
            else addQuad(bowl.stairs,right-drop,left-drop,left,right);
        }
    };

    constexpr float railWidth = .055f;
    // Use the same rail runs for both levels. Their stacked bounds share SDK boxes.
    const float top = deckProfiles[highestWalkableTier].base;
    for (float z : {core.north,core.divider,core.south})
        collider(core.turn+.07f,core.start-.07f,z-railWidth,z+railWidth,.02f,top+.99f);
    collider(core.west-railWidth,core.west+railWidth,core.north,core.south,2.9f,top+.99f);

    const auto furthest = [&](int tier,float offset) {
        const auto radius = layout.innerSize*.5f+glm::vec2{offset};
        const auto aisle = upperAisle(layout,tier);
        return std::min(ovalPoint(radius,aisle.start).y,ovalPoint(radius,aisle.end).y);
    };
    const float bridgeEnd = furthest(1,deckProfiles[1].front)-.095f;
    for (float x : {core.start,core.east})
        collider(x-railWidth,x+railWidth,bridgeEnd+.36f,core.north-.15f,deckProfiles[1].base,top+.99f);
    const float back = furthest(highestWalkableTier,rearLimit);
    collider(core.start-.40f,core.east+.3f,back-.13f,back-.025f,deckProfiles[1].base,deckProfiles[highestWalkableTier].crest+.7f);

    for (int tier = 1; tier <= highestWalkableTier; ++tier) {
        const auto& profile = deckProfiles[tier];
        const float base = tier == 1 ? .02f : deckProfiles[tier-1].base;
        const int firstFlightSteps = tier == 1 ? 9 : 8;
        constexpr int secondFlightSteps = 8;
        const float turnHeight = glm::mix(base,profile.base,
            float(firstFlightSteps)/(firstFlightSteps+secondFlightSteps));
        flight(core.start,core.turn,core.divider,core.south,base,turnHeight,firstFlightSteps);
        platform(core.west,core.turn,core.north,core.south,turnHeight);
        flight(core.turn,core.start,core.north,core.divider,turnHeight,profile.base,secondFlightSteps);
        platform(core.start,core.east,furthest(tier,profile.front)-.12f,core.south,profile.base);
        guard({core.start,base,core.south},{core.turn,turnHeight,core.south});
        guard({core.start,base,core.divider},{core.turn,turnHeight,core.divider});
        guard({core.turn,turnHeight,core.north},{core.start,profile.base,core.north});
        guard({core.turn,turnHeight,core.divider},{core.start,profile.base,core.divider});
        guard({core.west,turnHeight,core.south},{core.west,turnHeight,core.north});
        for (float x : {core.start,core.east}) {
            const float begin = x == core.start ? core.north-.13f : core.south;
            guard({x,profile.base,begin},{x,profile.base,furthest(tier,profile.front)+.26f});
        }

        const auto aisle = upperAisle(layout,tier);
        const float depth = (profile.back-profile.front)/seatRows;
        const float rise = (profile.crest-profile.base)/seatRows;
        const auto point = [&](float offset,float angle,float y) {
            const auto p = ovalPoint(layout.innerSize*.5f+glm::vec2{offset},angle);
            return glm::vec3{p.x,y,p.y};
        };
        for (int row = 0; row < seatRows; ++row) {
            // Two short risers fit the taller seat-row rise. The last pan opens
            // into a flat landing beside the last row.
            const int steps = row+1 == seatRows ? 1 : 2;
            for (int i = 0; i < steps; ++i) {
                const float a = profile.front+depth*(row+float(i)/steps);
                const float b = profile.front+depth*(row+float(i+1)/steps);
                const float y = profile.base+rise*(row+float(i)/steps)+.006f;
                const auto p = point(a,aisle.start,y), q = point(a,aisle.end,y);
                const auto r = point(b,aisle.end,y), t = point(b,aisle.start,y);
                addQuad(bowl.stairs,p,q,r,t);
                constexpr float nosingDepth = .035f;
                const auto stripEnd = [&](float angle) {
                    return point(a+nosingDepth,angle,y+.002f);
                };
                const glm::vec3 lift{0,.002f,0};
                addQuad(bowl.rails,p+lift,q+lift,stripEnd(aisle.end),stripEnd(aisle.start));
                // The first tread reaches into both neighboring row entries
                // at pan height. The uphill half stays inside the stair bay.
                const float entry = i == 0 ? .57f : 0.f;
                collider(std::min(p.x,t.x)-entry,std::max(q.x,r.x)+entry,
                         std::min(r.z,t.z),std::max(p.z,q.z),y-.13f,y);
                if (row || i) {
                    const glm::vec3 drop{0,rise*.5f,0};
                    addQuad(bowl.stairs,p-drop,q-drop,q,p);
                }
            }
        }
        const float endY = profile.base+rise*(seatRows-1);
        guard(point(rearLimit,aisle.start,endY),point(rearLimit,aisle.end,endY));
    }

    // The ground-level bay connects directly to the unobstructed portal lane.
    constexpr float floor = .022f;
    const float near = northTouchline+4.3f, far = northTouchline+6.5f;
    addQuad(bowl.viewingBay,{-.55f,floor,far},{1.60f,floor,far},
            {1.60f,floor,near},{-.55f,floor,near});
    for (float x : {-.39f,.47f,.64f,1.48f}) {
        const float y = floor+.004f;
        addQuad(bowl.viewingMarks,{x,y,far-.25f},{x+.035f,y,far-.25f},
                 {x+.035f,y,near+.20f},{x,y,near+.20f});
    }
}

}  // namespace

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
    addNorthStairs(bowl,layout,ctx);
    for (std::size_t level = 0; level < bowl.spectators.size(); ++level) {
        // CityLab counts rendered triangle corners rather than glVertex calls.
        [[maybe_unused]] std::size_t vertices = 6*(bowl.stairs.size()+bowl.rails.size()+bowl.viewingBay.size()+bowl.viewingMarks.size());
        for (const auto& tier : bowl.grandstand) {
            for (const auto& sector : tier.sectors) {
                vertices += sector.pans[level].triangleVertices()
                          + 3*(sector.risers[level].size()+sector.soffit.size()+sector.fasciaWords.size())
                          + 6*(sector.lowerWalls[level].size()+sector.fascia.size());
            }
        }
        for (const auto& mesh : bowl.spectators[level]) vertices += 6*mesh.size();
        assert(vertices <= vertexBudget::seating);
    }
    return bowl;
}

void drawSeatingBowl(const SeatingBowl& bowl, bool coarseStrips) {
    drawMesh(bowl.stairs, palette::concrete);
    drawMesh(bowl.viewingBay,{.15f,.23f,.30f});
    drawMesh(bowl.viewingMarks,palette::facadeWhite);
    { const ScopedMaterial finish{polished}; drawMesh(bowl.rails, palette::steel); }
    drawGrandstand(bowl,coarseStrips);
}

void drawSpectators(const SeatingBowl& bowl, bool coarseStrips) {
    const auto& crowd = bowl.spectators[coarseStrips];
    for (std::size_t i = 0; i < crowd.size(); ++i) {
        drawMesh(crowd[i],spectatorColors[i]);
    }
}

}  // namespace team12
