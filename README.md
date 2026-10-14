# cpp-bytes

Learn C++ one byte at a time.

A C/C++ learning lab: ~100 small, runnable learning bytes covering modern C++ (C++20), design patterns,
concurrency, sockets and embedded basics - built with CMake, GoogleTest, cppcheck and lcov, with
Docker and GitHub Actions for CI/CD.

Each runnable example is a **learning byte**: one focused piece of C++ knowledge. Together, these
bytes make up **cpp-bytes**. Define a byte with `HARNESS_BYTE` from `harness/Byte.h`; the harness
registers it and makes it available through the menu and command line.

Every byte lives in one file, explains itself in a header comment, and can be run on its own.
New to the material? Follow the [learning path](docs/learning-path.md). Bytes marked `[draft]`
are scaffolds waiting to be written - [docs/cpp-standards-coverage.md](docs/cpp-standards-coverage.md)
lists what C++11 - C++23 features the lab covers and which ones are still open.

---
## 1. Quick start

```bash
./scripts/run.sh          # build + static analysis + tests + interactive menu
```

or step by step:

```bash
cmake -S . -B build
cmake --build build -j
./build/bin/cpp_bytes           # interactive menu
./build/bin/cpp_bytes --help    # command line
```

### Quick scratch debugging

Paste a standalone program with its own `main()` into `src/debug.cpp`. In VS Code,
select **(gdb) Scratch Debug (src/debug.cpp)** and press F5. The launch builds only
`scratch_debug` in Debug mode and stops at entry so you can step through the code.

You can also build and run it from a terminal:

```bash
cmake -S . -B build/debug -DCMAKE_BUILD_TYPE=Debug
cmake --build build/debug --target scratch_debug
./build/debug/bin/scratch_debug
```

The scratch target is excluded from normal builds and does not link the learning bytes.

**Project hierarchy**

```
src/
  harness/     infrastructure for registering and running learning bytes
    include/harness/  public API: HARNESS_BYTE, LOG..., registry, menu, runner
    src/       implementation
  main.cpp     entry point: command line and menu
  core/        C++ language and standard library examples (incl. templates)
  dp/          design patterns (behavioral, creational, structural) and C++ idioms
  controller/  control algorithms (PID)
  socket/      POSIX TCP sockets
  ap/          architecture patterns (MVC, MVVM) as GTK4 apps
  demo/        standalone demos (dlopen plugin)
  embedded/    bare-metal ARM example (own build script)
tests/         GoogleTest unit tests and a gtest/gmock primer
cmake/         CMake modules and helpers
docs/          documentation, Doxygen config and UML diagrams
scripts/       build, coverage and scaffolding scripts
```

---
## 2. Exploring the bytes

### 2.1. Interactive menu

The menu mirrors the folders below `src/`:

```
------------------------------------------------------------------------
 cpp-bytes / core / smart_pointer   (3 examples)
------------------------------------------------------------------------
   1. Shared                      std::shared_ptr: reference counting, ...
   2. Unique                      std::unique_ptr: ownership, moves, ...
   3. Weak                        std::weak_ptr: lock/expired, ...
------------------------------------------------------------------------
 <number> open    0 back    <text> search    ? help    q quit
```

Type a number to open a folder or run an example, `0` to go back, `q` to quit, or any text to
search ids and descriptions.

### 2.2. Command line

```bash
./build/bin/cpp_bytes --list                        # every example
./build/bin/cpp_bytes --list pointer                # filter id or description
./build/bin/cpp_bytes --run core/smart_pointer/Weak # run one example by id
./build/bin/cpp_bytes --run weak                    # a filter matching exactly one
./build/bin/cpp_bytes --run-all dp/behavioral       # all examples in a folder
./build/bin/cpp_bytes --plain --run-all             # no log prefixes, no colors
```

Debug builds prefix every log line with `[time][file:line][function]` so you can see where output
comes from. Release builds (`-DCMAKE_BUILD_TYPE=Release`) and `--plain` print only the message.

### 2.3. Interactive examples

Examples marked `[interactive]` need a human or a second process and are skipped by `--run-all`
and by the tests. For instance, run `socket/simple_tcp/SimpleTCPServer`, then in another terminal:

