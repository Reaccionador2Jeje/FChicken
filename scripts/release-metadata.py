#!/usr/bin/env python3
"""Generate verifiable metadata for a FChicken build artifact."""
from __future__ import annotations

import argparse
import hashlib
import json
import re
import sys
from pathlib import Path

PROJECT = "FChicken"
EDITIONS = {"classic", "server", "lite", "retro", "rescue", "micro"}
TARGETS = {"x86_64", "x86_32", "x86_16", "z80", "mos6502"}
CHANNELS = {"development", "preview", "stable"}
VERSION_RE = re.compile(r"^(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)\.(0|[1-9][0-9]*)(?:-[0-9A-Za-z.-]+)?(?:\+[0-9A-Za-z.-]+)?$")


def sha256_file(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def build_manifest(image: Path, version: str, target: str, edition: str, channel: str) -> dict:
    if not VERSION_RE.fullmatch(version):
        raise ValueError(f"invalid version: {version}")
    if target not in TARGETS:
        raise ValueError(f"unsupported target: {target}")
    if edition not in EDITIONS:
        raise ValueError(f"unsupported edition: {edition}")
    if channel not in CHANNELS:
        raise ValueError(f"unsupported channel: {channel}")
    if not image.is_file():
        raise ValueError(f"image does not exist or is not a regular file: {image}")
    size = image.stat().st_size
    if size <= 0:
        raise ValueError("image is empty")
    return {
        "schema_version": 1,
        "project": PROJECT,
        "version": version,
        "edition": edition,
        "target": target,
        "channel": channel,
        "artifact": {
            "filename": image.name,
            "format": image.suffix.lstrip(".") or "binary",
            "size_bytes": size,
            "sha256": sha256_file(image),
        },
    }


def write_metadata(manifest: dict, output_dir: Path) -> tuple[Path, Path]:
    output_dir.mkdir(parents=True, exist_ok=True)
    artifact = manifest["artifact"]["filename"]
    stem = Path(artifact).stem
    manifest_path = output_dir / f"{stem}.manifest.json"
    checksum_path = output_dir / f"{stem}.sha256"
    encoded = json.dumps(manifest, indent=2, sort_keys=True) + "\n"
    manifest_path.write_text(encoded, encoding="utf-8")
    checksum_path.write_text(
        f'{manifest["artifact"]["sha256"]}  {artifact}\n',
        encoding="ascii",
    )
    return manifest_path, checksum_path


def parse_args(argv: list[str] | None = None) -> argparse.Namespace:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--image", required=True, type=Path, help="built ISO or image file")
    parser.add_argument("--version", required=True, help="semantic project version")
    parser.add_argument("--target", required=True, choices=sorted(TARGETS))
    parser.add_argument("--edition", default="classic", choices=sorted(EDITIONS))
    parser.add_argument("--channel", default="development", choices=sorted(CHANNELS))
    parser.add_argument("--output-dir", type=Path, help="defaults to the image directory")
    return parser.parse_args(argv)


def main(argv: list[str] | None = None) -> int:
    args = parse_args(argv)
    try:
        manifest = build_manifest(args.image, args.version, args.target, args.edition, args.channel)
        output_dir = args.output_dir or args.image.parent
        manifest_path, checksum_path = write_metadata(manifest, output_dir)
    except (OSError, ValueError) as error:
        print(f"release-metadata: error: {error}", file=sys.stderr)
        return 2
    print(json.dumps(manifest, indent=2, sort_keys=True))
    print(f"Manifest: {manifest_path}")
    print(f"Checksum: {checksum_path}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
