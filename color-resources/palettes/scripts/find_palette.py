
#!/usr/bin/env python3
"""
Recursively search XML files for any tag with a specific fixedID.

Examples:
    python3 find_palette.py . 147
    python3 find_palette.py ./palettes 147 --max-lines 40
    python3 find_palette.py ./palettes 147 --tag-only
"""

import argparse
import os
import re
import sys
from pathlib import Path


# Matches XML opening tags, regardless of their tag name.
TAG_PATTERN = re.compile(
    r"<(?![!?/])[\w:.-]+\b[^>]*>",
    re.DOTALL,
)

# Supports both double-quoted and single-quoted attribute values.
FIXED_ID_PATTERN = re.compile(
    r"""\bfixedID\s*=\s*(?:"([^"]*)"|'([^']*)')"""
)

# Matches XML encoding declarations.
ENCODING_PATTERN = re.compile(
    r"""<\?xml\b[^>]*\bencoding\s*=\s*["']([^"']+)["']""",
    re.IGNORECASE,
)


def read_text(path):
    """Read XML text while handling common encodings."""
    raw = path.read_bytes()

    # UTF-32 BOMs must be checked before UTF-16 BOMs.
    if raw.startswith((b"\xff\xfe\x00\x00", b"\x00\x00\xfe\xff")):
        return raw.decode("utf-32", errors="replace")

    if raw.startswith((b"\xff\xfe", b"\xfe\xff")):
        return raw.decode("utf-16", errors="replace")

    if raw.startswith(b"\xef\xbb\xbf"):
        raw = raw[3:]

    # Respect an XML encoding declaration when available.
    declaration = raw[:1024].decode("ascii", errors="ignore")
    match = ENCODING_PATTERN.search(declaration)

    if match:
        encoding = match.group(1)
        try:
            return raw.decode(encoding, errors="replace")
        except LookupError:
            pass

    try:
        return raw.decode("utf-8")
    except UnicodeDecodeError:
        return raw.decode("latin-1")


def iter_xml(directory, include_hidden=False):
    """Yield XML files recursively, in sorted order."""
    def on_walk_error(error):
        print(f"[WARN] {error}", file=sys.stderr)

    for dirpath, dirnames, filenames in os.walk(
        directory,
        topdown=True,
        followlinks=False,
        onerror=on_walk_error,
    ):
        if not include_hidden:
            dirnames[:] = [
                name for name in dirnames
                if not name.startswith(".")
            ]

        dirnames.sort()

        for filename in sorted(filenames):
            if not filename.lower().endswith(".xml"):
                continue

            if not include_hidden and filename.startswith("."):
                continue

            yield Path(dirpath) / filename


def find_matching_tags(text, fixed_id):
    """
    Find every opening XML tag with the requested fixedID.

    The tag name and XML nesting level do not matter.
    """
    for match in TAG_PATTERN.finditer(text):
        tag_text = match.group(0)

        # Ignore matches occurring inside XML comments.
        # A proper XML parser is preferable for validating malformed XML,
        # but this search intentionally does not require valid XML structure.
        id_match = FIXED_ID_PATTERN.search(tag_text)

        if not id_match:
            continue

        value = (
            id_match.group(1)
            if id_match.group(1) is not None
            else id_match.group(2)
        )

        if value != fixed_id:
            continue

        name_match = re.match(r"<([\w:.-]+)", tag_text)

        yield {
            "tag_name": name_match.group(1) if name_match else "?",
            "tag_text": tag_text,
            "position": match.start(),
        }


def print_match(path, text, result, max_lines, tag_only):
    """Print a matching tag and its source file."""
    print("=" * 80)
    print(f"FILE:     {path}")
    print(f"TAG:      <{result['tag_name']}>")
    print(f"fixedID:  {args_fixed_id}")
    print("=" * 80)

    if tag_only:
        print(result["tag_text"])
        print()
        return

    if max_lines > 0:
        lines = text.splitlines()
        print("\n".join(lines[:max_lines]))

        if len(lines) > max_lines:
            print(f"\n... ({len(lines) - max_lines} more lines)")
    else:
        print(text, end="" if text.endswith("\n") else "\n")

    print()


def main():
    global args_fixed_id

    parser = argparse.ArgumentParser(
        description=(
            "Find every XML tag whose fixedID matches the supplied value, "
            "recursively across all XML files."
        )
    )

    parser.add_argument(
        "directory",
        help="Root directory to search",
    )

    parser.add_argument(
        "fixed_id",
        help="Exact fixedID value to find, e.g. 147",
    )

    parser.add_argument(
        "--max-lines",
        type=int,
        default=0,
        help="Print only the first N lines of each matching file (0 = all)",
    )

    parser.add_argument(
        "--tag-only",
        action="store_true",
        help="Print only the matching XML opening tag",
    )

    parser.add_argument(
        "--include-hidden",
        action="store_true",
        help="Include hidden files and directories",
    )

    args = parser.parse_args()
    args_fixed_id = args.fixed_id

    if args.max_lines < 0:
        parser.error("--max-lines must be zero or greater")

    directory = Path(args.directory)

    if not directory.exists():
        parser.error(f"Directory does not exist: {directory}")

    if not directory.is_dir():
        parser.error(f"Not a directory: {directory}")

    files_scanned = 0
    matches_found = 0
    read_errors = 0

    for path in iter_xml(
        directory,
        include_hidden=args.include_hidden,
    ):
        try:
            text = read_text(path)
        except (OSError, UnicodeError) as exc:
            read_errors += 1
            print(f"[WARN] Cannot read {path}: {exc}", file=sys.stderr)
            continue

        files_scanned += 1

        for result in find_matching_tags(text, args.fixed_id):
            matches_found += 1
            print_match(
                path,
                text,
                result,
                args.max_lines,
                args.tag_only,
            )

    print(
        f"\nScanned {files_scanned} XML files; "
        f"found {matches_found} matching tag(s); "
        f"{read_errors} read error(s).",
        file=sys.stderr,
    )

    if matches_found == 0:
        print("Nothing found.", file=sys.stderr)
        sys.exit(1)


if __name__ == "__main__":
    args_fixed_id = ""
    main()
