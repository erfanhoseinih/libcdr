#!/usr/bin/env python3
"""
find_icc.py - look for colour profiles / colour-management hints inside a binary file

  python3 find_icc.py file.cdr                  # raw file (RIFF CDR, or any extracted entry)
  python3 find_icc.py riff_cmpr_0.dat           # decompressed 'cmpr' data
  python3 find_icc.py file.cdr --extract out/   # also save every ICC profile found
  python3 find_icc.py file.cdr --all-strings --max-strings 500   # see every string, no keyword filter

1) ICC profiles: the 4 bytes 'acsp' at offset 36 of the profile header.
2) Text hints: ASCII and UTF-16LE strings that mention profile / colour-management words.

A profile that lives inside a compressed block (cmpr) is NOT visible in the raw file:
run this on the decompressed data too. For X4+ (ZIP) files run it on every unzipped entry.
"""
import argparse
import os
import re
import struct
import sys

KEYWORDS = [
    "icc", "icm", "profile", "srgb", "adobe rgb", "adobergb", "swop", "fogra", "coated", "japan color",
    "dot gain", "gray gamma", "colormanagement", "color management", "colour management", "rendering intent",
    "black point", "perceptual", "colorimetric", "saturation", "cmm", "lcms", "device", "working space",
    "ciexyz", "cielab", "lab ", "pantone", "spot",
]
DEVICE_CLASSES = {b"scnr", b"mntr", b"prtr", b"link", b"spac", b"abst", b"nmcl"}
COLOR_SPACES = {b"RGB ", b"CMYK", b"GRAY", b"Lab ", b"XYZ ", b"YCbr", b"Luv ", b"Yxy ", b"HSV ", b"HLS ", b"CMY "}
PCS = {b"XYZ ", b"Lab "}


def be32(b, o):
    return struct.unpack(">I", b[o:o + 4])[0]


def profile_description(blob):
    """text of the 'desc' tag (ICC v2 'desc' or v4 'mluc'), or None"""
    try:
        count = be32(blob, 128)
        for i in range(min(count, 100)):
            sig, off, size = blob[132 + 12 * i:136 + 12 * i], be32(blob, 136 + 12 * i), be32(blob, 140 + 12 * i)
            if sig != b"desc" or off + size > len(blob):
                continue
            t = blob[off:off + size]
            if t[:4] == b"desc":
                n = be32(t, 8)
                return t[12:12 + max(0, n - 1)].decode("latin-1")
            if t[:4] == b"mluc":
                nrec, rsz = be32(t, 8), be32(t, 12)
                if nrec and rsz >= 12:
                    ln, of = be32(t, 20), be32(t, 24)
                    return t[of:of + ln].decode("utf-16be", "replace")
    except (struct.error, IndexError):
        pass
    return None


def find_profiles(data):
    found, pos = [], 0
    while True:
        i = data.find(b"acsp", pos)
        if i < 0:
            break
        pos = i + 1
        start = i - 36
        if start < 0 or start + 128 > len(data):
            continue
        size = be32(data, start)
        dclass, space, pcs = data[start + 12:start + 16], data[start + 16:start + 20], data[start + 20:start + 24]
        ok = (128 <= size <= 64 * 1024 * 1024 and dclass in DEVICE_CLASSES
              and space in COLOR_SPACES and pcs in PCS)
        if not ok:
            continue
        trunc = start + size > len(data)
        blob = data[start:start + size]
        found.append({"offset": start, "size": size, "truncated": trunc, "class": dclass.decode(),
                      "space": space.decode(), "pcs": pcs.decode(), "version": "%d.%d" % (data[start + 8], data[start + 9] >> 4),
                      "desc": profile_description(blob), "blob": blob})
    return found


def find_strings(data, everything=False):
    hits = []
    for m in re.finditer(rb"(?:[\x20-\x7e]\x00){4,}", data):          # UTF-16LE
        hits.append((m.start(), "utf16", m.group().decode("utf-16le")))
    for m in re.finditer(rb"[\x20-\x7e]{6,}", data):                   # ASCII
        hits.append((m.start(), "ascii", m.group().decode("ascii")))
    hits.sort()
    if everything:
        return hits
    return [(o, k, s) for o, k, s in hits if any(w in s.lower() for w in KEYWORDS)]


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("file")
    ap.add_argument("--extract", metavar="DIR", help="save the ICC profiles found into DIR")
    ap.add_argument("--max-strings", type=int, default=80)
    ap.add_argument("--all-strings", action="store_true",
                    help="list every string (not only the ones with profile-related words)")
    args = ap.parse_args()

    data = open(args.file, "rb").read()
    print(f"{args.file}: {len(data)} bytes")

    profiles = find_profiles(data)
    print(f"\nICC profiles: {len(profiles)}")
    for n, p in enumerate(profiles):
        print(f"  @{p['offset']:#x}  size={p['size']}{' (TRUNCATED)' if p['truncated'] else ''}  v{p['version']}  "
              f"class={p['class']}  space={p['space'].strip()}  pcs={p['pcs'].strip()}  desc={p['desc']!r}")
        if args.extract:
            os.makedirs(args.extract, exist_ok=True)
            out = os.path.join(args.extract, f"profile_{n}_{p['offset']:x}.icc")
            open(out, "wb").write(p["blob"])
            print(f"      saved {out}")

    hits = find_strings(data, args.all_strings)
    print(f"\ntext hints: {len(hits)}")
    for o, k, s in hits[:args.max_strings]:
        print(f"  @{o:#x} [{k}] {s[:100]}")
    if len(hits) > args.max_strings:
        print(f"  ... {len(hits) - args.max_strings} more (use --max-strings)")
    if not profiles and not hits:
        print("\nnothing found. If the file has compressed blocks (cmpr) or is a ZIP, scan the decompressed data / each entry.")


if __name__ == "__main__":
    main()