#!/usr/bin/env bash
set -euo pipefail
cd -- "$(dirname -- "$0")"
mode="${1:-reference}"
if [[ "$mode" != reference && "$mode" != student ]]; then
  echo "Usage: bash build.sh [reference|student]" >&2
  exit 2
fi
impl=reference
build_dir=build
if [[ "$mode" == student ]]; then impl=exercises; build_dir=build-student; fi
mkdir -p "$build_dir/bin"
"${CC:-cc}" -std=c99 -O2 -Wall -Wextra -Wpedantic -Iinclude -c "$impl/pixel_ops.c" -o "$build_dir/pixel_ops.o"
common=( -std=c++17 -O2 -Wall -Wextra -Wpedantic -Iinclude
         src/formats.cpp src/camera.cpp src/io.cpp "$impl/demosaic.cpp" "$impl/pack420.cpp" "$build_dir/pixel_ops.o" )
"${CXX:-c++}" "${common[@]}" src/main.cpp -pthread -lm -o "$build_dir/bin/image_lab"
"${CXX:-c++}" "${common[@]}" tests/test_lab.cpp -lm -o "$build_dir/bin/lab_tests"
echo "Built $mode in $build_dir/bin"
