#!/usr/bin/env python3
"""Pack GeoNames US.zip and PR.zip (CC BY 4.0) as ten classic Mac resources."""
import argparse
import csv
import io
import re
import struct
import unicodedata
from decimal import Decimal, ROUND_HALF_UP
from pathlib import Path
from zipfile import ZipFile


def rows(src, country):
    with ZipFile(src) as archive, archive.open(f"{country}.txt") as raw:
        for row in csv.reader(io.TextIOWrapper(raw, encoding="utf-8"), delimiter="\t"):
            if len(row) < 11 or row[0] != country or not re.fullmatch(r"[0-9]{5}", row[1]):
                continue
            if not row[9] or not row[10]:
                continue
            lat, lon = map(Decimal, row[9:11])
            if not (lat.is_finite() and lon.is_finite() and abs(lat) <= 90 and abs(lon) <= 180):
                continue
            lat, lon = (int((x * 10000).to_integral_value(rounding=ROUND_HALF_UP)) for x in (lat, lon))
            accuracy = int(row[11]) if len(row) > 11 and row[11].isdigit() else 0
            place = row[2].strip()
            state = 'PR' if country == 'PR' else row[4].strip()
            label = f'{place}, {state}' if state else place
            try:
                label = label.encode('mac_roman')
            except UnicodeEncodeError:
                label = unicodedata.normalize('NFKD', label).encode('ascii', 'ignore')
            assert 0 < len(label) < 64 and b'\0' not in label
            yield row[1], (accuracy, lat, lon, label)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("us", type=Path)
    parser.add_argument("pr", type=Path)
    parser.add_argument("out", type=Path)
    args = parser.parse_args()
    selected = {}
    for country, src in (("US", args.us), ("PR", args.pr)):
        for code, record in rows(src, country):
            if code not in selected or record[0] > selected[code][0]:
                selected[code] = record
    if len(selected) < 40000 or not {"00901", "72641"} <= selected.keys():
        parser.error("incomplete ZIP exports")
    shards = [bytearray() for _ in range(10)]
    labels = [bytearray() for _ in range(10)]
    pools = [bytearray() for _ in range(10)]
    indices = [{} for _ in range(10)]
    for code, (_, lat, lon, label) in sorted(selected.items()):
        i = int(code[0])
        shards[i].extend(struct.pack(">H", int(code[1:])))
        for coordinate in (lat, lon):
            shards[i].extend(coordinate.to_bytes(3, "big", signed=True))
        if label not in indices[i]:
            indices[i][label] = len(pools[i])
            pools[i].extend(label + b'\0')
        labels[i].extend(struct.pack('>H', indices[i][label]))
    args.out.mkdir(parents=True, exist_ok=True)
    for i, block in enumerate(shards):
        (args.out / f"zip{i}.bin").write_bytes(block)
        (args.out / f"label{i}.bin").write_bytes(labels[i] + pools[i])
    print(f"Packed {len(selected)} ZIPs, {sum(map(len, shards))} bytes total, largest resource {max(map(len, shards))} bytes")
    print(f"Packed {sum(len(labels[i]) + len(pools[i]) for i in range(10))} bytes of place labels")


if __name__ == "__main__":
    main()
