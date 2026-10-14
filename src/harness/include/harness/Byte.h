#pragma once

// -----------------------------------------------------------------------------
// HARNESS_BYTE: define and register a learning byte (a runnable example).
// Each byte teaches one focused topic; together they make up cpp-bytes.
//
// Example:
//
//   HARNESS_BYTE("Hello", "Prints a greeting") {
//     LOG("Hello from the harness");
//   }
//
// The example's group is determined by its file path. For example:
//   src/core/smart_pointer/Weak.cpp -> core/smart_pointer
//
// Names must be unique within the same group and cannot contain spaces or '/'.
//
// Optional flags:
//
//   harness::kInteractive
//     For examples that wait for input, network activity, or never return.
//     These are skipped by --run-all and smoke tests.
//
//   harness::kDraft
//     For unfinished examples. The menu marks them as [draft].
//
// Examples are automatically registered before main().
// See docs/adding-examples.md for more details.
// -----------------------------------------------------------------------------

#include "Registry.h"

namespace harness::detail {
constexpr unsigned flags() noexcept {
  return kNone;
}
constexpr unsigned flags(unsigned value) noexcept {
  return value;
}
}  // namespace harness::detail

#define HARNESS_DETAIL_CONCAT_IMPL(a, b) a##b
#define HARNESS_DETAIL_CONCAT(a, b) HARNESS_DETAIL_CONCAT_IMPL(a, b)

#define HARNESS_BYTE(name, description, ...)                                   \
  HARNESS_DETAIL_BYTE(HARNESS_DETAIL_CONCAT(harness_byte_, __COUNTER__), name, \
                      description, ::harness::detail::flags(__VA_ARGS__))

#define HARNESS_DETAIL_BYTE(function, name, description, flags)            \
  static void function();                                                  \
  [[maybe_unused]] static const bool HARNESS_DETAIL_CONCAT(function,       \
                                                           _registered) =  \
      ::harness::Registry::instance().add(__FILE__, (name), (description), \
                                          &(function), (flags));           \
  static void function()
