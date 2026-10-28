#include <iostream>
#include <queue>
#include <sstream>
#include <stack>
#include "harness/Byte.h"
#include "harness/Logger.h"

namespace {
size_t left_idx(const size_t i) {
  return 2 * i + 1;
}

size_t right_idx(const size_t i) {
  return 2 * i + 2;
}

int parent_idx(const size_t i) {
  return (i - 1) / 2;
}

enum class Type { kMin = 0, kMax };

/// @brief Print array storage followed by one heap level per line.
void print_heap(const char* label, const auto& list) {
  std::cout << label << "\nArray: [";

  for (size_t i = 0; i < list.size(); ++i) {
    std::cout << (i == 0 ? "" : ", ") << list[i];
  }

  std::cout << "]\nLevels:\n";

  size_t remaining = 1;
  size_t next_width = 2;

  for (const auto& value : list) {
    std::cout << value;

    if (--remaining == 0) {
      std::cout << '\n';
      remaining = next_width;
      next_width *= 2;
    } else {
      std::cout << ' ';
    }
  }

  std::cout << '\n';
};

}  // namespace

HARNESS_BYTE("Heap", "") {
  LOG_SECTION("DST - Heap");
  {
    /// @brief Restore heap order by moving an element downward
    /// Assume both child subtrees are already heaps
    auto sift_down = [](auto& list, int i, Type type = Type::kMax) {
      while (true) {
        size_t max_idx = i;
        size_t l_idx = left_idx(i);
        size_t r_idx = right_idx(i);

        switch (type) {
          case Type::kMax: {
            if (l_idx < list.size() && list[l_idx] >= list[max_idx]) {
              max_idx = l_idx;
            }

            if (r_idx < list.size() && list[r_idx] >= list[max_idx]) {
              max_idx = r_idx;
            }

            break;
          }

          case Type::kMin: {
            if (l_idx < list.size() && list[l_idx] <= list[max_idx]) {
              max_idx = l_idx;
            }

            if (r_idx < list.size() && list[r_idx] <= list[max_idx]) {
              max_idx = r_idx;
            }

            break;
          }
        }

        if (max_idx == static_cast<size_t>(i)) {
          break;
        }

        std::swap(list[max_idx], list[i]);

        i = max_idx;
      }
    };

    /// @brief Restore heap order by moving an element toward the root
    auto sift_up = [](auto& list, int i, Type type = Type::kMax) {
      while (true) {
        int p_idx = parent_idx(i);

        if ((p_idx < 0) || (type == Type::kMax && list[p_idx] >= list[i]) ||
            (type == Type::kMin && list[p_idx] <= list[i])) {
          break;
        }

        std::swap(list[p_idx], list[i]);

        i = p_idx;
      }
    };

    /// (n)
    std::vector<int> list{7, 2, 9, 1, 5, 3, 8};
    for (int i = list.size() - 1; i >= 0; --i) {
      sift_down(list, i, Type::kMin);
    }

    /// (nlogn)
    std::vector<int> list1{7, 2, 9, 1, 5, 3, 8};
    for (int i = 0; i < static_cast<int>(list1.size()); i++) {
      sift_up(list1, i, Type::kMin);
    }

    print_heap("sift_down - backward", list);
    print_heap("sift_up - forward", list1);
  }
}