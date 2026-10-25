#!/usr/bin/env python3
"""
palette_gen.py - CorelDRAW palette XML -> C source for libcdr (palette.h)

  python3 palette_gen.py data/palettes -o src/color/palette_data.c
  python3 palette_gen.py data/palettes -o out.c --only 36,9
  python3 palette_gen.py data/palettes --list
  python3 palette_gen.py data/palettes -o out.c --prefer "Previous Version"

input   : one .xml file or a folder (searched recursively)
--only  : comma separated palette fixedIDs to generate (default: all palettes)
--skip  : skip files whose path contains this text (repeatable)
--prefer: palettes that share a fixedID are all written; the one whose path contains this
          text goes first and is what cdr_palette_get(id) returns
          (default: the one NOT under "Previous Version")
--index-base: first id given to colors that have no fixedID (default 1) - UNVERIFIED guess
--lab-encoding: how <color cs="LAB"> tints are decoded (see decode_lab)

Every palette is identified by its guid; fixedID is optional (CDR_PALETTE_NO_ID if missing).
"""
import argparse
import os
import re
import sys
import xml.etree.ElementTree as ET

F_CMYK, F_LAB, F_RGB = "CDR_PC_CMYK", "CDR_PC_LAB", "CDR_PC_RGB"
GUID_RE = re.compile(r"^[0-9a-f]{8}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{4}-[0-9a-f]{12}$")


# ---------------------------------------------------------------- reading
def read_xml(path):
    raw = open(path, "rb").read()
    try:
        return ET.fromstring(raw)          # honours XML declaration / BOM
    except ET.ParseError:
        pass
    if raw[:2] in (b"\xff\xfe", b"\xfe\xff"):
        encodings = ("utf-16",)
    else:
        encodings = ("utf-8-sig", "cp1252")
    for enc in encodings:
        try:
            text = raw.decode(enc)
        except UnicodeDecodeError:
            continue
        text = re.sub(r"^\s*<\?xml[^>]*\?>", "", text)
        try:
            return ET.fromstring(text)
        except ET.ParseError:
            continue
    return None


def parse_tints(s):
    try:
        return [float(x) for x in s.split(",")]
    except (ValueError, AttributeError):
        return None


def to_int(s):
    return int(s) if s is not None and s.strip().isdigit() else None


def norm_guid(s, path):
    if not s:
        return None
    g = s.strip().strip("{}").lower()
    if not GUID_RE.match(g):
        print(f"warning: {path}: unusual guid format '{s}' (kept as is)", file=sys.stderr)
    return g


def decode_lab(t, version, mode, stats):
    """tints -> (L, a, b), CIELAB D50.

    Seen in the palette files:
      version >= 1500 : L = t0*100, a/b = t*200 - 100      (floats)
      version <= 1300 : L = t0*100, a/b = t*255 - 128      (t = byte/255)
    """
    if mode == "auto":
        if version is not None and version >= 1500:
            mode = "float"
        elif version is not None and version <= 1300:
            mode = "bytes"
        else:  # unknown version: bytes if a,b are whole bytes/255
            whole = all(abs(x * 255 - round(x * 255)) < 2e-3 for x in t[1:3])
            mode = "bytes" if whole else "float"
    stats["lab_" + mode] = stats.get("lab_" + mode, 0) + 1
    if mode == "bytes":
        return t[0] * 100.0, t[1] * 255.0 - 128.0, t[2] * 255.0 - 128.0
    return t[0] * 100.0, t[1] * 200.0 - 100.0, t[2] * 200.0 - 100.0


