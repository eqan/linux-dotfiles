#!/usr/bin/env python3
"""Scope Glide's hint traversal to the active modal when one is open."""

from __future__ import annotations

import os
from pathlib import Path
import re
import shutil
import stat
import sys
import zipfile


ENTRY = "chrome/glide/content/hinting.mjs"
PATCH_MARKER = "LARBS: modal-scoped hint discovery"
HINT_LOOP = re.compile(
    rb"(?P<indent>^[ \t]*)var hints\s*=\s*\[\];\n\n"
    rb"(?P=indent)let i = 0;\n"
    rb"(?P=indent)for \(const target of this\.hintable_targets\(document, opts\)\) \{",
    re.MULTILINE,
)


def scoped_hint_loop(indent: bytes) -> bytes:
    lines = [
        b"var hints = [];",
        b"",
        b"// " + PATCH_MARKER.encode(),
        b"const dialog_selector = '[aria-modal=\"true\"], dialog[open], [role=\"dialog\"], .artdeco-modal';",
        b"const active_element = document.activeElement;",
        b"let hint_root = active_element instanceof Element",
        b"  ? active_element.closest(dialog_selector)",
        b"  : null;",
        b"if (!hint_root || !DOM.is_visible(hint_root)) {",
        b"  hint_root = null;",
        b"  for (const dialog of document.querySelectorAll(dialog_selector)) {",
        b"    if (DOM.is_visible(dialog)) hint_root = dialog;",
        b"  }",
        b"}",
        b"const hint_scope = hint_root ?? document;",
        b"",
        b"let i = 0;",
        b"for (const target of this.hintable_targets(hint_scope, opts)) {",
    ]
    return b"\n".join(indent + line if line else b"" for line in lines)


def patch_archive(glide_root: Path) -> bool:
    archive = glide_root / "omni.ja"
    if not archive.is_file():
        raise SystemExit(f"Missing Glide archive: {archive}")

    with zipfile.ZipFile(archive, "r") as source:
        try:
            module = source.read(ENTRY)
        except KeyError as error:
            raise SystemExit(f"Glide archive has no {ENTRY}") from error

        if PATCH_MARKER.encode() in module:
            print("Glide dialog-scoped hint traversal is already installed.")
            return False

        matches = list(HINT_LOOP.finditer(module))
        if len(matches) != 1:
            raise SystemExit(
                "Glide hint resolver did not match the pinned patch anchor; "
                "leaving the browser archive unchanged."
            )

        match = matches[0]
        indent = match.group("indent")
        patched_module = (
            module[:match.start()]
            + scoped_hint_loop(indent)
            + module[match.end():]
        )
        infos = source.infolist()
        archive_comment = source.comment

        backup = archive.with_name("omni.ja.larbs-original")
        if not backup.exists():
            shutil.copy2(archive, backup)

    temp_archive = archive.with_name(f".omni.ja.{os.getpid()}.tmp")
    try:
        with zipfile.ZipFile(archive, "r") as source, zipfile.ZipFile(
            temp_archive, "w"
        ) as target:
            target.comment = archive_comment
            for info in infos:
                payload = patched_module if info.filename == ENTRY else source.read(info)
                target.writestr(info, payload)

        with zipfile.ZipFile(temp_archive, "r") as check:
            if check.testzip() is not None:
                raise SystemExit("Patched Glide archive failed ZIP integrity check.")
            if PATCH_MARKER.encode() not in check.read(ENTRY):
                raise SystemExit("Patched hint resolver marker was not found.")

        os.chmod(temp_archive, stat.S_IMODE(archive.stat().st_mode))
        os.replace(temp_archive, archive)
    finally:
        temp_archive.unlink(missing_ok=True)

    print("Installed dialog-scoped hint traversal in Glide.")
    return True


def check_archive(glide_root: Path) -> None:
    archive = glide_root / "omni.ja"
    backup = glide_root / "omni.ja.larbs-original"
    if not archive.is_file() or not backup.is_file():
        raise SystemExit("Glide dialog-hint patch or original archive backup is missing.")
    with zipfile.ZipFile(archive, "r") as installed:
        module = installed.read(ENTRY)
    if PATCH_MARKER.encode() not in module:
        raise SystemExit("Glide dialog-scoped hint traversal is not installed.")
    print("Glide dialog-scoped hint traversal is installed.")


if __name__ == "__main__":
    if len(sys.argv) == 3 and sys.argv[1] == "--check":
        check_archive(Path(sys.argv[2]).expanduser().resolve())
        raise SystemExit(0)
    if len(sys.argv) != 2:
        raise SystemExit(
            f"Usage: {Path(sys.argv[0]).name} [--check] GLIDE_INSTALL_DIR"
        )
    patch_archive(Path(sys.argv[1]).expanduser().resolve())
