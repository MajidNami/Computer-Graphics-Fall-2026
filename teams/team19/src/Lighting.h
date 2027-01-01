#pragma once

#include <citylab/CityLab.h>
#include "Motion.h"

namespace team19 {
struct Options {
    bool normals=false, flat=false, mipmaps=true, ambient=true, marks=false;
    int spot=0;
    void key(int k) {
        switch (k) {
            case 'n': normals=!normals; break;
            case 'f': flat=!flat; break;
            case 'm': mipmaps=!mipmaps; break;
            case 'i': ambient=!ambient; break;
            case 'k': marks=!marks; break;
            case 'l': spot=(spot+1)%4; break;
        }
    }
};

// Scope local changes. ZoneHost saves the state of the complete plot,
// including the enabled light slots that it inspects after draw().
struct State {
    explicit State(GLbitfield bits) { glPushAttrib(bits); }
    ~State() { glPopAttrib(); }
    State(const State&)=delete;
    State& operator=(const State&)=delete;
};

struct Finish { float specular, shininess; };
constexpr Finish kMatte{0,0}, kSatin{0.38f,12}, kChrome{0.94f,84};
constexpr vec3 kWarm{1,0.70f,0.34f}, kIce{0.36f,0.85f,1};
inline void material(Finish finish, vec3 emission=vec3(0)) {
    const float s=finish.specular;
    const GLfloat highlights[]{s,s,s,1}, glow[]{emission.x,emission.y,emission.z,1};
    glMaterialfv(GL_FRONT_AND_BACK,GL_SPECULAR,highlights);
    glMaterialf(GL_FRONT_AND_BACK,GL_SHININESS,finish.shininess);
    glMaterialfv(GL_FRONT_AND_BACK,GL_EMISSION,glow);
}

struct Light {
    GLenum slot;
    vec3 position, diffuse;
    float linear, quadratic;
};

constexpr Light kLobby{GL_LIGHT1,{0,4,-10},{1.6f,1.21f,0.79f},0.05f,0.01f};
constexpr Light kER{GL_LIGHT2,{-25.2f,3,16.9f},{1.28f,1.58f,1.85f},0.045f,0.015f};
constexpr Light kPool{GL_LIGHT3,{8.7f,2.4f,39},{0.40f,1.39f,1.78f},0.055f,0.023f};
constexpr Light kHeadlamp{GL_LIGHT4,{0,1.32f,2.99f},{3.6f,3.55f,2.68f},0.05f,0.023f};

inline void enableLight(const Light& lamp, float intensity, bool fill) {
    auto set = [&](GLenum name, vec3 rgb) {
        const GLfloat value[]{rgb.x,rgb.y,rgb.z,1};
        glLightfv(lamp.slot,name,value);
    };
    glEnable(lamp.slot);
    set(GL_POSITION,lamp.position);
    set(GL_DIFFUSE,intensity*lamp.diffuse);
    set(GL_AMBIENT,(fill ? 0.18f : 0.f)*intensity*lamp.diffuse);
    set(GL_SPECULAR,0.85f*intensity*lamp.diffuse);
    glLightf(lamp.slot,GL_CONSTANT_ATTENUATION,1);
    glLightf(lamp.slot,GL_LINEAR_ATTENUATION,lamp.linear);
    glLightf(lamp.slot,GL_QUADRATIC_ATTENUATION,lamp.quadratic);
    glLightf(lamp.slot,GL_SPOT_CUTOFF,180);
}

inline void nightLights(const Pose& van, float dark, const Options& options) {
    if (dark<=0) return;
    for (auto& lamp : {kLobby,kER,kPool}) enableLight(lamp,dark,options.ambient);
    // OpenGL stores light positions in eye space when glLight is called.
    glPushMatrix();
    glTranslatef(van.position.x,van.position.y,van.position.z);
    glRotatef(van.yaw,0,1,0);
    enableLight(kHeadlamp,dark,options.ambient);
    GLfloat direction[]{options.spot==1 ? 0.64f : 0.f,-0.31f,1};
    glLightfv(GL_LIGHT4,GL_SPOT_DIRECTION,direction);
    glLightf(GL_LIGHT4,GL_SPOT_CUTOFF,options.spot==2 ? 15 : 34);
    glLightf(GL_LIGHT4,GL_SPOT_EXPONENT,options.spot==3 ? 55 : 6);
    glPopMatrix();
}

enum class Tile { Lawn, Road, Paving, Wall, Mosaic, Roof, Count };

// Six independent, repeatable 256-square RGBA images made during init.
// The second copy uses linear minification for the M comparison.
struct Textures {
    std::array<std::array<GLuint,2>,size_t(Tile::Count)> ids{};
    static vec3 pixel(Tile tile, int x, int y, float noise) {
        const int brick = (x + (y/32%2)*32)%64;
        switch (tile) {
            case Tile::Lawn:
                return vec3(0.73f+noise*0.19f+0.07f*std::sin(kPi*x/32)) * vec3(0.88f,1,0.77f);
            case Tile::Road:
                return vec3(0.74f+0.15f*noise+(noise>0.96f ? 0.19f : 0));
            case Tile::Paving:
                if (brick<2 || y%32<2) return vec3(0.47f);
                return vec3(0.86f + noise*0.05f + 0.045f*std::sin(float((x+(y/32%2)*32)/64+3*(y/32))));
            case Tile::Wall:
                if (x==0 || y%128==0) return vec3(0.59f);
                return vec3(0.93f+noise*0.025f) * vec3(1,0.99f,0.95f);
            case Tile::Mosaic:
                if (x%32<2 || y%32<2) return vec3(0.96f);
                return vec3(0.16f,0.72f,0.83f)*(0.85f+0.15f*std::cos(float(x/32*5+y/32*3)));
            case Tile::Roof:
                return vec3(x%64<3 ? 0.49f : (x%64<6 ? 1.f : 0.85f+0.045f*noise));
            default: return vec3(1);
        }
    }

    void init(citylab::Context& ctx) {
        constexpr int size=256;
        std::vector<unsigned char> data(size*size*4,255);
        std::mt19937 gen(1903);
        for (size_t t=0;t<ids.size();++t) {
            for (int y=0;y<size;++y) for (int x=0;x<size;++x) {
                auto p=pixel(Tile(t),x,y,2.f*gen()/gen.max()-1);
                for (int k=0;k<3;++k)
                    data[4*(size*y+x)+k]=static_cast<unsigned char>(255*std::clamp(p[k],0.f,1.f));
            }
            for (int mip=0;mip<2;++mip) {
                citylab::TextureOptions opts;
                opts.repeat=true;
                opts.mipmaps=mip!=0;
                ids[t][mip]=ctx.createTexture(size,size,data.data(),opts);
            }
        }
    }
    void bind(Tile tile, bool mipmaps) const {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D,ids[size_t(tile)][mipmaps]);
    }
};
} // namespace team19
