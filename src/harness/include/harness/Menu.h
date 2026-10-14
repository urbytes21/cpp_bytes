#pragma once

#include <iosfwd>

#include "Registry.h"

namespace harness {
void runMenu(const Registry& registry, std::istream& in, std::ostream& out);
}  // namespace harness
