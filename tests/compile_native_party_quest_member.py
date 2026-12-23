"""Compile the read-only member and item validator against the pinned native xrGame type system.
Usage: python3 tests/compile_native_party_quest_member.py --engine ... --build-dir ...
Requires a merged checkout including the companion identity predicate. Linux compile-only.
"""
import argparse
import json
from pathlib import Path
import shlex
import subprocess
import tempfile


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--engine", type=Path, required=True)
    parser.add_argument("--build-dir", type=Path, required=True)
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[1]
    engine = args.engine.resolve()
    sha = subprocess.check_output(["git", "-C", str(engine), "rev-parse", "HEAD"], text=True).strip()
    if sha != "e973013044fd9afcfa4eb214a811988d14b71a0d":
        raise SystemExit("Unexpected native engine revision")
    commands = json.loads((args.build_dir / "compile_commands.json").read_text())
    entry = next(e for e in commands if "xrGame.dir/" in e["command"] and "cmake_pch.hxx.cxx" not in e["file"])
    flags = shlex.split(entry["command"])
    if "-I"+str(engine/"src/xrGame") not in flags:
        raise SystemExit("Compilation database does not belong to this OpenXRay checkout")
    with tempfile.TemporaryDirectory(prefix="quest-member-stock-") as cwd:
        source = Path(cwd)/"validator.cpp"
        source.write_text('#include "StdAfx.h"\n#include "party_quest_member_native.hpp"\n'
                          'auto* member_observation = &oxrmp::party_quest_native::observe;\n')
        subprocess.run([flags[0], *["-I"+str(root/p) for p in ("adapters/openxray16", "core/include", "net/include")],
                        *flags[1:flags.index("-o")], "-g0", "-c", str(source), "-o", str(Path(cwd)/"validator.o")],
                       cwd=entry["directory"], check=True)


if __name__ == "__main__":
    main()
