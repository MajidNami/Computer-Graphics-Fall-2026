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

constexpr int northPortal = 3;

constexpr float portalAisleHalfWidth(int tier) {
    return tier == 1 ? 2.13f : 2.16f;
}

float northAisleAngle(const StadiumLayout& layout,int tier) {
    return std::asin(portalAisleHalfWidth(tier)/(layout.innerSize.x*.5f+deckProfiles[tier].front));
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
    const float clearance = northAisleAngle(layout,tier);
    return {{{sector*quarter+(sector == northPortal ? clearance : 0.f),
              (sector+1)*quarter-(sector+1 == northPortal ? clearance : 0.f)},{}}};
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
            auto& concrete = stand.concreteWalls[level];
            const bool lower = tierIndex == 0;
            const bool besideNorthAisle = sector == northPortal || sector+1 == northPortal;
            const float wallBottom = lower ? -tier.base : -.18f;
            const float rear = profile.back+(lower ? 0.f : .012f);
            for (int i = 0; (lower || besideNorthAisle) && i < segments; ++i) {
                const float a = segmentAngle(span,i,segments);
                const float b = segmentAngle(span,i+1,segments);
                if (lower) {
                    addQuad(concrete,pointOnStrip(a,profile.front,wallBottom),
                            pointOnStrip(b,profile.front,wallBottom),pointOnStrip(b,profile.front,0.f),
                            pointOnStrip(a,profile.front,0.f));
                }
                addQuad(concrete,pointOnStrip(b,rear,wallBottom),pointOnStrip(a,rear,wallBottom),
                        pointOnStrip(a,rear,profile.crest-tier.base),pointOnStrip(b,rear,profile.crest-tier.base));
            }
            // Concrete cheeks follow the folds without filling the portal or tier aisle.
            const auto cheeks = [&](float front,float back,float low,float high) {
                if (lower || sector == northPortal) {
                    addQuad(concrete,pointOnStrip(span.start,front,wallBottom),
                            pointOnStrip(span.start,front,low),pointOnStrip(span.start,back,high),
                            pointOnStrip(span.start,back,wallBottom));
                }
                if (lower || sector+1 == northPortal) {
                    addQuad(concrete,pointOnStrip(span.end,front,low),
                            pointOnStrip(span.end,front,wallBottom),pointOnStrip(span.end,back,wallBottom),
                            pointOnStrip(span.end,back,high));
                }
            };
            if (lower || besideNorthAisle) {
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
    const auto span = grandstandSpans(layout,tierIndex,sector)[0];
    for (int i = 0; i < fasciaSegments; ++i) {
        const float a = std::max(span.start,(sector+float(i)/fasciaSegments)*quarter);
        const float b = std::min(span.end,(sector+float(i+1)/fasciaSegments)*quarter);
        if (a >= b) continue;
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
            if (!stand.concreteWalls[coarse].empty()) {
                const ScopedMaterial concrete{matte};
                drawMesh(stand.concreteWalls[coarse],palette::concrete);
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
void buildStairs(SeatingBowl& bowl, const StadiumLayout& layout, citylab::Context& ctx) {
    const auto inner = layout.innerSize * 0.5f;
    for (int aisle = 0; aisle < seatingSectors; ++aisle) {
        const float angle = aisle*glm::half_pi<float>();
        const glm::vec2 outward{std::round(std::cos(angle)),std::round(std::sin(angle))};
        const glm::vec2 across{-outward.y,outward.x};
        const auto foot = inner*outward;
        const auto& corridor = layout.spectatorCorridors[aisle];
        const float outer = std::min(corridor.size.x,corridor.size.y)*.5f+stairOverlap;
        const float halfWidth = (outer-.25f)*.5f;
        const float innerEdge = outer-halfWidth;
        const auto point = [&](float depth,float side,float y) {
            const auto p = foot+outward*depth+across*side;
            return glm::vec3{p.x,y,p.y};
        };
        const auto slab = [&](float a,float b,float left,float right,float low,float y,
                              float riserBase) {
            const auto p = point(a,left,y), q = point(a,right,y);
            const auto r = point(b,right,y), s = point(b,left,y);
            const glm::vec3 drop{0,y-low,0};
            const glm::vec3 riser{0,y-riserBase,0};
            addQuad(bowl.stairs,p,q,r,s);
            if (low > 0.f) addQuad(bowl.stairs,p-drop,s-drop,r-drop,q-drop);
            if (riserBase < y) addQuad(bowl.stairs,p-riser,q-riser,q,p);
            addQuad(bowl.stairs,s-drop,p-drop,p,s);
            addQuad(bowl.stairs,q-drop,r-drop,r,q);
            const auto origin = layout.stadiumCenter;
            ctx.addCollider(origin+glm::min(p-drop,r-drop),origin+glm::max(p,r));
        };
        const auto railBetween = [&](glm::vec3 p,glm::vec3 q) {
            const glm::vec3 top{0,.94f,0}, bar{0,.07f,0};
            addQuad(bowl.rails,p+top-bar,q+top-bar,q+top,p+top);
            addQuad(bowl.rails,q+top-bar,p+top-bar,p+top,q+top);
            const glm::vec3 run{q.x-p.x,0,q.z-p.z};
            const int intervals = std::max(1,int(std::ceil(glm::length(run)/1.15f)));
            const auto width = glm::normalize(run)*.025f;
            for (int i = 0; i <= intervals; ++i) {
                const auto post = glm::mix(p,q,float(i)/intervals);
                addQuad(bowl.rails,post-width,post+width,post+width+top,post-width+top);
            }
        };
        const auto rail = [&](float a,float b,float side,float low,float high) {
            railBetween(point(a,side,low),point(b,side,high));
        };
        const auto flight = [&](float a,float b,float left,float right,float bottom,float top,
                                float maxRise,bool raised) {
            const int count = int(std::ceil((top-bottom)/maxRise));
            for (int i = 0; i < count; ++i) {
                const float lo = glm::mix(a,b,float(i)/count);
                const float hi = glm::mix(a,b,float(i+1)/count);
                const float previous = glm::mix(bottom,top,float(i)/count);
                const float y = glm::mix(bottom,top,float(i+1)/count);
                slab(lo,hi,left,right,raised ? previous-.12f : 0.f,y,previous);
            }
        };
        if (aisle != northPortal) {
            for (float side : {-1.f,1.f}) {
                const float left = side < 0.f ? -outer : innerEdge;
                const float right = left+halfWidth;
                float start = -.15f, base = 0.f;
                for (const auto& tier : layout.lowerTreadGroups) {
                    for (int row = 0; row < tier.rows; ++row) {
                        const float landing = tier.firstRowRadii.x-inner.x+(row+.5f)*tier.rowDepth;
                        const float height = tier.firstRowHeight+row*tier.risePerRow-seatHeight;
                        flight(start,landing,left,right,base,height,.449f,false);
                        rail(start,landing,side*innerEdge,base,height);
                        start = landing;
                        base = height;
                    }
                }
                const auto p = point(start,left,base), q = point(start,right,base);
                const glm::vec3 drop{0,base,0};
                addQuad(bowl.stairs,q-drop,p-drop,p,q);
            }
            continue;
        }

        const auto& middle = deckProfiles[1];
        const auto& upper = deckProfiles[2];
        constexpr float lowerFoot = .15f, lowerTop = 5.38f, landingRear = 6.22f;
        constexpr float upperFoot = 2.15f, upperTop = 5.38f, viewingFront = 1.47f;
        const auto landing = [&](float a,float b,float left,float right,float y) {
            slab(a,b,left,right,y-.18f,y,y-.18f);
        };
        for (float side : {-1.f,1.f}) {
            const float left = side < 0.f ? -outer : innerEdge;
            const float right = left+halfWidth;
            flight(lowerFoot,lowerTop,left,right,0.f,middle.base,.44f,false);
            rail(lowerFoot,lowerTop,side*innerEdge,0.f,middle.base);
            flight(upperFoot,upperTop,left,right,middle.base,upper.base,.44f,true);
            rail(upperFoot,upperTop,side*innerEdge,middle.base,upper.base);
        }

        // Level center passages connect each rear landing to a pitch-facing floor.
        // The upper floor stays between the flights until they reach its level.
        landing(viewingFront,upperFoot,-outer,outer,middle.base);
        landing(upperFoot,lowerTop,-innerEdge,innerEdge,middle.base);
        landing(lowerTop,landingRear,-outer,outer,middle.base);
        landing(viewingFront,upperFoot,-outer,outer,upper.base);
        landing(upperFoot,upperTop,-innerEdge,innerEdge,upper.base);
        landing(upperTop,landingRear,-outer,outer,upper.base);

        const auto guard = [&](float depth,float half,float y) {
            railBetween(point(depth,-half,y),point(depth,half,y));
            const auto a = point(depth-.035f,-half,y);
            const auto b = point(depth+.035f,half,y+.94f);
            ctx.addCollider(layout.stadiumCenter+glm::min(a,b),
                            layout.stadiumCenter+glm::max(a,b));
        };
        guard(viewingFront,outer,middle.base);
        guard(viewingFront,outer,upper.base);
        guard(landingRear,outer,middle.base);
        guard(landingRear,outer,upper.base);

        for (float side : {-innerEdge,innerEdge}) {
            rail(upperFoot,upperTop,side,upper.base,upper.base);
            // Thin guard beside the upper floor, with clearance over the flanking steps.
            const auto a = point(upperFoot,side-.025f,upper.base-.12f);
            const auto b = point(upperTop-.19f,side+.025f,upper.base+.94f);
            ctx.addCollider(layout.stadiumCenter+glm::min(a,b),
                            layout.stadiumCenter+glm::max(a,b));
        }
        for (int tier : {1,2}) {
            const auto& profile = deckProfiles[tier];
            const float edge = portalAisleHalfWidth(tier);
            for (float side : {-edge,edge}) {
                const auto a = point(profile.front,side-.025f,profile.base-.18f);
                const auto b = point(landingRear,side+.025f,profile.crest);
                ctx.addCollider(layout.stadiumCenter+glm::min(a,b),
                                layout.stadiumCenter+glm::max(a,b));
            }
        }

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
    for (std::size_t level = 0; level < bowl.spectators.size(); ++level) {
        // CityLab counts rendered triangle corners rather than glVertex calls.
        [[maybe_unused]] std::size_t vertices = 6*(bowl.stairs.size()+bowl.rails.size());
        for (const auto& tier : bowl.grandstand) {
            for (const auto& sector : tier.sectors) {
                vertices += sector.pans[level].triangleVertices()
                          + 3*(sector.risers[level].size()+sector.soffit.size()+sector.fasciaWords.size())
                          + 6*(sector.concreteWalls[level].size()+sector.fascia.size());
            }
        }
        for (const auto& mesh : bowl.spectators[level]) vertices += 6*mesh.size();
        assert(vertices <= vertexBudget::seating);
    }
    return bowl;
}

void drawSeatingBowl(const SeatingBowl& bowl, bool coarseStrips) {
    drawMesh(bowl.stairs, palette::concrete);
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
