#!/usr/bin/env python3
"""Validate the actual MacBinary fork and the HFS round-tripped copy."""
import argparse
from binascii import crc_hqx
import struct
from pathlib import Path


def unpack(fmt, data, offset=0):
    return struct.unpack_from(">" + fmt, data, offset)


def fork(path):
    data = path.read_bytes()
    assert data[65:73] == b"APPLBClk" and data[73] & 0x20, path
    assert data[124:126] == crc_hqx(data[:124], 0).to_bytes(2, 'big'), path
    data_size, length = unpack("II", data, 83)
    start = 128 + ((data_size + 127) // 128) * 128
    result = data[start:start + length]
    assert len(result) == length > 0, path
    return result


def resources(data):
    start, mapping, _, _ = unpack("IIII", data)
    type_list = mapping + unpack("H", data, mapping + 24)[0]
    count = unpack("H", data, type_list)[0] + 1
    result = {}
    for i in range(count):
        kind, count_minus_one, refs = unpack("4sHH", data, type_list + 2 + i * 8)
        for j in range(count_minus_one + 1):
            rid, _, attrs_offset = unpack("hHI", data, type_list + refs + j * 12)
            location = start + (attrs_offset & 0xFFFFFF)
            length = unpack("I", data, location)[0]
            value = data[location + 4:location + 4 + length]
            assert len(value) == length and (kind, rid) not in result
            result[kind, rid] = value
    return result


def dialog_items(data):
    count = unpack("H", data)[0] + 1
    off = 2
    for _ in range(count):
        top, left, bottom, right, kind, length = unpack("hhhhBB", data, off + 4)
        text = data[off + 14:off + 14 + length]
        assert len(text) == length
        yield (top, left, bottom, right), kind, text
        off = (off + 14 + length + 1) & ~1


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("app", type=Path)
    p.add_argument("disk_copy", type=Path)
    p.add_argument("zipdata", type=Path)
    args = p.parse_args()
    payload = fork(args.app)
    assert payload == fork(args.disk_copy), "Disk image app does not match MacBinary"
    table = resources(payload)
    assert any(kind == b"CODE" and data for (kind, _), data in table.items())
    assert not any(kind == b"PICT" for kind, _ in table)
    assert table[b"BNDL", 128] == (b"BClk\0\0\0\1ICN#\0\0\0\0\0\x80"
                                   b"FREF\0\0\0\0\0\x80")
    assert table[b"FREF", 128] == b"APPL\0\0\0"
    for kind, size in ((b'ICN#', 256), (b'icl8', 1024), (b'ics#', 64), (b'ics8', 256)):
        assert len(table[kind, 128]) == size
    for i in range(10):
        assert table[b"ZIPC", 128 + i] == (args.zipdata / f"zip{i}.bin").read_bytes()
        assert table[b"ZLBL", 128 + i] == (args.zipdata / f"label{i}.bin").read_bytes()
    count = sum(len(table[b"ZIPC", 128 + i]) // 8 for i in range(10))
    items = list(dialog_items(table[b"DITL", 128]))
    assert len(items) == 34 and items[30][2] == b"Weather ZIP:"
    assert items[31][1] == 16 and items[31][2] == b""  # EditText
    assert not items[32][2]
    assert b"Blank uses" not in payload and b"Enter a five-digit ZIP code." in payload
    assert b"ZIP not found." in payload
    assert items[33][1:] == (5, b"Live Weather")       # CheckBox
    assert b"20.5\xa1C\x00" in payload                 # MacRoman degree and C
    assert b"Off shows fixed 20.5 degrees Celsius." in payload
    top, left, bottom, right = unpack("hhhh", table[b"DLOG", 128])
    for (y1, x1, y2, x2), _, _ in items:
        assert 0 <= y1 <= y2 <= bottom - top and 0 <= x1 <= x2 <= right - left
    assert any(item[2] == b"ZIP data: GeoNames.org" for item in dialog_items(table[b"DITL", 129]))
    print(f"Verified splash removal, Finder bundle, icon families, and {count} ZIPs/labels in both app packages")


if __name__ == "__main__":
    main()
