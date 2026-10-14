#include "FakeBackend.hpp"

#include "harness/Logger.h"

namespace dp::facade {

void FakeBackend::send(const std::string& payload) const {
  LOG_S("    FakeBackend: pretended to send " << payload);
}

}  // namespace dp::facade
