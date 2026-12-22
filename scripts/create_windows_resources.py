#!/usr/bin/env python3
"""Build the resource archive and Windows resource script for CalChart."""

import argparse
from pathlib import Path
import zipfile


def add_directory(archive, directory, prefix):
    if not directory.is_dir():
        raise FileNotFoundError(f"Required resource directory not found: {directory}")
    files = sorted(path for path in directory.rglob("*") if path.is_file())
    if not files:
        raise ValueError(f"Resource directory is empty: {directory}")
    for path in files:
        archive.write(path, (Path(prefix) / path.relative_to(directory)).as_posix())


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--source", type=Path, required=True)
    parser.add_argument("--help-dir", type=Path, required=True)
    parser.add_argument("--archive", type=Path, required=True)
    parser.add_argument("--rc", type=Path, required=True)
    args = parser.parse_args()

    viewer = args.source / "viewer"
    for required in ("build/js/application.js", "build/css/app.css", "build/css/graph.css"):
        if not (viewer / required).is_file():
            raise FileNotFoundError(f"Required viewer asset not found: {viewer / required}")
    if not (args.help_dir / "index.html").is_file():
        raise FileNotFoundError(f"Help index not found: {args.help_dir / 'index.html'}")

    args.archive.parent.mkdir(parents=True, exist_ok=True)
    with zipfile.ZipFile(args.archive, "w", compression=zipfile.ZIP_DEFLATED) as archive:
        add_directory(archive, args.source / "resources/common", "resources")
        add_directory(archive, args.help_dir, "docs/html")
        for directory in ("build", "js", "css", "img"):
            add_directory(archive, viewer / directory, f"viewer/{directory}")
        archive.write(viewer / "index.html", "viewer/index.html")

    archive_path = args.archive.resolve().as_posix()
    args.rc.write_text(
        f'#pragma code_page(65001)\n101 RCDATA "{archive_path}"\n',
        encoding="utf-8",
    )


if __name__ == "__main__":
    main()
