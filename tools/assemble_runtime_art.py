#!/usr/bin/env python3
"""Verify and extract the bundled Rift Warden runtime concept-art package."""
from __future__ import annotations

import argparse
import base64
import binascii
import json
import re
import struct
import zipfile
from pathlib import Path, PurePosixPath
from io import BytesIO

EXPECTED = {
    "00_main_menu_keyart.bmp",
    "01_the_last_hearth.bmp",
    "02_bellfoundry_steps.bmp",
    "03_ash_orchard.bmp",
    "04_drowned_gallery.bmp",
    "05_tollkeepers_causeway.bmp",
    "06_oathbound_duelist.bmp",
    "07_forge_companion.bmp",
    "08_witch_chronicler.bmp",
    "09_hooded_cartographer.bmp",
    "10_hearth_crest_messenger.bmp",
    "11_chapel_of_knotted_vows.bmp",
    "12_crownless_court.bmp",
    "13_the_last_gate.bmp",
    "14_rift_warden.bmp",
    "15_dawn_after_the_rift.bmp",
    "runtime-art-manifest.json",
}


def fail(message: str) -> None:
    raise SystemExit(f"runtime art pack: {message}")


def decode_archive(assets_dir: Path) -> bytes:
    parts = sorted(assets_dir.glob("runtime_art_v1.zip.b64.part*"))
    if not parts:
        fail("no runtime_art_v1.zip.b64.partNN chunks found")
    if [p.name.rsplit("part", 1)[-1] for p in parts] != [
        f"{i:02d}" for i in range(len(parts))
    ]:
        fail("base64 chunk names are not a contiguous two-digit sequence")
    encoded = "".join(p.read_text(encoding="ascii").strip() for p in parts)
    try:
        data = base64.b64decode(encoded, validate=True)
    except (binascii.Error, ValueError) as exc:
        fail(f"base64 decode failed: {exc}")
    return data


def validate_bmp(name: str, data: bytes) -> None:
    if len(data) < 54 or data[:2] != b"BM":
        fail(f"{name} is not a Windows BMP")
    declared_size = struct.unpack_from("<I", data, 2)[0]
    pixel_offset = struct.unpack_from("<I", data, 10)[0]
    width, height = struct.unpack_from("<ii", data, 18)
    bits_per_pixel = struct.unpack_from("<H", data, 28)[0]
    compression = struct.unpack_from("<I", data, 30)[0]
    colors_used = struct.unpack_from("<I", data, 46)[0]
    palette_count = colors_used or 256
    if declared_size != len(data) or width <= 0 or height == 0:
        fail(f"{name} has an invalid size or dimensions")
    if bits_per_pixel != 8 or compression != 0:
        fail(f"{name} must be 8-bit indexed BI_RGB")
    if pixel_offset < 54 + palette_count * 4 or pixel_offset > len(data):
        fail(f"{name} has an invalid palette/pixel offset")
    row_bytes = ((width + 3) // 4) * 4
    if pixel_offset + row_bytes * abs(height) > len(data):
        fail(f"{name} pixel data is truncated")


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--assets-dir", type=Path, required=True)
    parser.add_argument("--output-dir", type=Path, required=True)
    args = parser.parse_args()
    archive_bytes = decode_archive(args.assets_dir)
    try:
        with zipfile.ZipFile(BytesIO(archive_bytes)) as archive:
            broken = archive.testzip()
            if broken:
                fail(f"ZIP CRC error in {broken}")
            names = set(archive.namelist())
            if names != EXPECTED:
                fail(f"unexpected archive member set: missing={sorted(EXPECTED - names)}, extra={sorted(names - EXPECTED)}")
            for name in names:
                item = PurePosixPath(name)
                if item.is_absolute() or ".." in item.parts or len(item.parts) != 1:
                    fail(f"unsafe archive path: {name}")
            files = {name: archive.read(name) for name in names}
    except zipfile.BadZipFile as exc:
        fail(f"invalid ZIP archive: {exc}")

    for name in EXPECTED:
        if name.endswith(".bmp"):
            validate_bmp(name, files[name])
    try:
        manifest = json.loads(files["runtime-art-manifest.json"].decode("utf-8"))
    except (UnicodeDecodeError, json.JSONDecodeError) as exc:
        fail(f"runtime manifest is invalid: {exc}")
    if manifest.get("schema") != "rift-warden.runtime-art.v1" or manifest.get("concept_count") != 15:
        fail("runtime manifest does not describe the 15-concept contract")
    if manifest.get("runtime_image_count") != 16:
        fail("runtime manifest must declare 16 images")

    args.output_dir.mkdir(parents=True, exist_ok=True)
    for name, data in files.items():
        (args.output_dir / name).write_bytes(data)
    print(f"Extracted {len([n for n in files if n.endswith('.bmp')])} indexed BMP images for the 15 concepts.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
