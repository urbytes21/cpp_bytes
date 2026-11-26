# Downloaded nature photographs

These are photographs downloaded from Pexels, separate from the procedural scenes.

| File | Photographer | Source |
|---|---|---|
| `alpine.jpg` | Lorenzo Alessio Messina | [Mountain Reflection in Tranquil Alpine Lake at Sunset](https://www.pexels.com/photo/mountain-reflection-in-tranquil-alpine-lake-at-sunset-29380791/) |
| `sunset.jpg` | ClickerHappy | [Calm Ocean during Sunset](https://www.pexels.com/photo/calm-ocean-during-sunset-1019478/) |

License: [Pexels License](https://www.pexels.com/license/).
Downloaded November 7, 2026, at 1600 pixels wide from Pexels' image CDN.
The JPEGs are retained as downloaded. The `.rgb` files are resized RGB24 copies
with even dimensions for NV12: alpine 1280×720, sunset 1280×854. Rows run top to
bottom with no padding. JPEG decoding/resizing was done once using Pillow;
the C++ lab reads the prepared RGB files without an image library.

Run from `digital_image_lab` after building:

```bash
./build/bin/image_lab --config configs/alpine_photo.cfg
./build/bin/image_lab --config configs/sunset_photo.cfg
```

Use `.\build\bin\image_lab.exe` on Windows. Existing results are protected;
provide a fresh `--out-dir` to rerun. Results are in `output/alpine_photo` and
`output/sunset_photo`, including BMP previews, raw NV12, sensor RGB, and metadata.

To use another photo, convert it to packed RGB24, then pass `--rgb-file PATH
--input rgb24 --width W --height H`. The file must contain exactly `W * H * 3`
bytes. File input replaces scene generation; `--pattern` has no effect on it.