def parse_color_values(cs, path, lab_mode, stats):
    version = to_int(cs.get("version"))
    c = {"name": cs.get("name"), "cmyk": None, "rgb": None, "lab": None}
    rgb_is_srgb = False
    models = set()
    for col in cs.findall("color"):
        model = (col.get("cs") or "").lower()
        models.add(model)
        t = parse_tints(col.get("tints"))
        if t is None:
            continue
        if model == "cmyk" and len(t) >= 4:
            vals = []
            for x in t[:4]:
                if abs(x * 100 - round(x * 100)) > 0.05:
                    stats["cmyk_lossy"] = stats.get("cmyk_lossy", 0) + 1
                vals.append(max(0, min(100, int(round(x * 100)))))
            c["cmyk"] = vals
        elif model in ("rgb", "srgb") and len(t) >= 3:
            if model == "rgb" and rgb_is_srgb:
                continue                      # keep sRGB if both exist
            c["rgb"] = [max(0, min(255, int(round(x * 255)))) for x in t[:3]]
            rgb_is_srgb = model == "srgb"
        elif model == "lab" and len(t) >= 3:
            c["lab"] = decode_lab(t, version, lab_mode, stats)
        elif model != "adobergb":
            stats["ignored_models"] = stats.get("ignored_models", set()) | {model}
    ok = bool(c["cmyk"] or c["rgb"] or c["lab"])
    return (c if ok else None), models


def tag_summary(el, depth=3):
    """child tag names of an element (a few levels), for diagnostics"""
    seen = []

    def walk(e, d):
        for ch in e:
            if ch.tag not in seen:
                seen.append(ch.tag)
            if d > 1:
                walk(ch, d - 1)
    walk(el, depth)
    return seen[:12]


def parse_palette(el, path, args, stats):
    fid = to_int(el.get("fixedID"))
    guid = norm_guid(el.get("guid"), path)
    name = el.get("name") or os.path.splitext(os.path.basename(path))[0]
    label = f"{path} [{name}]"
    if guid is None:
        print(f"warning: {label}: palette has no guid", file=sys.stderr)
    if fid is not None and fid >= 0xFFFF:
        print(f"warning: {label}: fixedID {fid} does not fit, treated as missing", file=sys.stderr)
        fid = None

    cs_list = list(el.iter("cs"))
    ids = [to_int(cs.get("fixedID")) for cs in cs_list]
    have = [i for i in ids if i is not None]
    if not cs_list:
        print(f"warning: {label}: no <cs> elements (tags found: {', '.join(tag_summary(el)) or 'none'}), skipped",
              file=sys.stderr)
        return None
    if not have:
        id_mode = "positional"
    elif len(have) == len(ids):
        id_mode = "fixed"
    else:
        id_mode = "mixed"
        print(f"warning: {label}: only {len(have)} of {len(ids)} colors have a fixedID; "
              f"the others get ids after {max(have)}", file=sys.stderr)
    next_free = (max(have) + 1) if have else 0

    colors, seen, models_seen = [], set(), set()
    for pos, (cs, cid) in enumerate(zip(cs_list, ids)):
        if cid is None:
            if id_mode == "positional":
                cid = pos + args.index_base
            else:
                cid = next_free
                next_free += 1
        if cid > 65535:
            print(f"warning: {label}: color id {cid} does not fit uint16, skipped", file=sys.stderr)
            continue
        c, models = parse_color_values(cs, path, args.lab_encoding, stats)
        models_seen |= models
        if c is None:
            continue
        if cid in seen:
            print(f"warning: {label}: duplicate color id {cid}, keeping the first", file=sys.stderr)
            continue
        seen.add(cid)
        c["id"] = cid
        colors.append(c)

    if not colors:
        print(f"warning: {label}: no usable colors in {len(cs_list)} <cs> elements "
              f"(color models seen: {', '.join(sorted(m or '?' for m in models_seen)) or 'none'}), skipped",
              file=sys.stderr)
        return None
    if id_mode == "positional":
        stats["positional"] = stats.get("positional", 0) + 1
    colors.sort(key=lambda c: c["id"])
    return {"fid": fid, "guid": guid, "name": name, "colors": colors, "path": path, "id_mode": id_mode}


