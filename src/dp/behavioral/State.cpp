#include "harness/Example.h"
#include "harness/Logger.h"

#include "state/Device.hpp"
#include "state/DeviceStateFactory.hpp"

HARNESS_EXAMPLE("State",
            "an object changes behavior with its state: one class per state") {
  LOG_SECTION("A device moving through Idle -> Processing -> Error states");

  dp::state::Device device{dp::state::makeIdleState()};
  for (int tick = 0; tick < 8; ++tick) {
    device.tick();
  }
}
