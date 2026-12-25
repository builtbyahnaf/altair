#!/usr/bin/env python3
"""Pack a staged Altair Windows package directory into a deterministic NRQB payload.

NRQB format (all integers little-endian):
    4 bytes   magic 'NRQB'
    4 bytes   uint32 file count
    repeated for each file, sorted by relative path (UTF-8 byte order):
        2 bytes   uint16 relative path length in bytes
        N bytes   UTF-8 relative path, backslash separators, no leading '\'
        4 bytes   uint32 file data size in bytes
        M bytes   raw file data

The packer refuses symlinks/reparse points, non-regular files, invalid or
case-colliding Windows paths, and writes the output atomically through a
temporary file in the destination directory.

Usage:
    pack_payload.py [package_dir] [output_bin]
"""
from __future__ import annotations

import os
import stat
import struct
import sys

MAGIC = b"NRQB"
MAX_PATH_BYTES = 0xFFFF
MAX_FILE_BYTES = 0xFFFFFFFF
MAX_PATH_COMPONENT = 255
CHUNK = 1024 * 1024

INVALID_CHARS = set('<>:"|?*')
RESERVED_NAMES = {
    "CON", "PRN", "AUX", "NUL",
    *(f"COM{i}" for i in range(1, 10)),
    *(f"LPT{i}" for i in range(1, 10)),
}
FILE_ATTRIBUTE_REPARSE_POINT = 0x400


def is_reparse_stat(st: os.stat_result) -> bool:
    return bool(getattr(st, "st_file_attributes", 0) & FILE_ATTRIBUTE_REPARSE_POINT)


def validate_rel_path(rel: str) -> None:
    """Validate a backslash-separated Windows relative path."""
    if not rel:
        raise SystemExit("[PACK] Empty relative path.")
    try:
        encoded = rel.encode("utf-8")
    except UnicodeEncodeError as exc:
        raise SystemExit(f"[PACK] Path is not valid UTF-8: {rel!r} ({exc})") from exc
    if len(encoded) > MAX_PATH_BYTES:
        raise SystemExit(f"[PACK] Path exceeds {MAX_PATH_BYTES} bytes: {rel}")
    if "/" in rel:
        raise SystemExit(f"[PACK] Windows payload paths must use '\\' separators: {rel}")
    if rel.startswith("\\") or "\x00" in rel:
        raise SystemExit(f"[PACK] Absolute or NUL-containing path is not allowed: {rel!r}")

    parts = rel.split("\\")
    for part in parts:
        if part in ("", ".", ".."):
            raise SystemExit(f"[PACK] Invalid path component in: {rel!r}")
        if any(ord(ch) < 0x20 or ord(ch) == 0x7F for ch in part):
            raise SystemExit(f"[PACK] Control character in path: {rel!r}")
        if any(ch in INVALID_CHARS for ch in part):
            raise SystemExit(f"[PACK] Invalid Windows character in path: {rel!r}")
        if part.endswith(" ") or part.endswith("."):
            raise SystemExit(f"[PACK] Windows path component cannot end with space or dot: {rel!r}")
        if len(part) > MAX_PATH_COMPONENT:
            raise SystemExit(f"[PACK] Path component too long: {rel!r}")
        stem = part.split(".", 1)[0].upper()
        if stem in RESERVED_NAMES:
            raise SystemExit(f"[PACK] Reserved Windows device name in path: {rel!r}")


