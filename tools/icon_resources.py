#!/usr/bin/env python3
"""Convert the approved transparent RGBA icon to classic Finder Rez data."""
import argparse
import struct
from pathlib import Path
from PIL import Image

# The system icl8/ics8 CLUT: descending 6³ cube (except black), then ramps.
steps = (255, 204, 153, 102, 51, 0)
ramp = (238, 221, 187, 170, 136, 119, 85, 68, 34, 17)
PALETTE = [(r, g, b) for r in steps for g in steps for b in steps if r or g or b]
PALETTE += [(v, 0, 0) for v in ramp] + [(0, v, 0) for v in ramp]
PALETTE += [(0, 0, v) for v in ramp] + [(v, v, v) for v in ramp] + [(0, 0, 0)]
assert len(PALETTE) == 256


def resource(kind, rid, payload):
    text = '\n'.join(f'    $"{payload[i:i+24].hex().upper()}"' for i in range(0, len(payload), 24))
    return f"data '{kind}' ({rid}) {{\n{text}\n}};\n"


def bitmap(bits):
    return bytes(sum(int(b) << (7 - j) for j, b in enumerate(bits[i:i+8]))
                 for i in range(0, len(bits), 8))


def mono_foreground(p):
    return p[3] >= 128 and (p[0] * 299 + p[1] * 587 + p[2] * 114) < 128000


def icons(img, mono_type, color_type):
    pixels = list(img.get_flattened_data())
    mask = bitmap([p[3] >= 128 for p in pixels])
    mono = bitmap([mono_foreground(p) for p in pixels])
    color = bytes(min(range(256), key=lambda i: sum((PALETTE[i][k] - p[k])**2 for k in range(3)))
                  if p[3] >= 128 else 0 for p in pixels)
    return resource(mono_type, 128, mono + mask) + resource(color_type, 128, color)


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('art', type=Path)
    p.add_argument('rez', type=Path)
    a = p.parse_args()
    image = Image.open(a.art).convert('RGBA')
    assert image.size == (32, 32) and image.getchannel('A').getpixel((0, 0)) == 0
    # BNDL maps local ID 0 to resource ID 128 in each of its two types.
    bundle = b'BClk' + struct.pack('>HH', 0, 1)
    bundle += b'ICN#' + struct.pack('>HHH', 0, 0, 128)
    bundle += b'FREF' + struct.pack('>HHH', 0, 0, 128)
    reference = b'APPL\0\0\0'
    a.rez.write_text('/* Generated from the approved BigMaclock icon. */\n' +
        resource('BNDL', 128, bundle) + resource('FREF', 128, reference) +
        resource('BClk', 0, b'\x0aBigMaclock') +
        icons(image, 'ICN#', 'icl8') +
        icons(image.resize((16, 16), Image.Resampling.NEAREST), 'ics#', 'ics8'), encoding='ascii')


if __name__ == '__main__':
    main()
