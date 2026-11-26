# Digital Image Camera Lab

A runnable **C99 + C++17** lab based on `Overview_Digital_Image.pptx` (40 slides).
You simulate a camera, process its pixels, choose an output pixel format, then
inspect both the bytes and a viewable image. No camera, OpenCV, or image library
is required. The application uses only the C/C++ standard libraries.

**Start by running the reference. Then implement the eight exercises.**

## What you will build

1. A simulated camera creates RGB24 or RGGB Bayer frames, with independent input stride.
2. Bayer decoding reconstructs RGB. RAW10 can use little- or big-endian words.
3. Processing applies gain, brightness, optional grayscale, and horizontal flip.
4. The encoder writes the selected pixel layout with configurable row alignment.
5. The program decodes those output bytes to a BMP preview and reports the error.

| Setting | Choices |
|---|---|
| Camera input | `rgb24`, `rggb8`, `rggb10le`, `rggb10be` |
| Scene | `bars`, `gradient`, `checker`, `moving`, `alpine`, `sunset` |
| Output pixel format | `rgb24`, `bgr24`, `rgbp`, `gray8`, `i444`, `i422`, `nv16`, `uyvy`, `i420`, `nv12`, `nv21` |
| Color conversion | BT.601 / BT.709 coefficients; full / limited digital YCbCr range |
| Processing | Gain, brightness offset, grayscale, horizontal flip |
| Buffer layout | Width, height, input alignment, output alignment |
| Sequence | Number of frames, simulated FPS, optional real-time pacing |
| Files | Raw output, metadata JSON, before/after BMPs, optional sensor dump |

`nv12` is a **pixel-memory layout**. BMP is a **file format**. Each run saves raw
pixels in your selected layout and BMPs for easy viewing. JPEG/PNG compression
and MP4 encoding are later extensions, not implemented here.

## Build and run on Windows

Extract the ZIP first. Open PowerShell in the extracted `digital_image_lab`
folder (the folder that contains this README).

### Option A: CMake with your C++ toolchain

Requirements: CMake 3.20+ and a compiler with C++17 support. For Visual Studio,
use the C++ build tools and a Developer PowerShell with CMake available. For
MinGW, the included script in Option B avoids CMake entirely.

```powershell
cmake -S . -B build
cmake --build build --config Release
.\build\bin\lab_tests.exe all
.\build\bin\image_lab.exe --config configs/demo.cfg
Start-Process .\output\demo\frame_0000_preview.bmp
```

The CMake file keeps executables in `build/bin` for both single- and multi-config
generators. If you change compilers, configure a new build folder.

### Option B: MinGW-w64 GCC and G++ on PATH

```powershell
.\build.ps1
.\build\bin\lab_tests.exe all
.\build\bin\image_lab.exe --config configs/demo.cfg
```

The PowerShell script checks compiler failures and stops immediately. If local
PowerShell policy blocks scripts, use the CMake commands; no policy change is
required by this lab. Windows instructions are supplied, but this release was
compiled and executed on Linux with GCC 13.3, not on Windows.

## Build and run on Linux / macOS

Use a C compiler and a C++17 compiler (including `std::filesystem` support):

```bash
bash build.sh
./build/bin/lab_tests all
./build/bin/image_lab --config configs/demo.cfg
```

Or use CMake:

```bash
cmake -S . -B build-cmake -DCMAKE_BUILD_TYPE=Release
cmake --build build-cmake
ctest --test-dir build-cmake --output-on-failure
./build-cmake/bin/image_lab --config configs/demo.cfg --out-dir output/cmake_demo
```

## First experiments

For PowerShell, set this variable once:

```powershell
$exe = ".\build\bin\image_lab.exe"
```

**1. Look at memory without demosaicing.**

```powershell
& $exe --input rgb24 --width 4 --height 4 --format nv12 --align 1 --out-dir output/tiny_nv12
Get-Content output/tiny_nv12/frame_0000.json
Format-Hex output/tiny_nv12/frame_0000.raw
```

The tight NV12 output is 24 bytes: 16 Y bytes followed by 8 interleaved U/V bytes.

**2. Add padding.**

```powershell
& $exe --input rgb24 --width 4 --height 4 --format nv12 --align 8 --out-dir output/padded_nv12
```

The same active pixels now occupy 48 stored bytes. Padding contains `0xCD`, so
an incorrect row address is easier to spot.

**3. Simulate the sensor and adjust the image.**

```powershell
& $exe --input rggb10le --width 640 --height 480 --pattern gradient --gain 1.2 --brightness 10 --format nv12 --out-dir output/bright
```

**4. Change only the output layout.**

```powershell
& $exe --input rgb24 --pattern bars --format i420 --out-dir output/i420
& $exe --input rgb24 --pattern bars --format uyvy --out-dir output/uyvy
```

**5. Generate a short moving sequence.**

