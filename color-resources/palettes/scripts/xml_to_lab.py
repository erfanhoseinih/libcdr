
#!/usr/bin/env python3

import argparse
import os
import re
import sys
import xml.etree.ElementTree as ET
from pathlib import Path


HEADER_GUARD = "CDR_PALETTE_LAB_H"

HEADER_TEMPLATE = """\
#ifndef {guard}
#define {guard}

#include <stdint.h>

typedef struct {{
    uint16_t id;
    float L, a, b;
}} CDR_Palette_Lab;

#define {array_name_upper}_COUNT {count}

static const CDR_Palette_Lab {array_name}[{array_name_upper}_COUNT] = {{
{entries}
}};

#endif /* {guard} */
"""


def local_tag(tag):
    """Return the tag name without an XML namespace."""
    if not isinstance(tag, str):
        return ""

    return tag.rsplit("}", 1)[-1].split(":")[-1]


def read_xml(path):
    """Read XML, supporting common encodings and XML fragments."""
    raw = path.read_bytes()

    if raw.startswith((b"\xff\xfe\x00\x00", b"\x00\x00\xfe\xff")):
        text = raw.decode("utf-32")
    elif raw.startswith((b"\xff\xfe", b"\xfe\xff")):
        text = raw.decode("utf-16")
    elif raw.startswith(b"\xef\xbb\xbf"):
        text = raw[3:].decode("utf-8", errors="replace")
    else:
        declaration = raw[:1024].decode("ascii", errors="ignore")
        match = re.search(
            r"""<\?xml\b[^>]*\bencoding\s*=\s*["']([^"']+)["']""",
            declaration,
            re.IGNORECASE,
        )

        encoding = match.group(1) if match else "utf-8"

        try:
            text = raw.decode(encoding)
        except (LookupError, UnicodeDecodeError):
            text = raw.decode("latin-1")

    try:
        return ET.fromstring(text)
    except ET.ParseError:
        # Some palette files are XML fragments rather than complete documents.
        # Remove XML declarations before wrapping their contents.
        fragment = re.sub(
            r"<\?xml\b.*?\?>",
            "",
            text,
            flags=re.IGNORECASE | re.DOTALL,
        )

        return ET.fromstring("<root>" + fragment + "</root>")


def iter_xml(source):
    """Accept a single XML file or recursively scan a directory."""
    if source.is_file():
        if source.suffix.lower() == ".xml":
            yield source
        return

    for directory, dirnames, filenames in os.walk(
        source,
        followlinks=False,
    ):
        dirnames.sort()

        for filename in sorted(filenames):
            if filename.lower().endswith(".xml"):
                yield Path(directory) / filename


def decode_lab(tints):
    """
    Convert normalized CorelDRAW LAB channels to CIELAB.

    L channel: 0..1 -> 0..100
    a channel: 0..1 -> -100..100
    b channel: 0..1 -> -100..100
    """
    values = [float(value.strip()) for value in tints.split(",")]

    if len(values) != 3:
        raise ValueError("LAB must contain exactly three values")

    if not all(0.0 <= value <= 1.0 for value in values):
        raise ValueError(f"LAB values out of normalized range: {values}")

    L = values[0] * 100.0
    a = (values[1] - 0.5) * 200.0
    b = (values[2] - 0.5) * 200.0

    return L, a, b


def extract_colors(path):
    """Extract every <cs> entry that contains a LAB color."""
    root = read_xml(path)
    results = []

    for element in root.iter():
        if local_tag(element.tag).lower() != "cs":
            continue

        fixed_id = element.attrib.get("fixedID")

        if fixed_id is None:
            continue

        try:
            color_id = int(fixed_id)
        except ValueError:
            print(
                f"[WARN] Invalid fixedID in {path}: {fixed_id}",
                file=sys.stderr,
            )
            continue

        if not 0 <= color_id <= 65535:
            print(
                f"[WARN] fixedID outside uint16_t range in {path}: "
                f"{color_id}",
                file=sys.stderr,
            )
            continue

        lab_tints = None

        for child in element.iter():
            if local_tag(child.tag).lower() != "color":
                continue

            if child.attrib.get("cs", "").upper() == "LAB":
                lab_tints = child.attrib.get("tints")
                break

        if not lab_tints:
            continue

        try:
            L, a, b = decode_lab(lab_tints)
        except ValueError as exc:
            print(
                f"[WARN] Invalid LAB for fixedID={color_id} "
                f"in {path}: {exc}",
                file=sys.stderr,
            )
            continue

        results.append((color_id, L, a, b))

    return results


def c_float(value):
    """Format a floating-point value for C source."""
    return f"{value:.6f}f"


def generate_header(colors, array_name):
    """Generate the C header containing the LAB array."""
    array_name_upper = re.sub(
        r"[^A-Za-z0-9_]",
        "_",
        array_name,
    ).upper()

    if not array_name or not re.fullmatch(
        r"[A-Za-z_][A-Za-z0-9_]*",
        array_name,
    ):
        raise ValueError(f"Invalid C array name: {array_name}")

    entries = []

    for color_id, L, a, b in colors:
        entries.append(
            f"    {{{color_id}, "
            f"{c_float(L)}, "
            f"{c_float(a)}, "
            f"{c_float(b)}}},"
        )

    return HEADER_TEMPLATE.format(
        guard=HEADER_GUARD,
        array_name=array_name,
        array_name_upper=array_name_upper,
        count=len(colors),
        entries="\n".join(entries),
    )


def main():
    parser = argparse.ArgumentParser(
        description=(
            "Extract LAB colors from CorelDRAW XML palette files "
            "and generate a C header."
        )
    )

    parser.add_argument(
        "source",
        help="Input XML file or directory containing XML files",
    )

    parser.add_argument(
        "-o",
        "--output",
        default="cdr_palette_lab.h",
        help="Output C header (default: cdr_palette_lab.h)",
    )

    parser.add_argument(
        "--array",
        default="cdrPaletteLab",
        help="C array name (default: cdrPaletteLab)",
    )

    args = parser.parse_args()

    source = Path(args.source)

    if not source.exists():
        parser.error(f"Input does not exist: {source}")

    if not source.is_file() and not source.is_dir():
        parser.error(f"Input is not a file or directory: {source}")

    colors = []
    files_scanned = 0
    errors = 0

    for path in iter_xml(source):
        files_scanned += 1

        try:
            extracted = extract_colors(path)
            colors.extend(extracted)

            print(
                f"[OK] {path}: {len(extracted)} LAB colors",
                file=sys.stderr,
            )

        except (OSError, ET.ParseError, UnicodeError, ValueError) as exc:
            errors += 1
            print(f"[WARN] {path}: {exc}", file=sys.stderr)

    # Sort by ID, then by LAB values for deterministic output.
    # Duplicate IDs are retained because different palettes may reuse IDs.
    colors.sort(key=lambda item: (item[0], item[1], item[2], item[3]))

    try:
        header = generate_header(colors, args.array)
        output = Path(args.output)
        output.parent.mkdir(parents=True, exist_ok=True)
        output.write_text(header, encoding="utf-8", newline="\n")
    except (OSError, ValueError) as exc:
        print(f"[ERROR] Cannot write output: {exc}", file=sys.stderr)
        sys.exit(1)

    print(f"\nXML files scanned: {files_scanned}")
    print(f"LAB colors extracted: {len(colors)}")
    print(f"Errors: {errors}")
    print(f"Output: {output.resolve()}")

    if not colors:
        print("No LAB colors found.", file=sys.stderr)
        sys.exit(1)


if __name__ == "__main__":
    main()
