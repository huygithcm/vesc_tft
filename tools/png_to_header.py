#!/usr/bin/env python3
"""Resize a PNG and emit it as a PROGMEM byte array for PNGdec.

The firmware stores the dashboard artwork as raw PNG bytes and decodes them at
runtime, so this only has to shrink the image and re-wrap it as C.

Usage:
    python tools/png_to_header.py IN.png W H OUT.png OUT.h SYMBOL
"""
import sys
from pathlib import Path
from shutil import copyfile
from PIL import Image

src, w, h, dst_png, dst_h, symbol = sys.argv[1], int(sys.argv[2]), int(sys.argv[3]), *sys.argv[4:7]

Path(dst_png).parent.mkdir(parents=True, exist_ok=True)
Path(dst_h).parent.mkdir(parents=True, exist_ok=True)

source_path = Path(src).resolve()
output_png_path = Path(dst_png).resolve()
with Image.open(source_path) as img:
    if img.size == (w, h):
        # Native-size profile assets are already ready for PNGdec. Preserve
        # their exact bytes so regenerating a header without changing the image
        # is deterministic and does not create a noisy Git diff.
        if source_path != output_png_path:
            copyfile(source_path, output_png_path)
    else:
        mode = img.mode
        # Resize in RGB so interpolation does not blend palette indices, then
        # return to a palette image when the input was palette based.
        resized = img.convert('RGB').resize((w, h), Image.LANCZOS)
        if mode == 'P':
            resized = resized.quantize(colors=256, method=Image.MEDIANCUT)
        resized.save(output_png_path, optimize=True)

data = open(dst_png, 'rb').read()

# Never leak a contributor's drive, user name, or home directory into a
# generated source file. Keep paths repository-relative when possible and use
# only the file name for inputs located outside this repository.
project_root = Path(__file__).resolve().parent.parent
try:
    source_label = source_path.relative_to(project_root).as_posix()
except ValueError:
    source_label = source_path.name
lines = []
for i in range(0, len(data), 16):
    lines.append('  ' + ', '.join('0x%02x' % b for b in data[i:i + 16]) + ',')
with open(dst_h, 'w', newline='\n') as f:
    f.write('// Generated from %s by tools/png_to_header.py\n' % source_label)
    f.write('// Native image size: %dx%d; PNG byte size: %d\n' % (w, h, len(data)))
    f.write('static const unsigned char %s[] PROGMEM = {\n' % symbol)
    f.write('\n'.join(lines).rstrip(',') + '\n};\n')
print('%s -> %s  (%dx%d, %d bytes)' % (src, dst_h, w, h, len(data)))
