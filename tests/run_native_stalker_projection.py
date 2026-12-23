"""Build and run the real xrGame CSE projection fixture on a pinned Linux Debug engine.

Example (after building xrGame with CMAKE_EXPORT_COMPILE_COMMANDS=ON):
 python3 tests/run_native_stalker_projection.py --build-dir /path/to/engine-build \
   --engine engines/openxray16 --library-dir engines/openxray16/bin/x86_64/Debug
Optional --dependency-dir /path/to/nonstandard/system-libs may be repeated.
Add --net-build-dir /path/to/oxrmp-build (OXRMP_ENET=ON, oxrmp_net built)
to run the native host and observing guest as separate UDP loopback processes.
"""
import argparse
from check_native_stalker_update_layout import check as verify_update_layout
import json
import os
from pathlib import Path
import shlex
import subprocess
import socket
import sys
import time
import tempfile

PIN = "e973013044fd9afcfa4eb214a811988d14b71a0d"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--engine", type=Path, required=True)
    parser.add_argument("--build-dir", type=Path, required=True)
    parser.add_argument("--library-dir", type=Path, required=True)
    parser.add_argument("--dependency-dir", type=Path, action="append", default=[])
    parser.add_argument("--net-build-dir", type=Path,
                        help="Also run the two-process native NPC fixture; point at matching OXRMP_ENET=ON build")
    args = parser.parse_args()
    if not sys.platform.startswith("linux"):
        raise SystemExit("This fixture uses the Linux engine build, not a Windows playtest.")
    root = Path(__file__).resolve().parents[1]
    engine, libs = args.engine.resolve(), args.library_dir.resolve()
    sha = subprocess.check_output(["git", "-C", str(engine), "rev-parse", "HEAD"], text=True).strip()
    if sha != PIN:
        raise SystemExit("Unexpected engine revision.")
    verify_update_layout(engine)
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
    with tempfile.TemporaryDirectory(prefix="oxrmp-native-stalker-") as tmp:
        def build(name, archives=()):
            obj, exe = Path(tmp)/(name+".o"), Path(tmp)/name
            subprocess.run([compiler, "-I"+str(root/"adapters/openxray16"), "-I"+str(root/"core/include"),
                            "-I"+str(root/"net/include"), *flags, "-g0",
                            "-c", str(root/("tests/"+name+".cpp")), "-o", str(obj)],
                           cwd=entry["directory"], check=True, env=env)
            subprocess.run([compiler, str(obj), *map(str, archives), "-Wl,--no-as-needed",
                            "-L"+str(libs), "-Wl,-rpath,"+str(libs), *["-Wl,-rpath-link,"+str(p) for p in dep_paths],
                            *["-l:"+o+".so" for o in objects], "-o", str(exe)], check=True, env=env)
            return str(exe)
        subprocess.run([build("native_stalker_projection")], cwd=tmp, check=True, env=env)
        if args.net_build_dir:
            net=args.net_build_dir.resolve()
            exe=build("native_stalker_enet", (net/"liboxrmp_net.a", net/"liboxrmp_core.a", net/"third_party/enet/libenet.a"))
            with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as probe:
                probe.bind(("127.0.0.1",0)); port=str(probe.getsockname()[1])
            with subprocess.Popen([exe,"host",port], cwd=tmp, env=env) as host:
                try:
                    deadline = time.monotonic() + 6
                    while not (Path(tmp)/"listening").exists():
                        if host.poll() is not None or time.monotonic()>deadline:
                            raise RuntimeError("native ENet host did not listen")
                        time.sleep(.01)
                    subprocess.run([exe,"guest",port], cwd=tmp, env=env, check=True, timeout=30)
                    if host.wait(timeout=10):
                        raise RuntimeError("native ENet host failed")
                finally:
                    if host.poll() is None: host.kill()



if __name__ == "__main__":
    main()
