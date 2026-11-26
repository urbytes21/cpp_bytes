

#include <iostream>
#include <vector>
#include "harness/Byte.h"
#include "harness/Logger.h"

/// @brief Binary Search
/// Time Complexity O(logn)
/// Space Complexity O(1)
int binary_search(std::vector<int> nums, int target) {
  int i = 0;
  int j = nums.size() - 1;

  while (i <= j) {  // empty when i > j
    int m = i + (j - i) / 2;
    if (nums[m] < target) {
      i = m + 1;
    } else if (nums[m] > target) {
      j = m - 1;
    } else {
      // j = m - 1 ///< find the right most element less than target
      return m;
    }
  }

  return -1;
  // return i; // insertion point
}

HARNESS_BYTE("Searching", "") {
  LOG_SECTION("ALG - Searching");

  std::vector<int> arr{15, 3,  42, 8,  19, 27, 4, 91, 12, 6,
                       33, 50, 11, 77, 2,  88, 5, 23, 17, 39};

  for (const auto e : arr) {
    std::cout << e << ' ';
  }

  std::cout << std::endl;

  int ret = binary_search(arr, 33);

  std::cout << ret << std::endl;
}