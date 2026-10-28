

#include <algorithm>
#include <iostream>
#include <utility>
#include <vector>
#include "harness/Byte.h"
#include "harness/Logger.h"

namespace {
/// @brief Selection sort
/// Time: O(n^2), non-adaptive sorting
/// Space: O(1), in-place sorting
/// Unstable e.g. have duplicate
void selection_sort(std::vector<int>& arr) {
  for (size_t i = 0; i < arr.size(); ++i) {
    int k = i;

    for (size_t j = i + 1; j < arr.size(); ++j) {
      if (arr[j] < arr[k]) {
        k = j;  // selects the smallest element from unsorted arr
      }
    }

    // swap with the first element of the unsorted arr
    std::swap(arr[i], arr[k]);  //
  }
}

/// @brief Bubble sort
/// Time: O(n^2), adaptive sorting
/// Space: O(1), in-place sorting
/// Stable
void bubble_sort(std::vector<int>& arr) {
  for (int i = arr.size() - 1; i >= 0; --i) {

    // records whether any swap happened in this round
    bool round_swapped = false;

    // to the rightmost end of that range
    for (int j = 0; j < i; ++j) {
      if (arr[j] > arr[j + 1]) {
        std::swap(arr[j], arr[j + 1]);
        round_swapped = true;
      }
    }

    // no swaps means done
    if (!round_swapped) {
      break;
    }
  }
}

/// @brief Insertion Sort
/// Time: O(n^2), adaptive sorting
/// Space: O(1), in-place
/// stable
void insertion_sort(std::vector<int>& arr) {
  for (size_t cur = 1; cur < arr.size(); ++cur) {
    int base = arr[cur];
    int gap = cur;  // empty slot

    while (gap > 0 && arr[gap - 1] > base) {
      arr[gap] = arr[gap - 1];  // shift left neighbor into the gap
      --gap;
    }

    arr[gap] = base;
  }
}

int partition(std::vector<int>& nums, int left, int right) {
  int pivot = left;  // @TODO: Pivot Optimization for descending arr

  int l = left;
  int r = right;

  while (l < r) {
    while (l < r && nums[r] >= nums[pivot]) {
      r--;  // find from r to l for the first element smaller than pivot
    }

    while (l < r && nums[l] <= nums[pivot]) {
      l++;  // find from l to r for the first element greater than pivot
    }

    std::swap(nums[l], nums[r]);
  }

  std::swap(
      nums[l],
      nums[pivot]);  // place the pivot at the boundary between the two subarrays

  return l;  // return the idx of the pivot
}

/// @brief Quick Sort
/// Time O(nlogn), non-adaptive
/// Space O(n), Unstable sorting
void quick_sort(std::vector<int>& arr, int left, int right) {
  if (left >= right) {
    return;
  }

  // pivot is in its final sorted position
  int pivot = partition(arr, left, right);

  // recursive call
  // @TODO: Recursive Depth Optimization for fully sorted arr
  quick_sort(arr, left, pivot - 1);
  quick_sort(arr, pivot + 1, right);
}

/// @brief Merge left subarray and right subarray
void merge(std::vector<int>& nums, int left, int mid, int right) {
  std::vector<int> temp;
  temp.resize(right - left + 1);

  int i = left;
  int j = mid + 1;
  int k = 0;

  // subarrays are sorted
  // so just compare the cur element and get the smallest
  while (i <= mid && j <= right) {
    if (nums[i] <= nums[j]) {
      temp[k] = nums[i];
      k++;
      i++;
    } else {
      temp[k] = nums[j];
      k++;
      j++;
    }
  }

  // the remain elements should be the largest ones
  while (i <= mid) {
    temp[k++] = nums[i++];
  }

  while (j <= right) {
    temp[k++] = nums[j++];
  }

  // return the sorted
  std::copy(temp.begin(), temp.end(), nums.begin() + left);
}

/// @brief Merge Sort
/// Time Complexity: O(nlog(n))
/// Space Complexity: O(n)
void merge_sort(std::vector<int>& arr, int left, int right) {
  if (left >= right) {
    return;
  }

  int mid = left + (right - left) / 2;

  // divide: recursively process the left/right sub-array
  merge_sort(arr, left, mid);
  merge_sort(arr, mid + 1, right);

  // merge
  merge(arr, left, mid, right);
}

void sift_down(std::vector<int>& arr, size_t n, size_t i) {
  while (true) {
    auto l = 2 * i + 1;
    auto r = 2 * i + 2;
    auto m = i;

    if (l < n && arr[m] < arr[l]) {
      m = l;
    }

    if (r < n && arr[m] < arr[r]) {
      m = r;
    }

    if (m == i) {
      break;
    }

    std::swap(arr[m], arr[i]);

    i = m;
  }
}

/// @brief Heap Sort
/// Time Complexity: O(nlog(n))
/// Space Complexity: O(1)
void heap_sort(std::vector<int>& arr) {
  for (int i = arr.size() - 1; i >= 0; --i) {
    sift_down(arr, arr.size(), i);
  }

  for (int n = arr.size() - 1; n >= 0; --n) {
    std::swap(arr[0], arr[n]);

    sift_down(arr, n, 0);  // sd node 0
  }
}

/// @brief Counting Sort
/// Time Complexity O(n+m)
/// Space Complexity O(m) or O(m+n)
void counting_sort(std::vector<int>& nums) {
  if (nums.empty()) {
    return;
  }

  // find max/min elements
  auto [pmin, pmax] = std::minmax_element(nums.begin(), nums.end());
  const auto hi = *pmax;
  const auto lo = *pmin;

  // Widen BEFORE subtracting: hi - lo can exceed INT_MAX
  int64_t range = static_cast<int64_t>(hi) - lo + 1;

  // Range too big relative to n: counting sort is wasteful
  if (range >= static_cast<int64_t>(100 * nums.size())) {
    std::sort(nums.begin(), nums.end());
    return;
  }

  std::vector<int> counts(range, 0);

  for (const auto n : nums) {
    counts[static_cast<size_t>(n - lo)]++;
  }

  size_t idx = 0;
  for (int64_t i = 0; i < range; ++i) {
    const int value = static_cast<int>(i + lo);
    for (int c = 0; c < counts[static_cast<size_t>(i)]; ++c) {
      nums[idx++] = value;
    }
  }
};

/// @brief Bucket Sort
/// Time Complexity O(n+k)
/// Space Complexity O(n+k)
void bucket_sort(std::vector<float>& nums) {
  size_t k = nums.size() / 2;  ///< number of buckets
  std::vector<std::vector<float>> buckets(k);

  for (float n : nums) {
    // n [0,1)
    // n * k [0, k-1]
    int i = n * k;
    buckets[i].push_back(n);
  }

  for (auto& bucket : buckets) {
    std::sort(bucket.begin(), bucket.end());
  }

  // merge
  size_t idx = 0;
  for (auto& bucket : buckets) {
    for (float n : bucket) {
      nums[idx++] = n;
    }
  }
}

// void counting_sort_digit(std::vector<int>& nums, int exp) {
//   // @TODO
//   (void)nums;
//   (void)exp;
// }

// void radix_sort(std::vector<int>& nums) {
//   int max = *(std::max_element(nums.begin(), nums.end()));

//   // exponent = 10^(k-1)
//   for (int exp = 1; exp < max; exp *= 10) {
//     counting_sort_digit(nums, exp);
//   }
// }
}  // namespace

