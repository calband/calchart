#!/usr/bin/env python3

import argparse
import collections
import concurrent.futures
import gzip
import json
import pathlib
import re
import statistics
import subprocess
import sys
import tempfile

Description = """
Estimate how much larger show files become when saved as shw2 (JSON).
Each show is exported with calchart_cmd using the same compact layout as
"Export to shw2..." and compared with the original file on disk.

Example:
shw2_size_estimator.py -d resources/show_archive/known_good
"""

REPO_ROOT = pathlib.Path(__file__).resolve().parent.parent

TOKEN = re.compile(rb'(?P<string>"(?:[^"\\]|\\.)*")(?P<colon>:)?|(?P<punct>[{}\[\],:])|(?P<space>\s+)|(?P<scalar>[^{}\[\],:\s"]+)')


def parse_arguments():
    parser = argparse.ArgumentParser(description=Description, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("-d", "--target-directory", type=pathlib.Path,
                        default=REPO_ROOT / "resources/show_archive/known_good",
                        help="Directory searched recursively for .shw files")
    parser.add_argument("-c", "--calchart_cmd", type=pathlib.Path,
                        help="Path to calchart_cmd (defaults to the newest one under ./build)")
    parser.add_argument("-v", "--verbose", action="store_true", help="Print a line for every file")
    return parser.parse_args()


def find_calchart_cmd():
    candidates = [p for p in (REPO_ROOT / "build").glob("**/tools/calchart_cmd/**/calchart_cmd*")
                  if p.is_file() and p.name in ("calchart_cmd", "calchart_cmd.exe")]
    return max(candidates, key=lambda p: p.stat().st_mtime, default=None)


def format_version(data):
    # Header is "INGLGURK" followed by the major and minor version digits, e.g. "INGLGU38"
    if data[:6] == b"INGLGU" and data[6:8].isalnum():
        if data[6:8] == b"RK":
            return "original"
        return f"{chr(data[6])}.{chr(data[7])}"
    return "unknown"


def token_breakdown(text):
    totals = collections.Counter()
    for match in TOKEN.finditer(text):
        size = len(match.group())
        if match.group("colon"):
            totals["key names (with quotes and colon)"] += size
        elif match.group("string"):
            totals["string values"] += size
        elif match.group("punct"):
            totals["braces, brackets, commas"] += size
        elif match.group("space"):
            totals["whitespace"] += size
        else:
            totals["numbers, booleans"] += size
    return totals


def section_breakdown(show):
    def size(value):
        return len(json.dumps(value, separators=(",", ":"), ensure_ascii=False).encode())

    totals = collections.Counter()
    for key, value in show.items():
        if key != "sheets":
            totals[key] += size(value)
    for sheet in show.get("sheets", []):
        for key, value in sheet.items():
            totals[f"sheets.{key}"] += size(value)
    return totals


def raw_image_bytes(show, deduplicated):
    # shw stores these bytes as-is, while shw2 stores them as base64
    def size(data):
        return sum(len(encoded) * 3 // 4 - encoded[-2:].count("=") for encoded in (data["data"], data["alpha"]))

    images = [image for sheet in show.get("sheets", []) for image in sheet.get("background_images", [])]
    registry = show.get("image_registry")
    if registry is None:
        return sum(size(image["data"]) for image in images)
    # sheets refer to images by id; an shw file without its own registry holds a copy per use
    if deduplicated:
        return sum(size(data) for data in registry)
    return sum(size(registry[image["image_id"]]) for image in images)


def measure(calchart_cmd, path):
    original = path.read_bytes()
    with tempfile.TemporaryDirectory() as temp_dir:
        out = pathlib.Path(temp_dir) / "show.shw2"
        result = subprocess.run(
            [str(calchart_cmd), "parse", str(path), f"--showjson_out={out}", "--jsonwidth=0"],
            capture_output=True, text=True, errors="replace")
        if result.returncode != 0 or not out.exists() or out.stat().st_size == 0:
            return path, None, (result.stderr or result.stdout).strip()[:200]
        exported = out.read_bytes()
    show = json.loads(exported)
    sections = section_breakdown(show)
    image_bytes = raw_image_bytes(show, deduplicated=b"IMGR" in original)
    image_json = sections["sheets.background_images"] + sections["image_registry"] if image_bytes else 0
    return path, {
        "has_images": image_bytes > 0,
        "shw_show_data": len(original) - image_bytes,
        "shw2_show_data": len(exported) - image_json,
        "version": format_version(original),
        "shw": len(original),
        "shw2": len(exported),
        "shw_gz": len(gzip.compress(original, mtime=0)),
        "shw2_gz": len(gzip.compress(exported, mtime=0)),
        "tokens": token_breakdown(exported),
        "sections": sections,
    }, None


def kib(size):
    return f"{size / 1024:,.1f} KiB"


def print_comparison(label, rows, before, after):
    old = sum(r[before] for r in rows)
    new = sum(r[after] for r in rows)
    ratios = [r[after] / r[before] for r in rows]
    print(f"{label}")
    print(f"  total:     {kib(old)} -> {kib(new)}  ({new / old:.2f}x, {(new - old) / old:+.0%})")
    print(f"  per file:  median {statistics.median(ratios):.2f}x, min {min(ratios):.2f}x, max {max(ratios):.2f}x")


def print_breakdown(title, totals, limit=None):
    total = sum(totals.values())
    print(f"\n{title}")
    for name, size in totals.most_common(limit):
        print(f"  {name:<36} {kib(size):>14}  {size / total:6.1%}")


def main():
    args = parse_arguments()
    calchart_cmd = args.calchart_cmd or find_calchart_cmd()
    if calchart_cmd is None or not calchart_cmd.is_file():
        sys.exit("calchart_cmd not found; build it or pass --calchart_cmd")
    files = sorted(args.target_directory.rglob("*.shw"))
    if not files:
        sys.exit(f"No .shw files found in {args.target_directory}")

    with concurrent.futures.ThreadPoolExecutor() as pool:
        results = list(pool.map(lambda f: measure(calchart_cmd.resolve(), f), files))

    rows = []
    for path, row, error in results:
        name = path.relative_to(args.target_directory)
        if row is None:
            print(f"skipped {name}: {error}", file=sys.stderr)
            continue
        rows.append(row)
        if args.verbose:
            print(f"{str(name):<50} {row['version']:<8} {row['shw']:>9} -> {row['shw2']:>9}  "
                  f"{row['shw2'] / row['shw']:5.2f}x")
    if not rows:
        sys.exit("No files could be converted")

    print(f"\nMeasured {len(rows)} of {len(files)} files using {calchart_cmd}\n")
    print_comparison("Uncompressed (shw -> shw2)", rows, "shw", "shw2")
    print_comparison("Gzipped (shw.gz -> shw2.gz)", rows, "shw_gz", "shw2_gz")

    print_comparison("Show data only (background images removed from both)", rows, "shw_show_data", "shw2_show_data")
    for has_images, label in ((True, "Files with background images"), (False, "Files without background images")):
        group = [r for r in rows if r["has_images"] == has_images]
        if group:
            print_comparison(f"{label} ({len(group)}), whole file", group, "shw", "shw2")

    print("\nShow data growth by original format version")
    for version in sorted({r["version"] for r in rows}):
        group = [r for r in rows if r["version"] == version]
        ratio = sum(r["shw2_show_data"] for r in group) / sum(r["shw_show_data"] for r in group)
        print(f"  {version:<10} {len(group):>3} files  {ratio:.2f}x")

    print_breakdown("shw2 bytes by token type",
                    sum((r["tokens"] for r in rows), collections.Counter()))
    print_breakdown("shw2 bytes by section (values only)",
                    sum((r["sections"] for r in rows), collections.Counter()), limit=10)


if __name__ == "__main__":
    main()
