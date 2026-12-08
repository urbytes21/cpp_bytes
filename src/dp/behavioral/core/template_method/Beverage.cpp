#include "template_method/Beverage.hpp"

#include "harness/Logger.h"

namespace dp::template_method {

void Beverage::prepare() const {
  boilWater();
  brew();
  pourInCup();
  if (wantsCondiments()) {
    addCondiments();
  }
  LOG("    ready!");
}

void Beverage::boilWater() {
  LOG("    boil water");
}

void Beverage::pourInCup() {
  LOG("    pour into cup");
}

}  // namespace dp::template_method
