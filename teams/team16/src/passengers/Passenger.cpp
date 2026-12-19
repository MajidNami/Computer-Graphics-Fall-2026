#include "passengers/Passenger.h"
#include <citylab/CityLab.h>
#include <algorithm>
#include <cmath>

namespace team16 {
namespace {
using namespace citylab;

constexpr float PASSENGER_WALK_SPEED = 1.5f;
constexpr float TICKET_STOP_SECONDS = 3.0f;
constexpr float TICKET_APPROACH_DISTANCE = 9.7f;
constexpr float TICKET_TO_ELEVATOR_X = -13.4f;
constexpr float TICKET_TO_ELEVATOR_Z = -5.75f;
const float TICKET_TO_ELEVATOR_DISTANCE = std::sqrt(
    TICKET_TO_ELEVATOR_X * TICKET_TO_ELEVATOR_X
    + TICKET_TO_ELEVATOR_Z * TICKET_TO_ELEVATOR_Z);
const float ENTRY_WALK_DISTANCE = TICKET_APPROACH_DISTANCE + TICKET_TO_ELEVATOR_DISTANCE;

const float stageDurations[] = {
            ENTRY_WALK_DISTANCE / PASSENGER_WALK_SPEED + TICKET_STOP_SECONDS, 0.8f, 0.8f, 1.0f, 0.8f, 0.8f, 4.0f,
            0.8f, 0.8f, 1.2f, 0.8f, 0.8f, 1.5f, 6.3f,
            0.0f, 0.0f, 6.2f, 0.8f, 0.8f, 1.0f, 0.8f,
            0.8f, 4.0f, 0.8f, 0.8f, 1.2f, 0.8f, 0.8f,
            11.0f};

void drawPassenger(float x, float y, float z) {
    glPushMatrix();
    glTranslatef(x, y + 0.42f, z);
    glColor3f(0.18f, 0.25f, 0.48f);
    shapes::box(0.36f, 0.84f, 0.26f);
    glPushMatrix();
    glTranslatef(0.0f, 0.58f, 0.0f);
    glColor3f(0.82f, 0.61f, 0.43f);
    shapes::box(0.30f, 0.30f, 0.30f);
    glPopMatrix();
    glPopMatrix();
}

} // namespace

void Passenger::drawStanding(float x, float y, float z, float yawDegrees) {
    glPushAttrib(GL_CURRENT_BIT);
    glPushMatrix();
    glTranslatef(x, y, z);
    glRotatef(yawDegrees, 0.0f, 1.0f, 0.0f);
    drawPassenger(0.0f, 0.0f, 0.0f);
    glPopMatrix();
    glPopAttrib();
}

void Passenger::reset() {
    *this = Passenger{};
}

bool Passenger::onCableCar() const {
    return (passengerStage_ == 15 && !passengerBoarding_)
        || (passengerStage_ == 16 && passengerExiting_
            && passengerStageTime_ < 0.55f);
}

void Passenger::update(float dt, int availableCabin,
                       bool selectedAtStop, bool selectedDoorsOpen) {
    if (passengerStage_ == 14) {
        if (availableCabin >= 0) {
            passengerCabin_ = availableCabin;
            passengerLeftStop_ = false;
            passengerBoarding_ = true;
            passengerStage_ = 15;
            passengerStageTime_ = 0.0f;
        }
    } else if (passengerStage_ == 15) {
        if (passengerBoarding_) {
            passengerStageTime_ += dt;
            if (passengerStageTime_ >= 1.75f) {
                passengerBoarding_ = false;
                passengerStageTime_ = 0.0f;
            }
        } else if (!selectedAtStop) {
            passengerLeftStop_ = true;
        } else if (passengerLeftStop_ && selectedDoorsOpen) {
            passengerStage_ = 16;
            passengerStageTime_ = 0.0f;
            passengerExiting_ = true;
        }
    } else if (passengerStage_ == 16 && passengerExiting_) {
        passengerStageTime_ += dt;
        if (passengerStageTime_ >= 1.75f) {
            passengerStageTime_ -= 1.75f;
            passengerExiting_ = false;
            passengerCabin_ = -1;
        }
    } else if (passengerStage_ < 29) {
        passengerStageTime_ += dt;
        if (passengerStageTime_ >= stageDurations[passengerStage_]) {
            passengerStageTime_ -= stageDurations[passengerStage_];
            ++passengerStage_;
        }
    } else {
        passengerStageTime_ += dt;
        if (passengerStageTime_ >= 2.0f) reset();
    }
}

Passenger::ElevatorState Passenger::elevatorState() const {
    const float stageDuration = passengerStage_ < 29
        ? std::max(stageDurations[passengerStage_], 0.001f) : 1.0f;
    const float stageProgress = std::clamp(
        passengerStageTime_ / stageDuration, 0.0f, 1.0f);
    const float eased = stageProgress * stageProgress
        * (3.0f - 2.0f * stageProgress);
    float carFloorY = (passengerStage_ < 6 || passengerStage_ >= 23)
        ? 0.0f : 7.38f;
    if (passengerStage_ == 6) carFloorY = 7.38f * eased;
    if (passengerStage_ == 22) carFloorY = 7.38f * (1.0f - eased);
    float groundStructureDoor = 0.0f;
    float groundCabinDoor = 0.0f;
    float platformStructureDoor = 0.0f;
    float platformCabinDoor = 0.0f;
    if (passengerStage_ == 1) groundStructureDoor = stageProgress;
    if (passengerStage_ == 2) {
        groundStructureDoor = 1.0f;
        groundCabinDoor = stageProgress;
    }
    if (passengerStage_ == 3) {
        groundStructureDoor = groundCabinDoor = 1.0f;
    }
    if (passengerStage_ == 4) {
        groundStructureDoor = 1.0f;
        groundCabinDoor = 1.0f - stageProgress;
    }
    if (passengerStage_ == 5) groundStructureDoor = 1.0f - stageProgress;
    if (passengerStage_ == 7) platformStructureDoor = stageProgress;
    if (passengerStage_ == 8) {
        platformStructureDoor = 1.0f;
        platformCabinDoor = stageProgress;
    }
    if (passengerStage_ == 9) {
        platformStructureDoor = platformCabinDoor = 1.0f;
    }
    if (passengerStage_ == 10) {
        platformStructureDoor = 1.0f;
        platformCabinDoor = 1.0f - stageProgress;
    }
    if (passengerStage_ == 11) platformStructureDoor = 1.0f - stageProgress;
    if (passengerStage_ == 17) platformStructureDoor = stageProgress;
    if (passengerStage_ == 18) {
        platformStructureDoor = 1.0f;
        platformCabinDoor = stageProgress;
    }
    if (passengerStage_ == 19) {
        platformStructureDoor = platformCabinDoor = 1.0f;
    }
    if (passengerStage_ == 20) {
        platformStructureDoor = 1.0f;
        platformCabinDoor = 1.0f - stageProgress;
    }
    if (passengerStage_ == 21) platformStructureDoor = 1.0f - stageProgress;
    if (passengerStage_ == 23) groundStructureDoor = stageProgress;
    if (passengerStage_ == 24) {
        groundStructureDoor = 1.0f;
        groundCabinDoor = stageProgress;
    }
    if (passengerStage_ == 25) {
        groundStructureDoor = groundCabinDoor = 1.0f;
    }
    if (passengerStage_ == 26) {
        groundStructureDoor = 1.0f;
        groundCabinDoor = 1.0f - stageProgress;
    }
    if (passengerStage_ == 27) groundStructureDoor = 1.0f - stageProgress;
    return {carFloorY, groundStructureDoor, groundCabinDoor,
            platformStructureDoor, platformCabinDoor};
}

void Passenger::draw() const {
    if (onCableCar()) return;
    const float stageDuration = passengerStage_ < 29
        ? std::max(stageDurations[passengerStage_], 0.001f) : 1.0f;
    const float stageProgress = std::clamp(
        passengerStageTime_ / stageDuration, 0.0f, 1.0f);
    const float eased = stageProgress * stageProgress
        * (3.0f - 2.0f * stageProgress);
    const float carFloorY = elevatorState().carFloorY;
    float passengerX = -7.2f;
    float passengerY = 0.05f;
    float passengerZ = 32.5f;
    if (passengerStage_ == 0) {
        // Walk to the ticket window, pause, then continue to the elevator.
        const float stoppedTime = std::clamp(
            passengerStageTime_ - TICKET_APPROACH_DISTANCE / PASSENGER_WALK_SPEED,
            0.0f, TICKET_STOP_SECONDS);
        float distance = PASSENGER_WALK_SPEED * (passengerStageTime_ - stoppedTime);
        if (distance < 3.5f) {
            passengerX = 0.0f;
            passengerZ = 43.0f - distance;
        } else if (distance < 9.7f) {
            passengerX = distance - 3.5f;
            passengerZ = 39.5f;
        } else {
            const float progress = std::clamp(
                (distance - TICKET_APPROACH_DISTANCE) / TICKET_TO_ELEVATOR_DISTANCE,
                0.0f, 1.0f);
            passengerX = 6.2f + TICKET_TO_ELEVATOR_X * progress;
            passengerZ = 39.5f + TICKET_TO_ELEVATOR_Z * progress;
        }
    } else if (passengerStage_ == 1 || passengerStage_ == 2) {
        passengerZ = 33.75f;
    } else if (passengerStage_ == 3) {
        passengerY = 0.12f * eased;
        passengerZ = 33.75f - 1.25f * eased;
    } else if (passengerStage_ == 4 || passengerStage_ == 5) {
        passengerY = carFloorY + 0.12f;
    } else if (passengerStage_ == 6 || passengerStage_ == 7
               || passengerStage_ == 8) {
        passengerY = carFloorY + 0.12f;
    } else if (passengerStage_ == 9) {
        passengerY = 7.5f;
        passengerZ = 32.5f - 2.05f * eased;
    } else if (passengerStage_ == 10 || passengerStage_ == 11
               || passengerStage_ == 12) {
        passengerY = 7.5f;
        passengerZ = 30.45f;
    } else if (passengerStage_ == 13) {
        const float distance = PASSENGER_WALK_SPEED * passengerStageTime_;
        passengerY = 7.5f;
        if (distance < 4.25f) {
            passengerZ = 30.45f - distance;
        } else {
            passengerX = -7.2f + std::min(distance - 4.25f, 5.0f);
            passengerZ = 26.2f;
        }
    } else if (passengerStage_ == 14) {
        passengerY = 7.5f;
        passengerX = -2.2f;
        passengerZ = 26.2f;
    } else if (passengerStage_ == 15) {
        if (passengerBoarding_) {
            const float t = std::clamp(
                (passengerStageTime_ - 0.55f) / 1.2f, 0.0f, 1.0f);
            const float smooth = t * t * (3.0f - 2.0f * t);
            // Clear the sill and land on the cabin floor.
            passengerY = 7.5f + 1.71f * smooth
                + 1.1f * std::sin(3.14159265f * t);
            passengerX = -2.2f + 2.2f * smooth;
            passengerZ = 26.2f;
        }
    } else if (passengerStage_ == 16) {
        if (passengerExiting_) {
            const float t = std::clamp(
                (passengerStageTime_ - 0.55f) / 1.2f, 0.0f, 1.0f);
            const float smooth = t * t * (3.0f - 2.0f * t);
            passengerY = 7.5f + 1.71f * (1.0f - smooth)
                + 1.1f * std::sin(3.14159265f * t);
            passengerX = -2.2f * smooth;
            passengerZ = 26.2f;
        } else {
            const float distance = PASSENGER_WALK_SPEED * passengerStageTime_;
            passengerY = 7.5f;
            if (distance < 5.0f) {
                passengerX = -2.2f - distance;
                passengerZ = 26.2f;
            } else {
                passengerX = -7.2f;
                passengerZ = 26.2f + std::min(distance - 5.0f, 4.25f);
            }
        }
    } else if (passengerStage_ >= 17 && passengerStage_ <= 21) {
        passengerY = carFloorY + 0.12f;
        passengerZ = passengerStage_ == 19
            ? 30.45f + 2.05f * eased
            : (passengerStage_ < 19 ? 30.45f : 32.5f);
    } else if (passengerStage_ == 22 || passengerStage_ == 23
               || passengerStage_ == 24) {
        passengerY = carFloorY + 0.12f;
    } else if (passengerStage_ == 25) {
        passengerZ = 32.5f + 1.25f * eased;
    } else if (passengerStage_ == 26 || passengerStage_ == 27) {
        passengerZ = 33.75f;
    } else if (passengerStage_ == 28) {
        passengerY = 0.05f;
        const float distance = PASSENGER_WALK_SPEED * passengerStageTime_;
        if (distance < 7.2f) {
            passengerX = -7.2f + distance;
            passengerZ = 33.75f;
        } else {
            passengerX = 0.0f;
            passengerZ = 33.75f + std::min(distance - 7.2f, 9.25f);
        }
    } else if (passengerStage_ == 28) {
        passengerY = 0.05f;
        const float distance = PASSENGER_WALK_SPEED * passengerStageTime_;
        if (distance < 7.2f) {
            passengerX = -7.2f + distance;
            passengerZ = 33.75f;
        } else {
            passengerX = 0.0f;
            passengerZ = 33.75f + std::min(distance - 7.2f, 9.25f);
        }
    } else {
        passengerY = 0.05f;
        passengerX = 0.0f;
        passengerZ = 43.0f;
    }
    drawPassenger(passengerX, passengerY, passengerZ);


}

} // namespace team16
