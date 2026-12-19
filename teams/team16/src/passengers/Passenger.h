#pragma once

namespace team16 {

class Passenger {
public:
    struct ElevatorState {
        float carFloorY;
        float groundStructureDoor;
        float groundCabinDoor;
        float platformStructureDoor;
        float platformCabinDoor;
    };

    void update(float dt, int availableCabin, bool selectedAtStop, bool selectedDoorsOpen);
    void reset();
    void draw() const;
    static void drawStanding(float x, float y, float z, float yawDegrees = 0.0f);
    ElevatorState elevatorState() const;
    int cabinIndex() const { return passengerCabin_; }
    bool onCableCar() const;

private:
    int passengerStage_ = 0;
    float passengerStageTime_ = 0.0f;
    int passengerCabin_ = -1;
    bool passengerLeftStop_ = false;
    bool passengerBoarding_ = false;
    bool passengerExiting_ = false;
};

} // namespace team16