def collect_files(package_dir: str) -> list[tuple[str, str]]:
    """Return sorted (relative_backslash_path, absolute_path) pairs."""
    package_dir = os.path.abspath(package_dir)
    entries: list[tuple[str, str]] = []
    seen: dict[str, str] = {}

    for root, dirs, files in os.walk(package_dir, followlinks=False):
        dirs.sort()
        # Reject directory symlinks / junctions explicitly; os.walk with
        # followlinks=False does not descend into symlinks, but junctions on
        # Windows can be traversed in some Python versions.
        for name in list(dirs):
            full = os.path.join(root, name)
            st = os.lstat(full)
            if stat.S_ISLNK(st.st_mode) or is_reparse_stat(st):
                raise SystemExit(f"[PACK] Symbolic link/reparse directory not allowed: {full}")
        for name in sorted(files):
            full = os.path.join(root, name)
            st = os.lstat(full)
            if stat.S_ISLNK(st.st_mode) or is_reparse_stat(st):
                raise SystemExit(f"[PACK] Symbolic link/reparse file not allowed: {full}")
            if not stat.S_ISREG(st.st_mode):
                raise SystemExit(f"[PACK] Non-regular file not allowed in package: {full}")

            rel = os.path.relpath(full, package_dir)
            rel = rel.replace(os.sep, "\\").replace("/", "\\")
            validate_rel_path(rel)

            key = rel.casefold()
            if key in seen:
                raise SystemExit(f"[PACK] Case-insensitive duplicate package path: {rel} vs {seen[key]}")
            seen[key] = rel
            entries.append((rel, full))

    # Reject a payload where a file path is also used as a directory prefix
    # (which would make extraction fail midway).
    file_keys = set(seen)
    for rel, _ in entries:
        parts = rel.split("\\")
        for i in range(1, len(parts)):
            prefix = "\\".join(parts[:i]).casefold()
            if prefix in file_keys:
                raise SystemExit(f"[PACK] Path conflict: '{rel}' uses file '{prefix}' as a directory")

    entries.sort(key=lambda item: item[0].encode("utf-8"))
    return entries


def pack(package_dir: str, output_bin: str) -> None:
    package_dir = os.path.abspath(package_dir)
    output_bin = os.path.abspath(output_bin)

    if not os.path.isdir(package_dir):
        raise SystemExit(f"[PACK] Package directory not found: {package_dir}")
    try:
        common = os.path.commonpath([package_dir, output_bin])
    except ValueError as exc:
        raise SystemExit(f"[PACK] Cannot compare package and output paths: {exc}") from exc
    if common.casefold() == package_dir.casefold():
        raise SystemExit("[PACK] Output payload must not be written inside the package directory.")

    files = collect_files(package_dir)
    if not files:
        raise SystemExit(f"[PACK] Package directory is empty: {package_dir}")

    total_size = 0
    for rel, full in files:
        size = os.path.getsize(full)
        if size > MAX_FILE_BYTES:
            raise SystemExit(f"[PACK] File too large for NRQB (>4 GiB): {rel}")
        total_size += size

    print(
        f"[PACK] Packing {len(files)} files ({total_size / (1024 * 1024):.2f} MB) "
        f"from {package_dir}"
    )

    os.makedirs(os.path.dirname(output_bin) or ".", exist_ok=True)
    tmp_path = f"{output_bin}.tmp.{os.getpid()}"
    try:
        with open(tmp_path, "wb") as out:
            out.write(MAGIC)
            out.write(struct.pack("<I", len(files)))
            for rel, full in files:
                path_bytes = rel.encode("utf-8")
                size = os.path.getsize(full)
                out.write(struct.pack("<H", len(path_bytes)))
                out.write(path_bytes)
                out.write(struct.pack("<I", size))
                written = 0
                with open(full, "rb") as src:
                    while True:
                        chunk = src.read(CHUNK)
                        if not chunk:
                            break
                        out.write(chunk)
                        written += len(chunk)
                if written != size:
                    raise SystemExit(
                        f"[PACK] Size changed while packing {rel}: expected {size}, read {written}"
                    )
            out.flush()
            os.fsync(out.fileno())
        os.replace(tmp_path, output_bin)
    finally:
        if os.path.exists(tmp_path):
            try:
                os.remove(tmp_path)
            except OSError:
                pass

    out_size = os.path.getsize(output_bin)
    print(f"[PACK] Created {output_bin} ({out_size / (1024 * 1024):.2f} MB)")


def main(argv: list[str]) -> int:
    script_dir = os.path.dirname(os.path.abspath(__file__))
    installer_root = os.path.dirname(script_dir)
    package_dir = os.path.join(installer_root, "dist", "package")
    output_bin = os.path.join(installer_root, "dist", "payload.bin")

    if len(argv) > 1:
        package_dir = argv[1]
    if len(argv) > 2:
        output_bin = argv[2]

    pack(package_dir, output_bin)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
