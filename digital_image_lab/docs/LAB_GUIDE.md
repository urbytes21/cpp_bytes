# Hands-on lab guide

Work through the reference first, then build your own implementation in
`exercises/`. Allow roughly 6–10 hours if you already know pointers, arrays,
structs, loops, and basic C++. Go more slowly if C/C++ is new to you.

The guide follows the attached deck's slide numbers, counting the title as
slide 1. Small corrections and explicit implementation choices are recorded in
`FORMAT_NOTES.md`.

## Session 0: Run the complete pipeline

Read slides 5–8. Build using the README instructions and run `configs/demo.cfg`.
Open the processed and preview BMPs. Open the JSON alongside them.

Record these facts before modifying code:

- What format does the simulated camera produce?
- Where does the program reconstruct three channels from one Bayer sample?
- How many output planes are present?
- What is the active byte count? What is the stored byte count?
- Does choosing `nv12` mean the BMP file itself contains NV12 pixels?

Expected for the default 640×480 NV12 run: two output planes, Y at offset 0,
UV at offset 307,200, both strides 640, and 460,800 bytes total. The BMP contains
decoded 24-bit BGR pixels, not an NV12 payload.

Read the frame loop in `src/main.cpp`, then follow its calls into `camera.cpp`
and `formats.cpp`. The application owns every byte through vectors. You can
replace `capture()` later without changing the processing or encoder interface.

## Exercise 1: Width is not stride

**Deck:** slides 10–13. **File:** `exercises/pixel_ops.c`.
**Function:** `lab_align_up`. **Test:** `lab_tests stride`.

Implement upward alignment for any positive number of bytes, including values
such as 7 and 100. Do not assume the alignment is a power of two. Return zero
for zero alignment or an overflow. The header documents the contract.

Use these quantities carefully:

- Width: pixels per row.
- Active row bytes: number of bytes occupied by pixels in that plane's row.
- Stride: bytes between starts of consecutive rows in that plane.
- Padding: `stride - row_bytes` per row.
- Plane size: `stride * plane_rows`.

Predict before running:

| Case | Active row bytes | Alignment | Stride | Padding per row |
|---|---:|---:|---:|---:|
| 1400 pixels, 8 stored bits/pixel | 1400 | 100 | 1400 | 0 |
| Same image | 1400 | 256 | 1536 | 136 |
| RGB24, width 5 | 15 | 8 | 16 | 1 |
| RGB24, width 5 | 15 | 7 | 21 | 6 |

**Experiment:** run width 642, height 480, format RGB24, alignment 64. Expect
1,926 active bytes per row, stride 1,984 and 952,320 total bytes. An address
such as `y * width * 3 + x * 3` skips padding incorrectly; use the actual stride.

**Completion:** all stride tests pass, and you can calculate the second row's
address without reading the reference implementation.

## Exercise 2: RAW10 and byte order

**Deck:** slides 12, 17–21. **Function:** `lab_load_raw10`.
**Test:** `lab_tests raw10`.

This lab's RAW10 stores a sample in the low 10 bits of a 16-bit word. It is
unpacked RAW10, not a four-pixels-in-five-bytes transport packing.

For decimal 837 (`0x0345`), bytes are `45 03` in little endian and `03 45` in
big endian. Assemble the word with shifts and OR, then mask it with `0x03FF`.
Do not cast a byte pointer to a `uint16_t*`; that hides host endianness and can
violate alignment requirements.

**Experiment:** run `configs/raw10.cfg`, then override `--input rggb10be` and
use a different output directory. The input byte order changes, but the decoded
BMPs must match. At 642×480 and input alignment 64, expect input row bytes 1,284,
stride 1,344 and 645,120 stored bytes.

**Completion:** both endian vectors and the unused-high-bits test pass.

## Exercise 3: RGB to digital YCbCr

**Deck:** slides 23–27 and 36–39. **Function:** `lab_rgb_to_yuv`.
**Test:** `lab_tests rgb_to_yuv`.

The API name uses the common abbreviation YUV; its byte values are digital
Y′CbCr. Normalize R′, G′, B′ by dividing their 0–255 codes by 255. For the selected
matrix, let `Kg = 1 - Kr - Kb` and calculate:

```text
y  = Kr*r + Kg*g + Kb*b
cb = (b - y) / (2*(1 - Kb))
cr = (r - y) / (2*(1 - Kr))
```

