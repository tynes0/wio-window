"""Install only pinned GLFW files; never extract arbitrary ZIP paths."""

import argparse
import hashlib
import os
from pathlib import Path
import sys
import tempfile
from urllib.request import urlopen
import zipfile

ROOT = Path(__file__).resolve().parents[1]
URL = "https://github.com/glfw/glfw/releases/download/3.4/glfw-3.4.bin.WIN64.zip"
ARCHIVE_SHA256 = "54efa829400f2a0537f742b2b3bdd74e437bb4f2f048e4b7d3c5557d11a611e6"
FILES = {
    "include/GLFW/glfw3.h": ("native/include/GLFW/glfw3.h", "aa370985f6b493bbe0358a36ab49f5780a6397c0209c6d98a62143dea595b73c"),
    "include/GLFW/glfw3native.h": ("native/include/GLFW/glfw3native.h", "40035881fdc02a9ab265c2086338f749a0411e1c15b68fada678fa34e8bd8958"),
    "lib-mingw-w64/libglfw3.a": ("native/lib/libglfw3.a", "d1092317454544d569951528fccf65f08852ed501315812409687e7fee9f4067"),
    "LICENSE.md": ("native/GLFW-LICENSE.md", "149704059b5d0bf551637e50042dd4de9c2cae921021f6636298911e3a5f9462"),
}


def digest(data):
    return hashlib.sha256(data).hexdigest()


def install(options):
    selected = {name: record for name, record in FILES.items()
                if not options.headers_only or name != "lib-mingw-w64/libglfw3.a"}
    pending = []
    for member, (relative, expected) in selected.items():
        target = ROOT / relative
        if not target.resolve().is_relative_to(ROOT):
            raise ValueError(f"Dependency destination escapes the checkout: {target}")
        if target.is_file() and digest(target.read_bytes()) == expected:
            continue
        if options.check:
            raise ValueError(f"Missing or modified pinned dependency: {relative}")
        if target.exists() and not options.replace:
            raise ValueError(f"Preserving modified file: {relative}; review it before using --replace")
        pending.append((member, target, expected))

    if not pending:
        print("GLFW 3.4 dependency hashes verified.")
        return

    if not options.headers_only and os.name != "nt":
        raise ValueError("The archive's binary is Windows x64 MinGW only. Use --headers-only for mock tests.")

    with tempfile.TemporaryDirectory(prefix="wiowindow-glfw-") as directory:
        archive = options.archive
        if archive is None:
            archive = Path(directory) / "glfw.zip"
            with urlopen(URL, timeout=60) as response, archive.open("wb") as output:
                while block := response.read(1024 * 1024):
                    output.write(block)
        if digest(archive.read_bytes()) != ARCHIVE_SHA256:
            raise ValueError("GLFW archive SHA-256 mismatch; no dependency was installed.")

        with zipfile.ZipFile(archive) as source:
            payloads = [(target, source.read("glfw-3.4.bin.WIN64/" + member), expected)
                        for member, target, expected in pending]
        if any(digest(data) != expected for _, data, expected in payloads):
            raise ValueError("GLFW member SHA-256 mismatch; no dependency was installed.")

        for target, data, _ in payloads:
            target.parent.mkdir(parents=True, exist_ok=True)
            with tempfile.NamedTemporaryFile(prefix=".glfw-", dir=target.parent, delete=False) as output:
                temporary = Path(output.name)
                output.write(data)
            try:
                temporary.replace(target)
            finally:
                temporary.unlink(missing_ok=True)
            print(f"Installed {target.relative_to(ROOT)}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true", help="Verify installed hashes without downloading/writing")
    parser.add_argument("--headers-only", action="store_true", help="Portable GLFW declarations for C++ mock tests")
    parser.add_argument("--replace", action="store_true", help="Explicitly replace reviewed modified dependency files")
    parser.add_argument("--archive", type=Path, help="Use a local archive, still requiring the pinned SHA-256")
    options = parser.parse_args()
    if options.check and options.replace:
        parser.error("--check and --replace cannot be combined")
    try:
        install(options)
        return 0
    except (OSError, ValueError, zipfile.BadZipFile) as error:
        print(f"GLFW setup failed: {error}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
