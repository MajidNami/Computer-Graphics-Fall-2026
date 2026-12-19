
#pragma once

namespace team16 {

class Station {
public:
    Station(float x, float z);

    void draw(bool animateEntranceElevator = false) const;
    void drawEntranceElevator(float carFloorY, float groundStructureDoor,
                              float groundCabinDoor, float platformStructureDoor,
                              float platformCabinDoor) const;

private:
    float x_;
    float z_;

    void drawPlatform() const;
    void drawColumns() const;
    void drawWalls() const;
    void drawRoof() const;
    void drawSupportStructure() const;
    void drawElevators(bool animateEntranceElevator) const;
};

} // namespace team16
