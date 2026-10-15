// -----------------------------------------------------------------------------
// std::array - fixed-size contiguous elements
//
//   - Access: front() / back() / data()
//   - Update: assign an element / fill() / swap();
//   - No insert or erase
//
// Reference: https://en.cppreference.com/w/cpp/container/array
// -----------------------------------------------------------------------------

#include <algorithm>
#include <array>
#include <ios>

#include "harness/Byte.h"
#include "harness/Logger.h"

HARNESS_BYTE("Array", "std::array: initialize, access, update, traverse") {

  auto traversal = [](const auto& array) {
    for (const auto& value : array) {
      LOG_S(value);
    }
  };

  /// @brief
  LOG_SECTION("Initialize");
  std::array<int, 4> values{1, 2, 3, 4};
  LOG_S("size = " << values.size() << ", empty = " << std::boolalpha
                  << values.empty());

  const std::array<int, 3> zeros{};  // all elements are 0
  LOG_S("zeros[0] = " << zeros[0]);
  traversal(values);

  /// @brief
  LOG_SECTION("Access and update");
  values[1] = 20;
  values.at(2) = 30;
  LOG_S("front = " << values.front() << ", back = " << values.back());
  LOG_S("*data() = " << *values.data());

  /// @brief
  LOG_SECTION("Index loop");
  for (std::size_t i = 0; i < values.size(); ++i) {
    LOG_S("[" << i << "] = " << values[i]);
  }

  LOG_SECTION("Range-based loop");
  for (const auto& value : values) {
    LOG_S(value);
  }

  LOG_SECTION("Iterators: begin / end");
  for (auto* it = values.begin(); it != values.end(); ++it) {
    LOG_S(*it);
  }

  LOG_SECTION("Const iterators: cbegin / cend");
  for (const auto* it = values.cbegin(); it != values.cend(); ++it) {
    LOG_S(*it);
  }

  LOG_SECTION("Reverse iterators: rbegin / rend");
  for (auto it = values.rbegin(); it != values.rend(); ++it) {
    LOG_S(*it);
  }

  LOG_SECTION("std::for_each");
  std::for_each(values.cbegin(), values.cend(),
                [](const auto& entry) { LOG_S(entry); });

  /// @brief
  LOG_SECTION("Fill and swap");

  values.fill(0);
  traversal(values);

  std::array<int, 4> other{5, 6, 7, 8};
  values.swap(other);

  LOG_S("values.front = " << values.front()
                          << ", other.front = " << other.front());
}
