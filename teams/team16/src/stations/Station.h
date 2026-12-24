
#pragma once

namespace citylab { class Context; }

namespace team16 {

class Station {
public:
    Station(float x, float z);

    void draw(bool animateEntranceElevator = false) const;
    void addEmergencyStairColliders(citylab::Context& ctx) const;
    void drawEntranceElevator(float carFloorY, float groundStructureDoor,
                              float groundCabinDoor, float platformStructureDoor,
                              float platformCabinDoor) const;

private:
    float x_;
    float z_;

    void drawEmergencyStairs() const;
    void drawPlatform() const;
    void drawColumns() const;
    void drawWalls() const;
    void drawRoof() const;
    void drawSupportStructure() const;
    void drawElevators(bool animateEntranceElevator) const;
};

} // namespace team16