| Matrix | Kr | Kb |
|---|---:|---:|
| BT.601 | 0.2990 | 0.1140 |
| BT.709 | 0.2126 | 0.0722 |

For limited range, encode `Y = 16 + 219*y`, `U = 128 + 224*cb`, and
`V = 128 + 224*cr`. For this lab's full-range convention, encode `Y = 255*y`,
`U = 128 + 255*cb`, and `V = 128 + 255*cr`. Clamp to the relevant byte ranges
and round half upward. Keep calculations in floating point until quantization.

**Known answers:**

| Input RGB | Matrix/range | Output Y,U,V |
|---|---|---|
| Black (0,0,0) | BT.601 limited | 16,128,128 |
| White (255,255,255) | BT.709 limited | 235,128,128 |
| Red (255,0,0) | BT.601 limited | 81,90,240 |
| Red (255,0,0) | BT.709 limited | 63,102,240 |
| Red (255,0,0) | BT.601 full | 76,85,255 |

**Experiment:** capture RGB color bars, output I444 and change only `--matrix`.
The raw values change. Correctly decoded previews remain close because the
decoder uses the matching matrix from the frame.

**Completion:** all known vectors pass. Explain why neutral chroma is 128,
not 0, in this byte representation.

## Exercise 4: YCbCr back to RGB

**Function:** `lab_yuv_to_rgb`. **Test:** `lab_tests yuv_to_rgb`.

Undo the range offsets and scales first. Then reconstruct:

```text
r = y + 2*(1-Kr)*cr
b = y + 2*(1-Kb)*cb
g = (y - Kr*r - Kb*b) / Kg
```

Scale to 0–255, clamp and round. In particular, subtraction must happen in
floating point or signed arithmetic: `Y - 16` must not wrap as an unsigned byte.

**Experiment:** compare a full-range encoded frame decoded as limited range
by temporarily changing `Frame::range` in a local experiment. Expect darker
shadows and clipping. Restore the correct metadata afterwards.

**Completion:** limited black, white, red and full-range neutral gray pass.
After all dependencies are finished, `formats` checks thousands of RGB values
with a maximum two-code-value error for the no-subsampling round trip.

## Exercise 5: Average chroma without overflow

**Deck:** slides 25–35. **Function:** `lab_average`.
**Test:** `lab_tests average`.

Implement a rounded mean for one to four bytes. Accumulate in a wider integer.
Four samples of 255 must average to 255. The average of 0 and 255 is 128.
The public contract returns zero for count zero or count greater than four.

This implementation converts RGB to full-resolution YUV first, then averages
already quantized chroma. A different ordering can differ by one code value.
4:2:2 averages horizontal pairs; 4:2:0 averages 2×2 blocks. The preview decoder
replicates each stored chroma sample over its original block.

**Experiment:** capture `checker` using `--input rgb24`. Compare I444 with
NV12. Adjacent red and blue pixels lose much of their independent color in
4:2:0, even though every pixel still has its own Y sample. Use RGB input here to
isolate chroma loss from Bayer reconstruction artifacts.

**Completion:** arithmetic tests pass, and you can explain why subsampling
does not preserve all original RGB colors.

## Exercise 6: Add processing and clipping

**Function:** `lab_adjust_channel`. **Test:** `lab_tests processing`.

Implement `round(clamp(value * gain + offset, 0, 255))`. Processing order is:
gain and offset, then optional grayscale, then optional horizontal flip.
Grayscale uses full-range luma for the chosen matrix.

Try `--gain 1.2 --brightness 20`, `--gray true`, and `--flip-x true` separately.
Predict the output of `(100, gain=1.5, offset=10)` before running: 160.

**Completion:** clipping tests pass, and the grayscale preview has equal RGB
channels. This is a code-value adjustment, not a physically accurate exposure
operation on linear sensor light.

## Exercise 7: Reconstruct Bayer RGB

**Deck:** slides 17–19. **File:** `exercises/demosaic.cpp`.
**Test:** `lab_tests demosaic`. **Dependencies:** exercises 1 and 2.

The repeating pattern, starting at the top-left pixel, is:

| | even x | odd x |
|---|---|---|
| even y | R | G |
| odd y | G | B |

