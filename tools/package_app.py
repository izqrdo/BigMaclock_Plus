#!/usr/bin/env python3
"""Set classic Finder bundle flags and install a MacBinary app in a 1.44 MB HFS image."""
import argparse
from binascii import crc_hqx
import os
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('app', type=Path)
    p.add_argument('image', type=Path)
    args = p.parse_args()
    app, image = args.app.resolve(), args.image.resolve()
    data = bytearray(app.read_bytes())
    assert data[65:73] == b'APPLBClk'
    assert int.from_bytes(data[124:126], 'big') == crc_hqx(data[:124], 0)
    data[73] |= 0x20  # kHasBundle (0x2000), high byte of Finder flags
    data[122:124] = bytes((129, 129))
    data[124:126] = crc_hqx(data[:124], 0).to_bytes(2, 'big')
    app.write_bytes(data)
    with image.open('wb') as f:
        f.truncate(1440 * 1024)
    # hfsutils keeps its current volume in $HOME/.hcwd; isolate the build.
    with TemporaryDirectory(dir=image.parent) as home:
        env = {**os.environ, 'HOME': home}
        def hfs(*argv):
            subprocess.run(argv, env=env, check=True)
        hfs('hformat', '-l', 'BigMaclock', str(image))
        try:
            hfs('hcopy', '-m', str(app), ':BigMaclock')
        finally:
            hfs('humount')


if __name__ == '__main__':
    main()
