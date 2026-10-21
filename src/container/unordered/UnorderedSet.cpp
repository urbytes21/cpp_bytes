// -----------------------------------------------------------------------------
// std::unordered_set - hashed unique keys
//
//   - Insert: insert() / emplace(); a duplicate key is ignored (bool = false).
//   - Look up: find() / contains() / count(); no indexing.
//   - Traverse: order is unspecified.
//   - Erase: by key (returns count) or by iterator (returns next); never shrinks buckets.
//   - Hash storage: reserve() / rehash() / bucket_count() / load_factor().
//   - Node handles (C++17): extract() / merge() move elements without realloc.
//   - Custom types need a hash functor.
//
// Reference: https://en.cppreference.com/w/cpp/container/unordered_set
// -----------------------------------------------------------------------------

#include <algorithm>
#include <unordered_set>

#include "harness/Byte.h"
#include "harness/Logger.h"

namespace {

struct PointHash {
  std::size_t operator()(const std::pair<int, int>& p) const {
    return std::hash<int>{}(p.first) * 31 + std::hash<int>{}(p.second);
  }
};

}  // namespace

HARNESS_BYTE("UnorderedSet", "") {

  std::unordered_set<int> values{3, 1, 2, 2};

  LOG_SECTION("Insert");
  {
    const auto [position, inserted] = values.insert(4);
    LOG_S("insert 4: value = " << *position << ", inserted = " << inserted);
    LOG_S("insert 4 again: inserted = " << values.insert(4).second);
    values.emplace(5);
  }

  LOG_SECTION("Look up");
  {
    if (const auto it = values.find(3); it != values.end()) {
      LOG_S("found = " << *it);
    }

    LOG_S("contains 9 = " << values.contains(9));
    LOG_S("count 2 = " << values.count(2));  // 0 or 1
  }

  LOG_SECTION("Hash storage");
  {
    // room for at least 10 elements at the current max load factor
    values.reserve(10);
    LOG_S("buckets = " << values.bucket_count()
                       << ", load factor = " << values.load_factor());

    values.rehash(20);  // request at least 20 buckets
    LOG_S("after rehash: buckets = " << values.bucket_count());
  }

  LOG_SECTION("Range-based loop");
  {
    for (const auto& value : values) {
      LOG_S(value);
    }
  }

  LOG_SECTION("Iterators: begin / end");
  {
    for (auto it = values.begin(); it != values.end(); ++it) {
      LOG_S(*it);
    }
  }

  LOG_SECTION("Const iterators: cbegin / cend");
  {
    for (auto it = values.cbegin(); it != values.cend(); ++it) {
      LOG_S(*it);
    }
  }

  LOG_SECTION("std::for_each");
  {
    std::for_each(values.cbegin(), values.cend(),
                  [](const auto& entry) { LOG_S(entry); });
  }

  LOG_SECTION("Buckets: local iterators");
  {
    for (std::size_t bucket = 0; bucket < values.bucket_count(); ++bucket) {
      for (auto it = values.begin(bucket); it != values.end(bucket); ++it) {
        LOG_S("bucket " << bucket << ": " << *it);
      }
    }
  }

  LOG_SECTION("Erase");
  {
    values.erase(2);
    values.erase(values.begin());
    LOG_S("size = " << values.size());
    values.clear();
    LOG_S("empty = " << values.empty());
  }

  LOG_SECTION("Custom hash");
  {
    std::unordered_set<std::pair<int, int>, PointHash> points;
    points.insert({1, 2});
    points.insert({1, 2});  // duplicate, ignored
    points.insert({2, 1});
    LOG_S("points size = " << points.size());  // 2
  }
}
