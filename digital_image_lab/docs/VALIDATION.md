# Validation record

Validated on 2 November 2026 in Linux x86-64 with GCC/G++ 13.3.0.
The code uses C99 and C++17. This is a source package; platform-specific
executables and build folders are excluded from the ZIP.

| Check | Result |
|---|---|
| Reference build, `bash build.sh` | Passed with `-Wall -Wextra -Wpedantic`; no warnings |
| C++ test runner | All 10 groups passed |
| C/C++ linkage | C source compiled separately with the C compiler and linked into C++ |
| Known-value tests | RGB/YCbCr vectors, endian words, NV12/I420/NV21 and UYVY byte sequences passed |
| RGB conversion grid | 16,384 combinations across 2 matrices and 2 ranges; at most 2 code values of error per channel |
| CLI integration | 58 runs passed, including all 11 output formats and 4 input formats |
| Row padding | Checked at alignments 1, 7 and 64 in CLI runs; guard bytes preserved |
| Invalid input | Dimensions, format names, ranges, numeric values and unknown options rejected |
| Config priority | CLI overrides config even when CLI options appear first |
| Existing output | Nonempty output directory rejected; original bytes preserved |
| Motion | Frame bytes differ and simulated timestamps advance correctly |
| Student build | Compiles; unfinished exercises produce expected test failures |
| Generated examples | All 18 BMP files decoded successfully using independent Pillow loading |
| Address/undefined-behavior checks | All 10 groups passed with ASan and UBSan; no reported memory/UB issues |

LeakSanitizer could not run in the instrumented host environment (it reported
that leak checking is unsupported under ptrace). ASan/UBSan were rerun with
`ASAN_OPTIONS=detect_leaks=0`. No claim of leak-check coverage is made.

Windows/PowerShell, macOS and the CMake-generated build were not executed on
this host. Build files and commands are supplied for those environments.
The direct GCC build exercises the same application and test source files.

The tests validate an educational implementation, not compliance with a camera
driver ABI or a complete video/color standard. The independent plane-alignment,
rounding, chroma-filter and synthetic-sensor assumptions are documented in
`FORMAT_NOTES.md`.
