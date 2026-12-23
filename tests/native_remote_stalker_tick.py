"""Compile the exact guarded stock planner/AI blocks, exercise both branches, and prove render/lifecycle source is unchanged."""
import argparse
import json
import shlex
from pathlib import Path
import subprocess
import sys
import tempfile

ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/"tools"))
from patch_remote_stalker_tick import patch_stalker
PIN="e973013044fd9afcfa4eb214a811988d14b71a0d"
def between(s,left,right):
    a=s.index(left);return s[a:s.index(right,a)]
def main():
    parser=argparse.ArgumentParser(description=__doc__);parser.add_argument("engine",type=Path)
    parser.add_argument("--build-dir",type=Path,help="Also compile the entire patched ai_stalker.cpp with its pinned Linux xrGame flags")
    args=parser.parse_args()
    stock=subprocess.check_output(["git","-C",str(args.engine),"show",PIN+":src/xrGame/ai/stalker/ai_stalker.cpp"])
    source=patch_stalker(stock).decode("utf-8-sig");src=stock.decode("utf-8-sig")
    before=between(src,"void CAI_Stalker::UpdateCL()","void CAI_Stalker::PHHit")
    frame=between(source,"void CAI_Stalker::UpdateCL()","void CAI_Stalker::PHHit")
    # All normal sound/movement/render/sight/steps and the inherited client interpolation survive byte-for-byte.
    for marker in ("        if ((movement().speed", '    START_PROFILE("stalker/client_update/inherited")'):
        assert before[before.index(marker):]==frame[frame.index(marker):]
    scheduled=source[source.index("void CAI_Stalker::shedule_Update(u32 DT)"):]
    orig=src[src.index("void CAI_Stalker::shedule_Update(u32 DT)"):]
    inherited='    START_PROFILE("stalker/schedule_update/inherited")'
    assert orig[orig.index(inherited):]==scheduled[scheduled.index(inherited):]
    q1="    // Queue shrink";q2="    if (g_Alive())"
    assert between(orig,q1,q2)==between(scheduled,q1,q2)
    ui=between(frame,"    const bool oxrmp_replica","        if ((movement().speed")+"    }"
    sh=between(scheduled,"    const bool oxrmp_replica", "    //\tif (Position")
    ai=between(scheduled[scheduled.index(q1):], "    if (g_Alive())", inherited)
    fixture=Path(__file__).with_suffix(".inc").read_text().replace("/* EXACT STOCK FRAME BLOCK */",ui)
    fixture=fixture.replace("/* EXACT STOCK SCHEDULE BLOCKS */",sh+"\n"+ai)
    with tempfile.TemporaryDirectory(prefix="oxrmp-native-stalker-tick-") as tmp:
        cpp=Path(tmp)/"test.cpp";exe=Path(tmp)/"test";cpp.write_text(fixture)
        subprocess.run(["c++","-std=c++17","-Wall","-Wextra","-Wpedantic","-Werror",str(cpp),"-o",str(exe)],check=True)
        subprocess.run([str(exe)],check=True)
        scope=(ROOT/"adapters/openxray16/remote_stalker_tick.hpp").read_text()
        scope=scope[scope.index("namespace oxrmp::remote_tick"):]
        roles=(ROOT/"tests/native_remote_stalker_scope.inc").read_text().replace("/* EXACT NATIVE SCOPE */",scope)
        cpp.write_text(roles)
        subprocess.run(["c++","-std=c++17","-pthread","-Wall","-Wextra","-Wpedantic","-Werror",str(cpp),"-o",str(exe)],check=True)
        subprocess.run([str(exe)],check=True)
        if args.build_dir:
            e=args.engine.resolve()
            if subprocess.check_output(["git","-C",str(e),"rev-parse","HEAD"],text=True).strip()!=PIN:raise RuntimeError("wrong engine")
            database=json.loads((args.build_dir/"compile_commands.json").read_text())
            entry=next(x for x in database if "xrGame.dir/" in x["command"] and "cmake_pch.hxx.cxx" not in x["file"])
            flags=shlex.split(entry["command"]);flags=flags[:flags.index("-o")]
            if "-I"+str(e/"src/xrGame") not in flags:raise RuntimeError("compile database is for another source tree")
            unit=Path(tmp)/"ai_stalker.cpp";unit.write_text(source)
            subprocess.run([flags[0],"-I"+str(ROOT/"adapters/openxray16"),"-I"+str(ROOT/"core/include"),
                "-I"+str(ROOT/"net/include"),"-iquote",str(e/"src/xrGame/ai/stalker"),*flags[1:],"-g0",
                "-c",str(unit),"-o",str(Path(tmp)/"ai_stalker.o")],cwd=entry["directory"],check=True)
            print("PINNED_REMOTE_STALKER_TU_COMPILED")
if __name__=="__main__":main()
