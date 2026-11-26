# Pixel formats and implementation decisions

## Mapping back to your slides

| Slides | Concept | Where to practice |
|---|---|---|
| 5–8 | Digital images and file formats | Raw pixels versus BMP preview |
| 10–13 | Bpp, bit depth, size, endianness, stride | C exercises 1–2; JSON plane descriptions |
| 17–19 | Sensors, Bayer pattern and demosaicing | RGGB simulation; C++ exercise 7 |
| 20–21 | Packed/planar RGB; unpacked RAW10 | RGB24, BGR24, RGBP; two RAW10 byte orders |
| 23–27 | YUV, sampling and layouts | Matrix/range selection and chroma averaging |
| 28–33 | I444, I422, NV16, UYVY, I420, NV12 | Output encoder and decoder |
| 34–35 | Chroma reduction | Box averaging, exercises 5 and 8 |
| 36–39 | Color conversion and clamping | C exercises 3–4 |

## Clarifications when turning the slides into code

- **Stride is in bytes; width is in pixels.** Compare stride to active row
  bytes, not directly to width, unless each pixel happens to occupy one byte.
- **Padding need not be zero.** This lab fills raw-buffer padding with `0xCD`
  so indexing mistakes are visible. A real device defines its own requirements.
- **Stored bits and meaningful bits differ.** Here RAW10 means ten useful
  low bits within a sixteen-bit word. Packed ten-bit formats also exist.
- **A means alpha** in names such as ARGB; it does not mean “addressable.”
- **Bayer is a mosaic.** A sensor location supplies one sampled channel;
  the demosaicer estimates the other two channels.
- **Digital “YUV” files usually store Y′CbCr code values.** This lab names Cb
  as U and Cr as V. U is the blue-difference channel; V is the red-difference
  channel. Do not write signed analog U/V values directly into an 8-bit NV12
  buffer using a cast.
- **Matrix and quantization range are separate settings.** Knowing that bytes
  are NV12 does not specify their color interpretation.
- **BT.601/709 here select conversion coefficients.** This is not a complete
  gamut, transfer-function or ICC color-management implementation. A standard's
  common SD/HD use is not a hard pixel-resolution limit in this lab.

The mathematical convention is fully specified in exercises 3–4. Limited
range uses Y 16–235 and chroma 16–240, centered at 128. Full range uses the
explicit `128 + 255*C` chroma convention, clamps to byte limits, and rounds
half upward. Other libraries can differ by a code value because of scaling,
fixed-point coefficients and rounding choices.

## Supported camera inputs

| CLI name | Stored bytes/pixel | Meaningful sample depth | Arrangement |
|---|---:|---:|---|
| `rgb24` | 3 | 8 per channel | R,G,B interleaved |
| `rggb8` | 1 | 8 | RGGB mosaic |
| `rggb10le` | 2 | 10 | RGGB, low ten bits, low byte first |
| `rggb10be` | 2 | 10 | RGGB, low ten bits, high byte first |

The LE RAW10 layout follows the unpacked ten-bit storage convention illustrated
in the kernel documentation [3]. The BE variant is a lab-defined byte-order
exercise, not a claim that a particular camera exposes a matching V4L2 format.
RGB channel order is a different concept from word endianness.

The generator makes an 8-bit synthetic scene, then mosaics it. For RAW10 it
expands a sample `v` using `(v*1023+127)/255`. That teaches byte order and storage;
it does not create additional scene precision. Pixel data is deterministic,
including moving-scene positions for a given frame index.

## Supported output layouts

Let W and H be the image dimensions. Sizes below exclude padding and assume
8-bit components. Raw rows run left to right, top to bottom.

| CLI name | Planes / byte order | Chroma sampling | Tight bytes/frame |
|---|---|---|---:|
| `rgb24` | RGB RGB ... | — | 3WH |
| `bgr24` | BGR BGR ... | — | 3WH |
| `rgbp` | all R, all G, all B | — | 3WH |
| `gray8` | one full-range gray plane | — | WH |
| `i444` | Y, then U, then V | 4:4:4 | 3WH |
| `i422` | Y, then U, then V | 4:2:2 | 2WH |
| `nv16` | Y, then UV UV ... | 4:2:2 | 2WH |
| `uyvy` | U0 Y0 V0 Y1 ... per pair | 4:2:2 | 2WH |
| `i420` | Y, then U, then V | 4:2:0 | 3WH/2 |
| `nv12` | Y, then UV UV ... | 4:2:0 | 3WH/2 |
| `nv21` | Y, then VU VU ... | 4:2:0 | 3WH/2 |