```bash
telnet localhost 8080     # or: nc localhost 8080, or run socket/simple_tcp/SimpleTCPClient
```

Type lines to have them echoed, `Q` to disconnect, `SHUTDOWN` to stop the server.
`socket/simple_tcp/LoopbackEcho` shows the same client/server exchange inside one process.

---
## 3. Adding a byte

```bash
./scripts/new_example.sh core/utils Span "std::span: a view over contiguous memory"
cmake --build build && ./build/bin/cpp_bytes --run core/utils/Span
```

By hand, a complete byte is:

```cpp
#include "harness/Byte.h"
#include "harness/Logger.h"

namespace {
void demo() {
  LOG_SECTION("Basics");
  LOG_S("1 + 2 = " << 1 + 2);
}
}  // namespace

HARNESS_BYTE("Span", "std::span: a view over contiguous memory") { demo(); }
```

No CMake edit is needed: every `.cpp` in a module folder is compiled, and the menu group comes
from the folder. See [docs/adding-examples.md](docs/adding-examples.md) for the conventions and
[docs/README.md](docs/README.md) for the topic index.

---
## 4. Dependencies

- **g++ >= 13** (or clang++ >= 16) with C++20 support, **CMake >= 3.16**, **git**
- Optional: `libgtkmm-4.0-dev` (GUI apps), `cppcheck`, `clang-tidy`, `clang-format`, `lcov` or
  `gcovr`, `valgrind`, `gdb`, `gcc-arm-none-eabi` + `qemu-system-arm` (bare-metal example)

```bash
sudo apt-get update
sudo apt-get install -y g++ cmake ninja-build git cppcheck clang-tidy clang-format \
                        lcov python3-gcovr valgrind gdb libgtkmm-4.0-dev
```

GoogleTest is downloaded automatically at configure time (needs network on the first configure;
use `-DCPPBYTES_BUILD_TESTS=OFF` to skip it).

---
## 5. Build options

| Option | Default | Meaning |
|---|---|---|
| `CMAKE_BUILD_TYPE` | `Debug` | `Debug`, `Release`, `RelWithDebInfo` |
| `CPPBYTES_BUILD_TESTS` | `ON` | unit tests and one smoke test per example |
| `CPPBYTES_BUILD_DEMOS` | `ON` | standalone demos in `src/demo` |
| `CPPBYTES_BUILD_GUI` | `AUTO` | GTK4 apps in `src/ap`: `AUTO`, `ON`, `OFF` |
| `CPPBYTES_BUILD_DOCS` | `ON` | add the `docs` target when doxygen is installed |
| `CPPBYTES_DOCS_WARNINGS_AS_ERRORS` | `OFF` | fail the `docs` target on Doxygen warnings |
| `CPPBYTES_ENABLE_SANITIZERS` | `OFF` | AddressSanitizer + UndefinedBehaviorSanitizer |
| `CPPBYTES_WARNINGS_AS_ERRORS` | `OFF` | `-Werror` |
| `ENABLE_COVERAGE` | `OFF` | `--coverage` for lcov/gcovr |

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCPPBYTES_BUILD_GUI=OFF
```

---
## 6. Testing

```bash
ctest --test-dir build -j --output-on-failure     # everything
ctest --test-dir build -L unit                    # GoogleTest unit tests
ctest --test-dir build -L example                 # run every example once
ctest --test-dir build -R 'example:dp/'           # only the design patterns
./build/bin/cpp_bytes_unit_test --gtest_filter='Registry*'
```

- Unit tests live in `tests/`; any `*Test.cpp` file is picked up automatically. `tests/gtest_primer`
  doubles as a GoogleTest/GoogleMock tutorial (see [tests/README.md](tests/README.md)).
- Smoke tests (`example:<id>`) are generated from the executable itself, so a new example is
  tested as soon as it exists.

**Sanitizers** catch memory errors, leaks and undefined behavior:

```bash
cmake -S . -B build-asan -DCPPBYTES_ENABLE_SANITIZERS=ON
cmake --build build-asan -j && ctest --test-dir build-asan -j
```

**Memory leaks with valgrind**:

```bash
valgrind --leak-check=full ./build/bin/cpp_bytes --plain --run-all core/class
```

---
## 7. Static analysis, formatting and coverage

```bash
# cppcheck (-I src/harness/include is required so the HARNESS_BYTE macro can be expanded)
cppcheck --enable=warning,style,performance,portability --inconclusive --inline-suppr --quiet \
         --error-exitcode=1 -I src/harness/include --suppressions-list=.cppcheck-suppressions ./src