At each pixel, preserve its measured channel. For each missing channel,
average neighbors of that color within a 3×3 window. At a border, skip invalid
neighbors and divide by the number that remains. Do not clamp a coordinate to
the image border because the new coordinate may have a different Bayer color.

Read through `input.stride`. For RAW10, interpolate the 10-bit samples first,
then map each result to 8-bit using `(value*255 + 511)/1023` with integer division.
The tests include a constant-color Bayer buffer: it must reconstruct
`R=200,G=100,B=50` everywhere, including all four corners.

**Experiment:** compare RGB and Bayer capture of the same bars. Bayer edges
show interpolation effects. This simple algorithm prioritizes clear indexing
over image quality.

**Completion:** borders, measured values and equivalent LE/BE scenes pass.

## Exercise 8: Write I420, NV12 and NV21

**Deck:** slides 27, 32–35. **File:** `exercises/pack420.cpp`.
**Test:** `lab_tests pack420`. **Dependencies:** exercises 1 and 5.

The function receives a full-resolution YUV array and an already allocated
output frame. Copy all Y samples. Average U and V independently within each
2×2 block. Write each averaged chroma sample to the correct location:

| Format | Storage |
|---|---|
| I420 | Y plane, then U plane, then V plane |
| NV12 | Y plane, then interleaved U,V pairs |
| NV21 | Y plane, then interleaved V,U pairs |

Use `plane.offset + row*plane.stride + byte_column`. The chroma plane's
coordinates differ from the image coordinates. Preserve padding bytes.

For width 4, height 2, alignment 1, the test supplies eight YUV pixels. It
expects these NV12 bytes:

```text
Y:  10 11 12 13 14 15 16 17
UV: 25 215 29 211
```

For I420 with alignment 4, the U plane begins at byte 8 and V at byte 12.
Each chroma row has two data bytes and two padding bytes. Total: 16 bytes.

**Completion:** all three layouts, golden bytes and padding checks pass.
Then run `lab_tests all` and the full student pipeline.

## Final assignment: Configure your own virtual camera

Create `configs/my_camera.cfg` with a 642×480 RGGB10LE sensor, 64-byte input
alignment, five frames of a moving scene, and NV12 limited-range BT.709 output.
Use 64-byte output alignment, gain 1.1 and brightness 5.

Deliver the config, first-frame raw/JSON/preview files, and a short explanation:

1. Calculate input bytes/frame and output bytes/frame, including padding.
2. Identify where Bayer reconstruction happens and what data it loses.
3. Explain every output plane's dimensions, stride and offset.
4. Change to I420. Explain why stored sizes may differ even though both formats
   are 4:2:0 with 12 active bits per pixel.
5. Change to RGB24. Explain why its RGB round-trip error is zero while NV12
   usually has nonzero error.

Expected memory answers: input stride 1,344 and size 645,120 bytes; NV12 Y/UV
strides 704, UV offset 337,920, total 506,880 bytes. I420 independently aligns
321-byte chroma rows to 384 bytes, giving 522,240 bytes. RGB24 output uses
stride 1,984 and 952,320 bytes.

## Further work

Choose one extension after the core tests pass:

- **Input replay:** load a saved sensor raw file plus its width, height, format
  and stride. Reject truncated buffers. Feed it to `decode_sensor()`.
- **New Bayer pattern:** support GRBG, BGGR and GBRG by changing one parity map.
- **Packed RAW10:** add an explicitly named four-pixels/five-bytes layout and
  independent byte vectors; keep it separate from the existing 16-bit layouts.
- **New packed format:** implement YUYV and test its byte order against UYVY.
- **A C-only version:** replace vectors with `malloc/free`, the C++ config parser
  with a C parser, and keep `pixel_ops.h` unchanged.
- **A hardware backend:** keep the CPU pipeline and replace `capture()` with
  a real camera API. Map the driver's exact negotiated planes and strides.
- **A better ISP:** generate a genuinely 10-bit linear scene, then add black
  level correction, white balance, sensor color correction and an output
  transfer curve before digital YCbCr conversion.
- **Streaming:** add a bounded queue and measure dropped frames when processing
  cannot keep up. The current program is synchronous and does not drop frames.

Record your assumptions and add a test with a hand-calculated expected answer
for any new format. A decoder that mirrors an encoder's mistake can still pass
a round-trip test.
