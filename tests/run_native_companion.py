"""Reproduce the detached Linux xrGame CSE factory + graph/save/flags test.
The runtime source pin, native headers/PCH and linked libraries must match."""
import argparse
import json
import os
from pathlib import Path
import shlex
import subprocess
import sys
import tempfile

PIN = "e973013044fd9afcfa4eb214a811988d14b71a0d"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for key in ("engine", "build-dir", "library-dir"):
        parser.add_argument("--" + key, required=True, type=Path)
    parser.add_argument("--dependency-dir", type=Path, action="append", default=[])
    args = parser.parse_args()
    if not sys.platform.startswith("linux"):
        raise SystemExit("Use the configured Linux native engine build.")
    root = Path(__file__).resolve().parents[1]
    engine, libs = args.engine.resolve(), args.library_dir.resolve()
    sha = subprocess.check_output(["git", "-C", str(engine), "rev-parse", "HEAD"], text=True).strip()
    if sha != PIN:
        raise SystemExit("Unexpected OpenXRay source revision.")
    commands = json.loads((args.build_dir / "compile_commands.json").read_text())
    entry = next((e for e in commands if "xrGame.dir/" in e["command"] and "cmake_pch.hxx.cxx" not in e["file"]), None)
    if entry is None:
        raise SystemExit("Build xrGame with CMAKE_EXPORT_COMPILE_COMMANDS=ON first.")
    flags = shlex.split(entry["command"])
    if "-I"+str(engine/"src/xrGame") not in flags or not (libs/"xrGame.so").is_file():
        raise SystemExit("Native compile database/source/library mismatch.")
    cc, flags = flags[0], flags[1:flags.index("-o")]
    deps = [p.resolve() for p in args.dependency_dir]
    env = os.environ.copy()
    env["LD_LIBRARY_PATH"] = os.pathsep.join(map(str, [libs, *deps]+([env["LD_LIBRARY_PATH"]] if env.get("LD_LIBRARY_PATH") else [])))
    env["SDL_VIDEODRIVER"] = "dummy"
    names = ("xrGame", "xrPhysics", "xrUICore", "xrEngine", "xrAICore", "xrCDB", "xrNetServer", "xrScriptEngine", "xrAPI", "xrLuabind", "xrCore")
    with tempfile.TemporaryDirectory(prefix="oxrmp-cse-fixture-") as tmp:
        obj, exe = Path(tmp)/"test.o", Path(tmp)/"test"
        inc = ["-I"+str(root/p) for p in ("adapters/openxray16", "core/include", "net/include")]
        subprocess.run([cc, *inc, *flags, "-g0", "-c", str(root/"tests/native_companion_actor.cpp"), "-o", str(obj)],
                       cwd=entry["directory"], env=env, check=True)
        subprocess.run([cc, str(obj), "-Wl,--no-as-needed", "-Wl,-rpath,"+str(libs),
                        *["-Wl,-rpath-link,"+str(p) for p in deps], *[str(libs/(name+".so")) for name in names],
                        "-o", str(exe)], env=env, check=True)
        subprocess.run([str(exe)], cwd=tmp, env=env, check=True, timeout=30)


if __name__ == "__main__":
    main()