def pick_kind(rel_dirs, colors):
    low = [d.lower() for d in rel_dirs]
    if "spot" in low:
        return "CDR_PAL_SPOT"
    if "rgb" in low:
        return "CDR_PAL_PROCESS_RGB"
    if "cmyk" in low:
        return "CDR_PAL_PROCESS_CMYK"
    n = sum(1 for c in colors if c["cmyk"])
    return "CDR_PAL_PROCESS_CMYK" if n * 2 >= len(colors) else "CDR_PAL_PROCESS_RGB"


# ---------------------------------------------------------------- writing
def c_string(s):
    if s is None:
        return "NULL"
    out = []
    for b in s.encode("utf-8"):
        ch = chr(b)
        if ch == '"':
            out.append('\\"')
        elif ch == "\\":
            out.append("\\\\")
        elif ch == "?":
            out.append("\\?")                      # no trigraphs
        elif 32 <= b < 127:
            out.append(ch)
        else:
            out.append("\\%03o" % b)               # octal: never merges with next char
    return '"' + "".join(out) + '"'


def fl(v):
    if abs(v) < 5e-7:
        v = 0.0
    return "%.6ff" % v


def color_row(c):
    flags = []
    r = g = b = cc = m = y = k = 0
    L = A = B = 0.0
    if c["cmyk"]:
        flags.append(F_CMYK)
        cc, m, y, k = c["cmyk"]
    if c["lab"]:
        flags.append(F_LAB)
        L, A, B = c["lab"]
    if c["rgb"]:
        flags.append(F_RGB)
        r, g, b = c["rgb"]
    return "    {%d, %s, %d, %d, %d, %d, %d, %d, %d, %s, %s, %s, %s}," % (
        c["id"], "|".join(flags), r, g, b, cc, m, y, k, fl(L), fl(A), fl(B), c_string(c["name"]))


def make_idents(palettes):
    used, out = set(), []
    for p in palettes:
        base = re.sub(r"[^a-z0-9]+", "_", p["name"].lower()).strip("_")[:28] or "palette"
        tag = str(p["fid"]) if p["fid"] is not None else "g"
        ident = f"pal_{tag}_{base}"
        if ident in used and p["guid"]:
            ident += "_" + p["guid"][:8]
        n = 2
        while ident in used:
            ident = f"pal_{tag}_{base}_{n}"
            n += 1
        used.add(ident)
        out.append(ident)
    return out


def write_c(palettes, out):
    w = out.write
    w("/* GENERATED by tools/palette_gen.py - do not edit by hand. */\n")
    w('#include "palette.h"\n\n')
    idents = make_idents(palettes)
    for p, ident in zip(palettes, idents):
        fid_txt = "fixedID %d" % p["fid"] if p["fid"] is not None else "no fixedID"
        w("/* %s  (%s, %d colors) */\n" % (p["name"].encode("ascii", "replace").decode(), fid_txt, len(p["colors"])))
        w("static const CDR_Palette_Color %s_colors[] = {\n" % ident)
        for c in p["colors"]:
            w(color_row(c) + "\n")
        w("};\n\n")
        w("static const CDR_Palette %s = {\n    %s, %s, %s,\n    %s_colors,\n"
          "    sizeof(%s_colors) / sizeof(%s_colors[0]),\n    %s\n};\n\n"
          % (ident, str(p["fid"]) if p["fid"] is not None else "CDR_PALETTE_NO_ID",
             p["kind"], c_string(p["name"]), ident, ident, ident, c_string(p["guid"])))
    w("const CDR_Palette *const cdr_palettes[] = {\n")
    for ident in idents:
        w("    &%s,\n" % ident)
    if not idents:
        w("    NULL,\n")
    w("};\n\n")
    w("const size_t cdr_palette_count = %d;\n" % len(idents))