4:2:2 requires even W here. 4:2:0 requires even W and H. Odd dimensions are
rejected rather than silently cropped or rounded. Non-subsampled formats allow
odd dimensions. The lab's overall supported dimensions are 2–4096 by 2–2160.

## Strides and plane offsets

Each output plane independently rounds its active row bytes up to the configured
alignment. Planes follow one another in a single byte vector. A plane starts at
the end of the preceding plane, including all its padding.

```text
stride       = round_up(row_bytes, alignment)
plane_bytes  = stride * rows
next_offset  = current_offset + plane_bytes
byte_address = plane.offset + row * plane.stride + byte_column
```

The JSON is authoritative for this lab. Some hardware APIs require relationships
between plane strides; for example, a contiguous planar YUV420 allocation may
require chroma stride to be half the luma stride. **The lab's independently
aligned I420 planes do not promise that relationship.** Layout names describe
sampling and component ordering, not a negotiated driver buffer contract.
Use `--align 1` for tightly packed raw files intended for external viewers, and
specify dimensions, pixel format, matrix and range in that viewer. BMP previews
are the simplest way to inspect output without external format assumptions.

**Example: 642×480, 64-byte alignment**

| Format / plane | Active row bytes | Stride | Rows | Offset | Plane bytes |
|---|---:|---:|---:|---:|---:|
| NV12 Y | 642 | 704 | 480 | 0 | 337,920 |
| NV12 UV | 642 | 704 | 240 | 337,920 | 168,960 |
| I420 Y | 642 | 704 | 480 | 0 | 337,920 |
| I420 U | 321 | 384 | 240 | 337,920 | 92,160 |
| I420 V | 321 | 384 | 240 | 430,080 | 92,160 |

NV12 totals 506,880 stored bytes. I420 totals 522,240. Both contain 462,240
active bytes. Average active bits/pixel (12) alone cannot predict a padded
buffer's size.

## Processing and preview choices

The implementation uses a 3×3 same-color neighborhood for Bayer interpolation.
It skips out-of-bounds neighbors at edges. It does not emulate optical filtering,
sensor response, noise, black level or color correction. It treats generated
RGB values as code values, so gain is not linear-light exposure compensation.

YUV encoding uses a box average of quantized chroma: two horizontal samples for
4:2:2, four samples for 4:2:0. The decoder repeats chroma over the corresponding
block, without a more sophisticated reconstruction filter. This defines the
lab's sampling positions and makes expected bytes easy to calculate. Production
systems can use different chroma siting and filters.

All YUV formats share the same color-conversion functions. RGB24, BGR24 and RGBP
are lossless rearrangements of the processed pixels. Gray8 intentionally loses
color and always stores full-range gray, regardless of the YUV range setting.

`roundtrip_rgb_mae` is mean absolute channel error between the processed RGB and
decoded output. `roundtrip_max_channel_error` is the largest single-channel
difference. These are code-value comparisons, not perceptual quality scores or
sensor-fidelity measurements.

`cpu_pipeline_ms` covers generation, sensor decoding, processing, encoding and
output decoding. It excludes file writes and optional pacing. Timestamps are
simulated (`index/fps`), not hardware capture timestamps. The synchronous loop
does not implement queues or frame dropping.

## Configuration and limits

Defaults apply first, then the config file, then command-line overrides.
CLI overrides take precedence even if they appear before `--config`. Config
files use `key=value`, full-line `#` comments, and no inline comments or quotes.
Paths are relative to the process's current directory, not the config file.

The CLI checks dimensions, even-dimension rules, finite numbers, format names,
gain 0–8, brightness -255–255, alignment 1–4096, FPS 0.1–1000 and frame count
1–10000. The last two limits protect timestamp arithmetic and bound a run.
The program refuses nonempty output directories. An I/O error can leave a
partially written run; use a fresh directory for the next attempt.

## Primary references

These were checked while translating the supplied deck into runnable code.
The application does not download them or depend on a Linux camera stack.

1. Linux kernel, [planar YUV formats](https://docs.kernel.org/userspace-api/media/v4l/pixfmt-yuv-planar.html): component order, sampling and stride conventions.
2. Linux kernel, [colorspace details](https://docs.kernel.org/userspace-api/media/v4l/colorspaces-details.html) and [colorspace definitions](https://docs.kernel.org/userspace-api/media/v4l/colorspaces-defs.html): digital encoding and quantization.
3. Linux kernel, [unpacked 10-bit Bayer formats](https://docs.kernel.org/userspace-api/media/v4l/pixfmt-srggb10.html): 10 useful bits in 16-bit LE storage.
4. CMake, [command-line manual](https://cmake.org/cmake/help/latest/manual/cmake.1.html): configure and build commands.

The original PowerPoint remains your lesson reference and is not duplicated
inside this lab package.
