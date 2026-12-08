#include "composite/Folder.hpp"
#include <memory>
#include <numeric>

#include "harness/Logger.h"

namespace dp::composite {

bool Folder::remove(const std::string& child_name) {
  return std::erase_if(children_, [&child_name](const auto& child) {
           return child->name() == child_name;
         }) > 0;
}

std::size_t Folder::size_bytes() const {
  return std::accumulate(children_.begin(), children_.end(), 0,
                         [](size_t total, const std::unique_ptr<Node>& child) {
                           return total + child->size_bytes();
                         });
}

void Folder::print(int depth) const {
  LOG_S(indent(depth) << "+ " << name() << "/ (" << size_bytes() << " B)");
  for (const auto& child : children_) {
    child->print(depth + 1);
  }
}

}  // namespace dp::composite
