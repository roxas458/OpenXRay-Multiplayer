"""Verify the settled-pose override with real pinned OpenXRay GL CKinematics.

Linux after building xrRender_GL/xrGame, CMAKE_EXPORT_COMPILE_COMMANDS=ON.
No retail assets, GPU, physics step, or stock game object are created.
"""
import argparse
import json
import os
from pathlib import Path
import shlex
import subprocess
import sys
import tempfile

PIN="e973013044fd9afcfa4eb214a811988d14b71a0d"

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--engine",type=Path,required=True)
    parser.add_argument("--build-dir",type=Path,required=True)
    parser.add_argument("--library-dir",type=Path,required=True)
    parser.add_argument("--dependency-dir",type=Path,action="append",default=[])
    args=parser.parse_args()
    if not sys.platform.startswith("linux"):
        raise SystemExit("Use the pinned Linux GL renderer fixture; this is not a Windows playtest.")
    root=Path(__file__).resolve().parents[1]
    engine,libs=args.engine.resolve(),args.library_dir.resolve()
    sha=subprocess.check_output(["git","-C",str(engine),"rev-parse","HEAD"],text=True).strip()
    if sha!=PIN:raise SystemExit("Unexpected pinned engine revision.")
    db=json.loads((args.build_dir/"compile_commands.json").read_text())
    entry=next((x for x in db if "xrRender_GL.dir/" in x["command"] and "cmake_pch.hxx.cxx" not in x["file"]),None)
    if entry is None:raise SystemExit("Configure native xrRender_GL with compile commands first.")
    flags=shlex.split(entry["command"])
    if "-I"+str(engine/"src/Layers/xrRenderPC_GL") not in flags or "-DRENDER_NAMESPACE=render_gl" not in flags:
        raise SystemExit("Compile database doesn't match the supplied GL renderer checkout.")
    compiler=flags[0];flags=flags[1:flags.index("-o")]
    if "-include" in flags:
        i=flags.index("-include");del flags[i:i+2]
    modules=("xrRender_GL","xrGame","xrPhysics","xrUICore","xrEngine","xrAICore","xrCDB","xrNetServer","xrScriptEngine","xrAPI","xrLuabind","xrCore")
    if any(not (libs/(x+".so")).is_file() for x in modules):raise SystemExit("Build native GL renderer and xrGame first.")
    dep=[p.resolve() for p in args.dependency_dir];env=os.environ.copy()
    inherited=env.get("LD_LIBRARY_PATH")
    env["LD_LIBRARY_PATH"]=os.pathsep.join(map(str,[libs,*dep]))+(os.pathsep+inherited if inherited else "")
    env["SDL_VIDEODRIVER"]="dummy"
    with tempfile.TemporaryDirectory(prefix="oxrmp-native-corpse-rig-") as tmp:
        obj,exe=Path(tmp)/"test.o",Path(tmp)/"test"
        subprocess.run([compiler,"-I"+str(root/"core/include"),"-I"+str(root/"adapters/openxray16"),*flags,"-g0","-c",
                        str(root/"tests/native_corpse_rig.cpp"),"-o",str(obj)],cwd=entry["directory"],check=True,env=env)
        subprocess.run([compiler,str(obj),"-Wl,--no-as-needed","-L"+str(libs),"-Wl,-rpath,"+str(libs),
                        *["-Wl,-rpath-link,"+str(p) for p in dep],*["-l:"+x+".so" for x in modules],"-ldl","-o",str(exe)],
                       check=True,env=env)
        subprocess.run([str(exe)],cwd=tmp,check=True,env=env)

if __name__=="__main__":main()
