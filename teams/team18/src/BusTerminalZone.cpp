// team18 - Bus Terminal (Plot TR-6)

#include <citylab/CityLab.h>

#include "ReusableAssets.h"
#include "TerminalStructures.h"
#include "TerminalTypes.h"

namespace team18 {

using namespace citylab;

class BusTerminalZone final : public Zone {
public:
    void init(Context& ctx) override {
        // Keep the 10 m front gate strip (x in [-5, +5], z in [+42, +50]) clear of colliders.

        // Main 2-Story Terminal Building
        ctx.addCollider({-16.2f, 0.0f, 7.0f}, {16.2f, 9.2f, 23.0f});

        // Ticket & Information Kiosk
        ctx.addCollider({-19.2f, 0.0f, 31.3f}, {-12.8f, 4.0f, 36.7f});

        // Passenger Waiting Pavilion back/side glass walls (front +z remains walkable)
        ctx.addCollider({12.0f, 0.0f, 31.7f}, {20.0f, 3.6f, 32.1f});

        // Terminal Sign Pylon Landmark
        ctx.addCollider({kLandmarkX - 1.6f, 0.0f, kLandmarkZ - 0.9f},
                        {kLandmarkX + 1.6f, 6.5f, kLandmarkZ + 0.9f});

        // Boarding platform columns along z = -4
        for (const auto& col : kPlatformColumns) {
            ctx.addCollider({col.x - 0.5f, 0.0f, col.z - 0.5f},
                            {col.x + 0.5f, 4.8f, col.z + 0.5f});
        }

        // Static Coach Buses at Bays 1 and 2
        for (const auto& bus : kStaticBuses) {
            ctx.addCollider({bus.x - 1.5f, 0.0f, bus.z - 5.6f},
                            {bus.x + 1.5f, 3.4f, bus.z + 5.6f});
        }

        // Stylized Trees
        for (const auto& tree : kStylizedTrees) {
            ctx.addCollider({tree.x - 1.1f, 0.0f, tree.z - 1.1f},
                            {tree.x + 1.1f, 4.5f, tree.z + 1.1f});
        }

        // Boom barrier control pedestal
        ctx.addCollider({kBarrierX - 2.6f, 0.0f, kBarrierZ - 0.6f},
                        {kBarrierX - 1.7f, 1.3f, kBarrierZ + 0.6f});

        ctx.log("initialized team18 Bus Terminal on plot " + ctx.plot().id);
    }

    void draw(const Context& ctx) const override {
        drawGroundAndCirculation(ctx.plot());
        drawMainTerminalHierarchy();
        drawCoveredBoardingPlatform();
        drawTicketKiosk();
        drawWaitingPavilion();
        drawTerminalSignPylon();
        drawBusLaneBoomBarrier();
        drawAllReusableAssets();
    }
};

}  // namespace team18

CITYLAB_REGISTER_ZONE(team18::BusTerminalZone);
