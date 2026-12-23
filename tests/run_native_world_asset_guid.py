"""Check the cold asset preflight against the real stock VFS and spawn/graph readers on Linux.

Example (after building xrGame with CMAKE_EXPORT_COMPILE_COMMANDS=ON):
 python3 tests/run_native_world_asset_guid.py --build-dir /path/to/engine-build \
   --engine engines/openxray16 --library-dir engines/openxray16/bin/x86_64/Debug
Optional --dependency-dir /path/to/nonstandard/system-libs may be repeated.
"""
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
    parser.add_argument("--engine", type=Path, required=True)
    parser.add_argument("--build-dir", type=Path, required=True)
    parser.add_argument("--library-dir", type=Path, required=True)
    parser.add_argument("--dependency-dir", type=Path, action="append", default=[])
    mode=parser.add_mutually_exclusive_group()
    mode.add_argument("--require-base", action="store_true", help="Require a stock xrCore without the optional export")
    mode.add_argument("--require-packed", action="store_true", help="Require a rebuilt xrCore exporting the optional bounded codec")
    args = parser.parse_args()
    if not sys.platform.startswith("linux"):
        raise SystemExit("This fixture uses the Linux engine build, not a Windows playtest.")
    root = Path(__file__).resolve().parents[1]
    engine, libs = args.engine.resolve(), args.library_dir.resolve()
    sha = subprocess.check_output(["git", "-C", str(engine), "rev-parse", "HEAD"], text=True).strip()
    if sha != PIN:
        raise SystemExit("Unexpected engine revision.")
    commands = json.loads((args.build_dir / "compile_commands.json").read_text())
    entry = next((e for e in commands if "xrGame.dir/" in e["command"] and "cmake_pch.hxx.cxx" not in e["file"]), None)
    if entry is None:
        raise SystemExit("Configure the full native xrGame build with CMAKE_EXPORT_COMPILE_COMMANDS=ON.")
    flags = shlex.split(entry["command"])
    if "-I"+str(engine/"src/xrGame") not in flags:
        raise SystemExit("Compile database does not belong to this engine checkout.")
    compiler = flags[0]
    flags = flags[1:flags.index("-o")]
    if not (libs / "xrGame.so").is_file():
        raise SystemExit("Build xrGame first; this checks its real stock methods.")
    dep_paths = [p.resolve() for p in args.dependency_dir]
    env = os.environ.copy()
    inherited = env.get("LD_LIBRARY_PATH")
    env["LD_LIBRARY_PATH"] = os.pathsep.join(map(str, [libs, *dep_paths])) + (os.pathsep + inherited if inherited else "")
    env["SDL_VIDEODRIVER"] = "dummy"
    objects = ["xrGame", "xrPhysics", "xrUICore", "xrEngine", "xrAICore", "xrCDB", "xrNetServer",
               "xrScriptEngine", "xrAPI", "xrLuabind", "xrCore"]
    with tempfile.TemporaryDirectory(prefix="oxrmp-native-guid-") as tmp:
        obj, exe = Path(tmp)/"test.o", Path(tmp)/"test"
        subprocess.run([compiler, "-I"+str(root/"adapters/openxray16"), "-I"+str(root/"core/include"), *flags, "-g0",
                        "-c", str(root/"tests/native_world_asset_guid.cpp"), "-o", str(obj)],
                       cwd=entry["directory"], check=True, env=env)
        subprocess.run([compiler, str(obj), "-Wl,--no-as-needed", "-L"+str(libs), "-Wl,-rpath,"+str(libs),
                        *["-Wl,-rpath-link,"+str(p) for p in dep_paths], *["-l:"+o+".so" for o in objects],
                        "-ldl", "-o", str(exe)], check=True, env=env)
        subprocess.run([str(exe)]+(["--with-packed"] if args.require_packed else ["--without-packed"] if args.require_base else []), cwd=tmp, check=True, env=env)


if __name__ == "__main__":
    main()