```powershell
& $exe --config configs/motion.cfg
```

**6. Explore two nature scenes.**

For **real downloaded photographs**, see [photos and attribution](photos/README.md).
Run `--config configs/alpine_photo.cfg` or `--config configs/sunset_photo.cfg`.
Their prepared RGB input passes through the same processing and output encoder.

The illustrated alpine lake and ocean sunset are generated entirely in C++.
Both configs use 960×640 RGB camera input and NV12 output. Open the saved
[alpine preview](samples/08_alpine_nv12/preview.png) and
[sunset preview](samples/09_sunset_nv12/preview.png), or generate them yourself:

```powershell
& $exe --config configs/alpine.cfg
& $exe --config configs/sunset.cfg
```

Try `--input rggb10le` to simulate a Bayer sensor, `--format rgb24` to avoid
chroma subsampling, or `--gray true` to compare the landscapes in grayscale.
Supply a new `--out-dir` when running another variation.

On Linux/macOS, replace `& $exe` with `./build/bin/image_lab`. Use a new output
directory for every experiment. The program rejects nonempty output directories
to preserve earlier results. `--help` lists every option.

## Understand the files

| File | Meaning |
|---|---|
| `frame_0000_input.raw` | Simulated camera bytes, including input padding |
| `frame_0000_processed.bmp` | RGB after demosaicing and requested processing |
| `frame_0000.raw` | Encoded output pixels, including output padding |
| `frame_0000.json` | Dimensions, format, matrix/range, plane offsets/strides, settings and metrics |
| `frame_0000_preview.bmp` | Image reconstructed from the encoded output bytes |

The raw file has no header. Keep it with its JSON. Raw rows run top to bottom;
the BMP writer uses standard bottom-up BGR rows. Compare the two BMPs to see the
effect of output quantization and chroma subsampling. Reported RGB error compares
the processed image with the decoded output, so it does **not** measure the
demosaicing error relative to the original generated scene.

## Implement the exercises

The working answers live in `reference/`. Your starter files are in `exercises/`.
They compile but intentionally fail tests until completed.

```powershell
cmake -S . -B build-student -DLAB_STUDENT=ON
cmake --build build-student --config Release
.\build-student\bin\lab_tests.exe stride
```

With MinGW, run `.\build.ps1 student`. With GCC/Clang on Linux/macOS, run
`bash build.sh student`, then `./build-student/bin/lab_tests stride`.

| Exercise | Implement | Test group |
|---|---|---|
| 1 | Row alignment, padding arithmetic, overflow handling in C | `stride` |
| 2 | Read 10-bit samples from 16-bit LE/BE words in C | `raw10` |
| 3 | RGB to digital YCbCr in C | `rgb_to_yuv` |
| 4 | Digital YCbCr to RGB in C | `yuv_to_rgb` |
| 5 | Chroma box averaging in C | `average` |
| 6 | Gain, brightness and clipping in C | `processing` |
| 7 | Bayer demosaicing in C++ | `demosaic` |
| 8 | I420/NV12/NV21 addressing and packing in C++ | `pack420` |

Rebuild after each edit. `layout` and `formats` are integration groups. Read
[the lab guide](docs/LAB_GUIDE.md) for instructions, expected values, and a final
assignment. Read [format notes](docs/FORMAT_NOTES.md) before interpreting raw files.

## Project map

| Path | Purpose |
|---|---|
| `include/lab/pixel_ops.h` | Small C API callable from C++ |
| `include/lab/image.hpp` | Frame, plane, camera, and pipeline interfaces |
| `src/camera.cpp` | Scene generator, camera buffer, RGB processing |
| `src/formats.cpp` | Layout allocation, encoders and decoders |
| `src/io.cpp` | Raw, BMP, and JSON writers |
| `src/main.cpp` | Config/CLI parsing and finite frame loop |
| `reference/` / `exercises/` | Working implementations / student TODOs |
| `tests/test_lab.cpp` | Known-value, layout, padding and conversion tests |
| `tests/check_cli.py` | Optional Python standard-library integration checks |
| `samples/` | Small generated outputs and a comparison image |

## Scope

This is a CPU learning pipeline. FPS sets simulated timestamps; `realtime=true`
adds pacing but offers no timing guarantee. It does not implement drivers, DMA,
MIPI packets, camera noise/optics, true sensor color calibration, or an ISP's
linear-light processing. The Bayer source samples an 8-bit synthetic scene;
RAW10 expands those values into 10-bit words to teach storage, without adding
new scene precision. Production color management and higher-quality chroma
filters are separate topics. All these boundaries are explicit extension tasks.

## Validation

Run `lab_tests all` to check the ten test groups. Optionally run:

```powershell
python tests/check_cli.py build/bin/image_lab.exe
```

Python is used only by this optional test script, never by the C/C++ application.
See `docs/VALIDATION.md` for the checks actually run on this delivered version.
