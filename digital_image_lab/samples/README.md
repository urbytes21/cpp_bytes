# Generated sample runs

These files were produced by the included C/C++ reference, not drawn independently.
Open `comparison.png` for an overview, or a `*_preview.bmp` to see decoded output.

| Folder | Experiment |
|---|---|
| 01_bars_nv12 | RGGB8 sensor to NV12, 192×128 |
| 02_gradient_bright | RAW10LE gradient, gain 1.2 and offset 10, RGB24 output |
| 03_grayscale | RGB color bars to full-range gray |
| 04_checker_i444 | Alternating red/blue pixels, full chroma resolution |
| 05_checker_nv12 | Same scene, chroma averaged over 2×2 blocks |
| 06_moving | Three frames with a moving white square |
| 07_tiny_nv12 | Tight 4×4 NV12, 24 output bytes, easy to inspect in hex |
| 08_alpine_nv12 | Snow-capped mountains, lake reflections, and evergreens, RGB24 to NV12, 960×640 |
| 09_sunset_nv12 | Golden ocean sunset, distant island, birds, and beach, RGB24 to NV12, 960×640 |

Unless overridden above, sample runs use BT.709 limited range and 64-byte alignment.
Each folder includes raw camera and output buffers, metadata, processed RGB, and
a preview decoded from the output bytes. Timing numbers depend on the host.

The checker comparison is enlarged with nearest-neighbor scaling in the overview
to keep its one-pixel pattern visible. Its color change illustrates chroma loss.

## Nature previews

These procedural illustrations come from the same camera and encoding pipeline
as the other samples. The PNGs are lossless copies of the decoded BMP previews
for convenient viewing; the lab itself still writes BMP and raw pixels only.
`comparison.png` shows the original seven experiments; the two additions appear below.

### Alpine lake

![Snow-capped mountains reflected in a turquoise lake, framed by evergreen trees](08_alpine_nv12/preview.png)

### Ocean sunset

![Golden sun reflected across ocean waves, with an island and sandy beach](09_sunset_nv12/preview.png)

Recreate these folders from `digital_image_lab` after building (use fresh output
directories to preserve the supplied samples):

```bash
./build/bin/image_lab --config configs/alpine.cfg
./build/bin/image_lab --config configs/sunset.cfg
```

On Windows, use `.\build\bin\image_lab.exe` with the same arguments.