HARNESS_BYTE("Sort", "") {
  LOG_SECTION("ALG - Sorting\n");

  auto print = [](const std::vector<int>& arr) {
    for (const auto e : arr) {
      std::cout << e << ' ';
    }
    std::cout << '\n';
  };

  const std::vector<int> input{15, 3, 42, 8, 19, 27, 4, 91};
  print(input);

  LOG_SECTION("Selection Sort");
  {
    auto arr = input;
    selection_sort(arr);
    print(arr);
  }

  LOG_SECTION("Bubble Sort");
  {
    auto arr = input;
    bubble_sort(arr);
    print(arr);
  }

  LOG_SECTION("Insertion Sort");
  {
    auto arr = input;
    insertion_sort(arr);
    print(arr);
  }

  LOG_SECTION("Quick Sort");
  {
    auto arr = input;
    if (!arr.empty()) {
      quick_sort(arr, 0, static_cast<int>(arr.size()) - 1);
    }
    print(arr);
  }

  LOG_SECTION("Merge Sort");
  {
    auto arr = input;
    if (!arr.empty()) {
      merge_sort(arr, 0, static_cast<int>(arr.size()) - 1);
    }
    print(arr);
  }

  LOG_SECTION("Quick Sort");
  {
    auto arr = input;
    if (!arr.empty()) {
      heap_sort(arr);
    }
    print(arr);
  }

  LOG_SECTION("Counting Sort");
  {
    auto arr = input;
    if (!arr.empty()) {
      counting_sort(arr);
    }
    print(arr);
  }

  LOG_SECTION("Bucket Sort");
  {
    std::vector<float> nums{0.15, 0.03, 0.42, 0.08, 0.19, 0.27, 0.04, 0.91};

    bucket_sort(nums);

    for (const auto value : nums) {
      std::cout << value << ' ';
    }
    std::cout << '\n';
  }
}