# ---------------------------------------------------------------- main
def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("input")
    ap.add_argument("-o", "--output", help="output .c file (default: stdout)")
    ap.add_argument("--only", help="comma separated fixedIDs")
    ap.add_argument("--skip", action="append", default=[], help="skip paths containing this text")
    ap.add_argument("--prefer", help="among palettes with the same fixedID, put the path containing this text first")
    ap.add_argument("--index-base", type=int, default=1, help="id of the first color when colors have no fixedID")
    ap.add_argument("--lab-encoding", choices=("auto", "bytes", "float"), default="auto")
    ap.add_argument("--list", action="store_true", help="only list palettes")
    args = ap.parse_args()

    only = {int(x) for x in args.only.split(",")} if args.only else None

    files = []
    if os.path.isdir(args.input):
        for d, _, fs in os.walk(args.input):
            for f in fs:
                if f.lower().endswith(".xml"):
                    files.append(os.path.join(d, f))
        root_dir = args.input
    else:
        files, root_dir = [args.input], os.path.dirname(args.input) or "."
    files.sort()

    stats, found = {}, []
    for path in files:
        if any(s in path for s in args.skip):
            continue
        root = read_xml(path)
        if root is None:
            print(f"warning: {path}: cannot parse, skipped", file=sys.stderr)
            continue
        for el in root.iter("palette"):
            p = parse_palette(el, path, args, stats)
            if p:
                rel = os.path.relpath(os.path.dirname(path), root_dir)
                p["kind"] = pick_kind([] if rel == "." else rel.split(os.sep), p["colors"])
                found.append(p)

    # the same guid twice would be ambiguous
    by_guid = {}
    for p in found:
        if p["guid"]:
            by_guid.setdefault(p["guid"], []).append(p)
    for g, ps in by_guid.items():
        if len(ps) > 1:
            print(f"warning: guid {g} is used by {len(ps)} files: " + ", ".join(p["path"] for p in ps), file=sys.stderr)

    if only is not None:
        found = [p for p in found if p["fid"] in only]

    # palettes sharing a fixedID: keep all, preferred one first
    def rank(p):
        if args.prefer:
            return (args.prefer not in p["path"], p["path"])
        return ("previous version" in p["path"].lower(), p["path"])

    with_id = sorted((p for p in found if p["fid"] is not None), key=lambda p: (p["fid"],) + rank(p))
    no_id = sorted((p for p in found if p["fid"] is None), key=lambda p: (p["name"].lower(), p["path"]))
    chosen = with_id + no_id

    if args.list:
        for p in chosen:
            fid = p["fid"] if p["fid"] is not None else "-"
            print(f"{fid:>5}  {len(p['colors']):>5} colors  {p['kind']:<22} {p['name']}  "
                  f"guid={p['guid']}  ids={p['id_mode']}  [{p['path']}]")
        return

    dups = {}
    for p in with_id:
        dups.setdefault(p["fid"], []).append(p)
    for fid, ps in dups.items():
        if len(ps) > 1:
            print(f"note: fixedID {fid} is shared by {len(ps)} palettes; cdr_palette_get({fid}) returns "
                  f"'{ps[0]['name']}', the other(s) are found by guid: "
                  + ", ".join(f"'{p['name']}'" for p in ps[1:]), file=sys.stderr)

    if args.output:
        with open(args.output, "w", encoding="ascii", newline="\n") as f:
            write_c(chosen, f)
    else:
        write_c(chosen, sys.stdout)

    total = sum(len(p["colors"]) for p in chosen)
    print(f"{len(chosen)} palettes ({len(no_id)} without fixedID), {total} colors written", file=sys.stderr)
    for k in ("lab_bytes", "lab_float"):
        if stats.get(k):
            print(f"  LAB decoded as {k[4:]}: {stats[k]} colors", file=sys.stderr)
    if stats.get("positional"):
        print(f"  {stats['positional']} palettes have no color fixedIDs: ids = position in the file "
              f"(starting at {args.index_base}) - unverified guess", file=sys.stderr)
    if stats.get("cmyk_lossy"):
        print(f"  warning: {stats['cmyk_lossy']} CMYK values were not whole percents and got rounded", file=sys.stderr)
    if stats.get("ignored_models"):
        print(f"  ignored color models: {', '.join(sorted(stats['ignored_models']))}", file=sys.stderr)


if __name__ == "__main__":
    main()