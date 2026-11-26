#!/usr/bin/env python3
"""Optional stdlib-only integration checks. No Python is needed to run the lab.
Usage: python tests/check_cli.py build/bin/image_lab[.exe]
"""
import json
import pathlib
import struct
import subprocess
import sys
import tempfile

exe = pathlib.Path(sys.argv[1] if len(sys.argv) > 1 else 'build/bin/image_lab').resolve()
checks = 0


def run(*args, ok=True):
    global checks
    result = subprocess.run([str(exe), *map(str, args)], text=True, capture_output=True)
    if (result.returncode == 0) != ok:
        raise AssertionError(f'Unexpected exit {result.returncode}: {args}\n{result.stdout}\n{result.stderr}')
    checks += 1
    return result


def verify(folder):
    meta = json.loads((folder / 'frame_0000.json').read_text())
    data = (folder / 'frame_0000.raw').read_bytes()
    assert len(data) == meta['stored_bytes']
    assert sum(p['row_bytes'] * p['rows'] for p in meta['planes']) == meta['active_bytes']
    end = 0
    for p in meta['planes']:
        assert p['offset'] == end
        assert p['stride'] >= p['row_bytes']
        for y in range(p['rows']):
            start = p['offset'] + y*p['stride'] + p['row_bytes']
            assert all(v == 205 for v in data[start:p['offset']+(y+1)*p['stride']])
        end += p['stride'] * p['rows']
    assert end == len(data)
    bmp = (folder / 'frame_0000_preview.bmp').read_bytes()
    assert bmp[:2] == b'BM' and struct.unpack_from('<I', bmp, 2)[0] == len(bmp)
    assert struct.unpack_from('<ii', bmp, 18) == (meta['width'], meta['height'])
    assert struct.unpack_from('<HH', bmp, 26) == (1, 24)
    return meta, data


with tempfile.TemporaryDirectory(prefix='image_lab_test_') as tmp:
    root = pathlib.Path(tmp)
    formats = 'rgb24 bgr24 rgbp gray8 i444 i422 nv16 uyvy i420 nv12 nv21'.split()
    for fmt in formats:
        for alignment in (1, 7, 64):
            dest = root / f'{fmt}_{alignment}'
            run('--input', 'rgb24', '--pattern', 'gradient', '--width', 18, '--height', 10,
                '--format', fmt, '--align', alignment, '--out-dir', dest)
            verify(dest)
    for sensor in ('rggb8', 'rggb10le', 'rggb10be'):
        dest = root / sensor
        run('--input', sensor, '--width', 6, '--height', 4, '--format', 'nv12', '--out-dir', dest)
        meta, _ = verify(dest)
        assert (dest / 'frame_0000_input.raw').stat().st_size == meta['input']['stored_bytes']
    # Nature scenes must work through both direct RGB and Bayer/NV12 paths,
    # including the smallest supported dimensions.
    nature_buffers = []
    for pattern in ('alpine', 'sunset'):
        for sensor, width, height in (('rgb24', 96, 64), ('rggb10le', 2, 2)):
            dest = root / f'{pattern}_{sensor}'
            run('--pattern', pattern, '--input', sensor, '--width', width, '--height', height,
                '--format', 'nv12', '--out-dir', dest)
            _, data = verify(dest)
            if sensor == 'rgb24':
                nature_buffers.append(data)
                assert len(set(data)) > 32, 'landscape should contain varied tones'
    assert nature_buffers[0] != nature_buffers[1], 'nature scenes should be distinct'
    invalid = [('--width','3'), ('--height','3'), ('--width','0'), ('--align','0'),
               ('--align','-1'), ('--width','4097'), ('--frames','0'), ('--gain','nan'),
               ('--fps','0'), ('--fps','1e-300'), ('--matrix','xyz'), ('--range','xyz'),
               ('--format','jpeg'), ('--input','camera'), ('--pattern','xyz'),
               ('--gray','maybe'), ('--unknown','1'), ('--width','4junk')]
    for key, value in invalid:
        dest = root / f'bad_{checks}'
        run(key, value, '--out-dir', dest, ok=False)
        assert not dest.exists(), 'invalid config should not create output'
    cfg = root / 'test.cfg'
    # File input preserves packed RGB pixels while adding sensor row padding.
    photo = root / 'photo.rgb'
    pixels = bytes(range(48))
    photo.write_bytes(pixels)
    dest = root / 'photo'
    run('--rgb-file', photo, '--input', 'rgb24', '--width', 4, '--height', 4,
        '--format', 'rgb24', '--align', 1, '--out-dir', dest)
    assert verify(dest)[1] == pixels
    for extra in (('--input', 'rggb8'), ('--width', 6)):
        dest = root / f'bad_photo_{checks}'
        run('--rgb-file', photo, '--input', 'rgb24', '--width', 4, '--height', 4,
            *extra, '--out-dir', dest, ok=False)
        assert not dest.exists()
    cfg.write_text('width=4\nheight=4\nformat=i420\ninput=rgb24\nalign=1\n')
    dest = root / 'override'
    run('--format','nv12','--config',cfg,'--out-dir',dest)
    assert verify(dest)[0]['pixel_format'] == 'nv12', 'CLI takes priority even before --config'
    before = (dest / 'frame_0000.raw').read_bytes()
    run('--config',cfg,'--out-dir',dest,ok=False)
    assert (dest / 'frame_0000.raw').read_bytes() == before, 'existing results must remain unchanged'
    dest = root / 'sequence'
    run('--input','rgb24','--width',16,'--height',12,'--pattern','moving','--frames',3,'--fps',10,
        '--format','rgb24','--dump-input','false','--out-dir',dest)
    times = [json.loads((dest / f'frame_{i:04d}.json').read_text())['simulated_timestamp_us'] for i in range(3)]
    assert times == [0,100000,200000]
    assert not list(dest.glob('*_input.raw'))
    assert (dest / 'frame_0000.raw').read_bytes() != (dest / 'frame_0001.raw').read_bytes()
    # Two byte orders encode the same scene and decode to the same RGB preview.
    assert (root/'rggb10le/frame_0000_preview.bmp').read_bytes() == (root/'rggb10be/frame_0000_preview.bmp').read_bytes()
    run('--help')

print(f'PASS {checks} CLI runs; metadata, padding, BMP headers, motion and validation checked')
