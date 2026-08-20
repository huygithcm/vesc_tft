#!/usr/bin/env python3
"""Resize a PNG and emit it as a PROGMEM byte array for PNGdec.

The firmware stores the dashboard artwork as raw PNG bytes and decodes them at
runtime, so this only has to shrink the image and re-wrap it as C.

Usage:
    python tools/png_to_header.py IN.png W H OUT.png OUT.h SYMBOL
"""
import sys
from PIL import Image

src, w, h, dst_png, dst_h, symbol = sys.argv[1], int(sys.argv[2]), int(sys.argv[3]), *sys.argv[4:7]

img = Image.open(src)
mode = img.mode
# Resize in RGB so the interpolation does not blend palette indices, then go
# back to a palette image to keep the PNG small.
resized = img.convert('RGB').resize((w, h), Image.LANCZOS)
if mode == 'P':
    resized = resized.quantize(colors=256, method=Image.MEDIANCUT)
resized.save(dst_png, optimize=True)

data = open(dst_png, 'rb').read()
lines = []
for i in range(0, len(data), 16):
    lines.append('  ' + ', '.join('0x%02x' % b for b in data[i:i + 16]) + ',')
with open(dst_h, 'w', newline='\n') as f:
    f.write('// Generated from %s by tools/png_to_header.py\n' % src)
    f.write('// Native image size: %dx%d; PNG byte size: %d\n' % (w, h, len(data)))
    f.write('static const unsigned char %s[] PROGMEM = {\n' % symbol)
    f.write('\n'.join(lines).rstrip(',') + '\n};\n')
print('%s -> %s  (%dx%d, %d bytes)' % (src, dst_h, w, h, len(data)))
