
#pragma once

namespace team16 {

class Terminal {
public:
    // lowerStation = true for the lower station
    Terminal(float x, float z, bool lowerStation);

void draw(float stationX, float stationZ) const;

private:
    float x_;
    float z_;
    bool lowerStation_;

    void drawStraightTracks() const;
    void drawTurnTrack() const;
    void drawBullwheel() const;
    void drawSupportFrame() const;

    void drawBox(float x, float y, float z,
                 float width, float height, float depth) const;

    void drawHorizontalBeam(float x1, float z1,
                            float x2, float z2,
                            float y, float width,
                            float height) const;
};

} // namespace team16