# clang-tidy (configured by .clang-tidy)
clang-tidy -p build $(git ls-files 'src/*.cpp')

# clang-format (Google-based style, .clang-format)
git ls-files '*.cpp' '*.h' | xargs clang-format -i

# coverage reports
./scripts/gen_coverage_lcov.sh      # or ./scripts/gen_coverage_gcovr.sh
```

Intentional findings in teaching examples are listed in `.cppcheck-suppressions`.

---
## 8. API documentation (Doxygen)

```bash
sudo apt-get install doxygen graphviz     # graphviz is optional (class diagrams)
cmake --build build --target docs         # -> build/docs/html/index.html
```

The site has the README as its front page, the guides as "Related Pages" and every source file
browsable and cross-linked. `.github/workflows/docs.yml` regenerates it on every push and publishes
it to GitHub Pages from `master`. Setup and the wiki recipe: [docs/doxygen.md](docs/doxygen.md).

---
## 9. The other programs

| Program | Run | Documentation |
|---|---|---|
| GTK4 apps | `./build/bin/ap`, `mvc_ap`, `mvvm_ap` | [src/ap/README.md](src/ap/README.md) |
| dlopen plugin demo | `./build/bin/demo_dlopen` | [src/demo/dlopen/README.md](src/demo/dlopen/README.md) |
| Bare-metal ARM (QEMU) | `cd src/embedded && ./run.sh` | [src/embedded/README.md](src/embedded/README.md) |

---
## 10. Debugging with VS Code

1. Install the *C/C++ Extension Pack* and `gdb` (`sudo apt install gdb`).
2. Press **F5**. `.vscode/launch.json` builds `build/debug` through the task in
   `.vscode/tasks.json` and starts `build/debug/bin/cpp_bytes` under gdb.

| Shortcut | Action |
|---|---|
| F5 | start debugging |
| Ctrl + F5 | run without debugging |
| Ctrl + Shift + D | open the debug panel |
| Ctrl + Shift + B | build |

To debug a single example without the menu, set `"args": ["--run", "core/smart_pointer/Weak"]` in
`launch.json`.

---
## 11. Docker

```bash
# Build the image (swap DOCKER_USERNAME for your account)
docker build -t DOCKER_USERNAME/cpp-bytes .
docker image ls

# Open a shell inside the image
docker run -it --rm DOCKER_USERNAME/cpp-bytes:latest /bin/bash

# Push it (CI uses urboob21/cpp-bytes:latest)
docker push DOCKER_USERNAME/cpp-bytes
```

`-i` keeps stdin open, `-t` allocates a terminal, `--rm` removes the container when it exits.

---
## 12. Troubleshooting

| Symptom | Fix |
|---|---|
| `gtkmm-4.0 not found` | `sudo apt install libgtkmm-4.0-dev`, or configure with `-DCPPBYTES_BUILD_GUI=OFF` |
| FetchContent cannot download GoogleTest | configure with `-DCPPBYTES_BUILD_TESTS=OFF` |
| `Does not match the generator used previously` | delete the `build/` directory and configure again |
| `registry error: duplicate example id ...` | two `HARNESS_BYTE` names collide in one folder |
| cppcheck reports `syntax error` on `HARNESS_BYTE` | add `-I src/harness/include` so the macro can be expanded |
| `push access denied` when pushing the image | `docker login` first |

---
## 13. Evaluating the executable

```bash
size ./build/bin/cpp_bytes
```

```
   text    data     bss     dec     hex filename
 xxxxxx    xxxx    xxxx  xxxxxx   xxxxx ./build/bin/cpp_bytes
```

- `.text`: executable code, including inlined and template code, constants and string literals
- `.data`: initialized global and static variables
- `.bss`: uninitialized global and static variables

---
EOF
