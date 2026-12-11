"""WioWindow verification. Development defaults to VM; --backend both is final parity."""

import argparse
import hashlib
from datetime import datetime, timezone
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import time

ROOT = Path(__file__).resolve().parents[1]
SUITES = {
    "smoke": (ROOT / "examples/desktop/wio.makewio", "WioWindow smoke: OK", ["--smoke"]),
    "contracts": (ROOT / "tests/contracts/wio.makewio", "wiowindow-contracts-ok", []),
    "application": (ROOT / "tests/application/wio.makewio", "wiowindow-application-ok", []),
    "opengl": (ROOT / "tests/opengl/wio.makewio", "wiowindow-opengl-ok", []),
}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--wio", type=Path)
    parser.add_argument("--wio-root", type=Path)
    parser.add_argument("--backend", choices=("vm", "native", "both"), default="vm")
    parser.add_argument("--suite", choices=("all", *SUITES), default="all")
    parser.add_argument("--config", choices=("Debug", "Release"), default="Debug")
    parser.add_argument("--library", action="store_true", help="Also build the root static library for selected backends")
    parser.add_argument("--check-only", action="store_true")
    options = parser.parse_args()
    executable = options.wio or shutil.which("wio")
    if not executable:
        parser.error("Install Wio or pass --wio FILE")
    executable = Path(executable).resolve()
    candidates = [options.wio_root] if options.wio_root else list(executable.parents)
    toolchain = next((candidate.resolve() for candidate in candidates if candidate and
                      (candidate / "std").is_dir() and (candidate / "sdk/include").is_dir()), None)
    if toolchain is None:
        parser.error("Could not find the Wio toolchain root; pass --wio-root")
    environment = os.environ.copy()
    environment["WIO_ROOT"] = str(toolchain)
    environment["NO_COLOR"] = "1"
    report_root = ROOT / "build/validation"
    report_root.mkdir(parents=True, exist_ok=True)
    stamp = datetime.now(timezone.utc).strftime("%Y%m%dT%H%M%S.%fZ")
    report_file = report_root / f"{stamp}-{os.getpid()}.json"
    report = {"wio": str(executable), "toolchain": str(toolchain), "backend": options.backend,
              "compilerSha256": hashlib.sha256(executable.read_bytes()).hexdigest(),
              "config": options.config, "steps": [], "scope": "selected WioWindow contracts, not hardware qualification"}
    try:
        revision = subprocess.run(["git", "rev-parse", "HEAD"], cwd=ROOT, capture_output=True,
                                  text=True, check=True, timeout=10)
        changes = subprocess.run(["git", "status", "--porcelain"], cwd=ROOT, capture_output=True,
                                 text=True, check=True, timeout=10)
        report["sourceRevision"] = revision.stdout.strip()
        report["sourceDirty"] = bool(changes.stdout.strip())
    except (OSError, subprocess.SubprocessError):
        report["sourceRevision"] = None

    def run(arguments, marker=None):
        command = [str(executable), *map(str, arguments)]
        print("Running", " ".join(command), flush=True)
        started = time.monotonic()
        row = {"command": command, "state": "running"}
        report["steps"].append(row)
        report_file.write_text(json.dumps(report, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
        result = subprocess.run(command, cwd=ROOT, env=environment, capture_output=True,
                                timeout=300)
        stdout = result.stdout.decode("utf-8", errors="replace")
        stderr = result.stderr.decode("utf-8", errors="replace")
        row.update({"seconds": time.monotonic() - started, "state": "finished",
                    "exitCode": result.returncode, "stdout": stdout, "stderr": stderr})
        report_file.write_text(json.dumps(report, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
        if result.returncode or (marker is not None and (stdout.strip() != marker or stderr)):
            print(stdout + stderr, file=sys.stderr)
            raise ValueError(f"Contract failed; see {report_file}")
        return stdout

    try:
        version = run(["--version"])
        parsed = re.search(r"(\d+)\.(\d+)\.(\d+)", version)
        if not parsed or tuple(map(int, parsed.groups())) < (0, 20, 29):
            raise ValueError("WioWindow qualification requires Wio 0.20.29 or newer")
        run(["project", "check", "--project", ROOT / "wio.makewio"])
        suites = SUITES if options.suite == "all" else {options.suite: SUITES[options.suite]}
        backends = ("vm", "native") if options.backend == "both" else (options.backend,)
        observed = {}
        for name, (manifest, marker, application_arguments) in suites.items():
            run(["project", "check", "--project", manifest])
            if options.check_only:
                continue
            for backend in backends:
                run(["project", "build", "--project", manifest, "--backend", backend,
                     "--config", options.config])
                payload = run(["project", "run", "--project", manifest, "--backend", backend,
                               "--config", options.config, "--no-build", "--", *application_arguments], marker)
                if name in observed and observed[name] != payload:
                    raise ValueError(f"Backend output mismatch for {name}")
                observed[name] = payload
        if options.library and not options.check_only:
            for backend in backends:
                # Preserve caches copied from another checkout or toolchain;
                # qualify library wrappers in a dedicated compiler/config path.
                library_build = ROOT / "build/qualification" / (
                    report["compilerSha256"][:12] + "-" + hashlib.sha256(
                        (str(ROOT) + str(toolchain)).encode() + (ROOT / "wio.makewio").read_bytes()
                    ).hexdigest()[:12] + "-" + backend + "-" + options.config)
                run(["project", "build", "--project", ROOT / "wio.makewio",
                     "--backend", backend, "--config", options.config,
                     "--build-dir", library_build])
        print(f"PASS ({options.backend}); evidence: {report_file}")
        return 0
    except (ValueError, OSError, subprocess.TimeoutExpired) as error:
        print(str(error), file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
