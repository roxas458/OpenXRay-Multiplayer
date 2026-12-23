"""Reproduce the detached Linux xrGame CSE factory + graph/save/flags test.
The runtime source pin, native headers/PCH and linked libraries must match."""
import argparse
import json
import os
from pathlib import Path
import shlex
import shutil
import subprocess
import sys
import tempfile

PIN = "e973013044fd9afcfa4eb214a811988d14b71a0d"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for key in ("engine", "build-dir", "library-dir"):
        parser.add_argument("--" + key, required=True, type=Path)
    parser.add_argument("--dependency-dir", type=Path, action="append", default=[])
    parser.add_argument("--verbose", action="store_true", help="print normal native compiler output as well as errors")
    parser.add_argument("--factory", action="store_true", help="run the strictly isolated xrServer lifecycle laboratory")
    parser.add_argument("--network-build", type=Path, help="OXRMP_ENET=ON standalone build containing oxrmp_net and its dependencies")
    args = parser.parse_args()
    if args.factory and not args.network_build:
        parser.error("--factory also requires --network-build")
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
        out, exe = Path(tmp), Path(tmp)/"test"
        inc = ["-I"+str(root/p) for p in ("adapters/openxray16", "core/include", "net/include")]
        sources = [root/"tests/native_companion_actor.cpp"]
        static = []
        if args.factory:
            # No production source edits or globally registered game class.
            sys.path.insert(0,str(root/"tools"))
            sys.dont_write_bytecode=True
            from companion_factory_sources import stage
            stage(engine,out)
            if "-include" in flags:
                at=flags.index("-include")
                del flags[at:at+2]
            flags=["-include",str(out/"early_companion.hpp"),*flags]
            inc = ["-I"+str(out), "-DOXRMP_COMPANION_FACTORY_LAB=1", *inc]
            sources = [out/"object_factory.cpp", out/"object_factory_register.cpp", root/"tests/native_companion_factory.cpp"]
            net = args.network_build.resolve()
            static = [str(net/"liboxrmp_net.a"), str(net/"liboxrmp_core.a"), str(net/"third_party/enet/libenet.a")]
            if not all(Path(a).is_file() for a in static):
                raise SystemExit("Build OXRMP_ENET=ON static oxrmp_net and ENet first.")
        objects = []
        for n,source in enumerate(sources):
            obj = out/f"test{n}.o"
            command = [cc, *inc, *flags, "-g0", "-c", str(source), "-o", str(obj)]
            if args.verbose:
                subprocess.run(command, cwd=entry["directory"], env=env, check=True)
            else:
                # The stock PCH-free sources emit many baseline warnings; don't
                # change compiler flags or discard any diagnostics on failure.
                with tempfile.TemporaryFile() as logs:
                    proc = subprocess.run(command, cwd=entry["directory"], env=env,
                                          stdout=logs, stderr=subprocess.STDOUT)
                    if proc.returncode:
                        logs.seek(0)
                        shutil.copyfileobj(logs,sys.stderr.buffer)
                        proc.check_returncode()
            objects.append(str(obj))
        subprocess.run([cc, *objects, *static, "-Wl,--no-as-needed", "-Wl,-rpath,"+str(libs),
                        *["-Wl,-rpath-link,"+str(p) for p in deps], *[str(libs/(name+".so")) for name in names],
                        "-o", str(exe)], env=env, check=True)
        subprocess.run([str(exe)], cwd=tmp, env=env, check=True, timeout=30)


if __name__ == "__main__":
    main()
