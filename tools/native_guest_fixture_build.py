#!/usr/bin/env python3
"""Explicit matched-source development fixture. No game files or packaging."""
import argparse
import pathlib
import platform
import re
import subprocess
import sys

ROOT=pathlib.Path(__file__).resolve().parents[1]
ENGINE=ROOT/"engines/openxray16"
PIN="e973013044fd9afcfa4eb214a811988d14b71a0d"
FLAGS=("--prepared-guest-actor","--prepared-guest-game-context","--prepared-guest-physics",
       "--prepared-guest-world","--prepared-guest-body","--native-guest-lifecycle-fixture","--native-guest-runtime-fixture")
DEFINES=("OXRMP_PREPARED_GUEST_ACTOR=1","OXRMP_PREPARED_GUEST_GAME_CONTEXT=1",
         "OXRMP_PREPARED_GUEST_PHYSICS=1","OXRMP_PREPARED_GUEST_WORLD=1","OXRMP_PREPARED_GUEST_BODY=1",
         "OXRMP_NATIVE_GUEST_LIFECYCLE_FIXTURE=1","OXRMP_NATIVE_GUEST_RUNTIME_FIXTURE=1")
PHYSICS_DEFINES=("OXRMP_PREPARED_GUEST_BODY=1",)
AUDITS=("check_native_guest_lifecycle_overlay.py","check_native_guest_runtime_overlay.py",
        "check_prepared_guest_game_overlay.py","check_prepared_guest_task_overlay.py",
        "check_prepared_guest_hud_overlay.py","check_prepared_guest_physics_overlay.py",
        "check_prepared_guest_world_overlay.py","check_prepared_guest_body_overlay.py")
PINNED_AUDITS=("check_prepared_guest_body_config_source.py","check_guest_story_role.py")
TARGETS=("oxrmp_check_prepared_guest_actor","oxrmp_check_prepared_guest_game",
         "oxrmp_check_prepared_guest_task_manager","oxrmp_check_prepared_guest_physics",
         "oxrmp_check_prepared_guest_world","oxrmp_check_guest_story_adopt")
PORTABLE_TARGETS=("oxrmp_prepared_guest_body_config","oxrmp_guest_story_scope")
PORTABLE_TESTS=("prepared_guest_body_config","guest_story_scope_contract")
NATIVE_OUTPUT_REQUIRED={
    "oxrmp_check_prepared_guest_world":
        "native actual prepared private actor body: host foot/orientation, real geoms, zero solver tick, exact unregister/inverse",
    "oxrmp_check_guest_story_adopt":
        "GUEST_STORY_ADOPT_OK actual pinned luabind ownership retained on denial, original adoption otherwise"
}

def matched_defines(source,target):
    # A future persistent/admission role is NOT authorized by this one-shot
    # development kit. Refuse unreviewed extra native guest compile switches.
    groups=re.findall(r"target_compile_definitions\s*\(\s*"+re.escape(target)+r"\b([^)]*)\)",source)
    return [name for group in groups for name in
            re.findall(r"\b(OXRMP_(?:PREPARED_GUEST_[A-Z_]+|NATIVE_GUEST_[A-Z_]+)=1)\b",group)]

def check_source_markers(engine):
    """Match the actual composer's all-options source, not a claimed build label."""
    cmake=(engine/"src/xrGame/CMakeLists.txt").read_text(encoding="utf-8-sig")
    missing=[d for d in DEFINES if cmake.count("target_compile_definitions(xrGame PRIVATE "+d+")")!=1]
    if missing or sorted(matched_defines(cmake,"xrGame"))!=sorted(DEFINES) or \
       matched_defines(cmake,"oxrmp_net")!=["OXRMP_NATIVE_GUEST_LIFECYCLE_FIXTURE=1"]:
        raise SystemExit("Full native guest source options required: "+", ".join(missing))
    phy=(engine/"src/xrPhysics/CMakeLists.txt").read_text(encoding="utf-8-sig")
    if phy.count("# OXRMP full matched quiescent physics fixture")!=1:
        raise SystemExit("Missing native prepared world source overlay")
    if sorted(matched_defines(phy,"xrPhysics"))!=sorted(PHYSICS_DEFINES):
        raise SystemExit("Missing matching native body macro in xrPhysics")
    story=(engine/"src/xrGame/actor_communication.cpp").read_text(encoding="utf-8-sig")
    if story.count('#include "guest_story_native.inc"')!=1:
        raise SystemExit("Missing optional guest story exclusion role source")

def fixture_source_markers(engine):
    """Ordinary wrappers must not operate on a partial or full native fixture."""
    source=(engine/"src/xrGame/CMakeLists.txt").read_text(encoding="utf-8-sig")
    return bool(matched_defines(source,"xrGame") or matched_defines(source,"oxrmp_net"))

def run(*args):
    print("+"," ".join(map(str,args)),flush=True)
    subprocess.run(list(map(str,args)),cwd=ROOT,check=True)

def require_native_output(target,output):
    # A world-only object still runs the same target: success by exit status
    # alone is insufficient to establish the actual Body fixture ran.
    if target in NATIVE_OUTPUT_REQUIRED and NATIVE_OUTPUT_REQUIRED[target] not in output:
        raise SystemExit("Missing exact native fixture receipt for "+target)

def run_native_target(build,jobs,target):
    args=["cmake","--build",str(build),"--parallel",str(jobs),"--target",target]
    if target not in NATIVE_OUTPUT_REQUIRED:
        run(*args)
        return
    print("+"," ".join(args),flush=True)
    result=subprocess.run(args,cwd=ROOT,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True,errors="replace")
    print(result.stdout,end="",flush=True)
    result.check_returncode()
    require_native_output(target,result.stdout)

def source_check():
    run(sys.executable,ROOT/"tools/patch_openxray.py","--check",*FLAGS)

def audit():
    check_source_markers(ENGINE)
    for name in AUDITS:
        run(sys.executable,ROOT/"tests"/name,"--engine",ENGINE,"--mode","fixture")
    for name in PINNED_AUDITS:
        run(sys.executable,ROOT/"tests"/name,"--engine",ENGINE)

def linux_build(jobs):
    if not sys.platform.startswith("linux") or platform.machine() not in ("x86_64","amd64"):
        raise SystemExit("The matched native CMake build helper is Linux x86_64 only")
    output=ENGINE/"bin/x86_64/Debug"
    build=ROOT/"build-native-guest-fixture"
    portable=ROOT/"build-native-guest-fixture-portable"
    if build.exists() or portable.exists() or output.exists():
        raise SystemExit("Fresh disposable checkout required (no prior build directory or native Debug output)")
    if subprocess.check_output(["git","-C",str(ROOT),"status","--porcelain","--untracked-files=no"],text=True).strip():
        raise SystemExit("Tracked OXRMP source must match the exact commit before patching")
    # No git reset, no install, and no game files. Sources remain visibly patched
    # if compilation fails; create a fresh checkout for a subsequent complete run.
    source_check()
    run("cmake","-S",ROOT,"-B",portable,"-G","Ninja","-DCMAKE_BUILD_TYPE=Debug",
        "-DOXRMP_ENET=OFF","-DOXRMP_TESTS=ON","-DOXRMP_MSBUILD_NATIVE_GUEST_FIXTURE=OFF")
    run("cmake","--build",portable,"--parallel",jobs,"--target",*PORTABLE_TARGETS)
    run("ctest","--test-dir",portable,"--output-on-failure","-R","^("+"|".join(PORTABLE_TESTS)+")$")
    run(sys.executable,ROOT/"tools/patch_openxray.py",*FLAGS)
    audit()
    run("cmake","-S",ENGINE,"-B",build,"-G","Ninja","-DCMAKE_BUILD_TYPE=Debug",
        "-DBUILD_SHARED_LIBS=ON","-DXRAY_USE_LUAJIT=ON","-DXRAY_USE_ASAN=OFF","-DXRAY_ENABLE_TRACY=OFF")
    run("cmake","--build",build,"--parallel",jobs,"--target","xr_3da")
    for t in TARGETS:
        run_native_target(build,jobs,t)
    for f in ("xr_3da","xrGame.so","xrCore.so","xrEngine.so","xrRender_GL.so","xrPhysics.so"):
        if not (output/f).is_file():
            raise SystemExit("Incomplete native matched engine: "+f)
    print("Matched Linux native engine and preparation fixture targets passed:",output)
    print("No game started, no gameplay Ready, no install/package. Retail assets/launch require separate local authorization.")

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("mode",choices=("source-check","source-audit","linux-build"))
    p.add_argument("--jobs",type=int,choices=range(1,5),default=1)
    p.add_argument("--development-only",action="store_true",help="Required for the local native build")
    a=p.parse_args()
    if a.mode=="source-check":source_check()
    elif a.mode=="source-audit":audit()
    elif not a.development_only:p.error("linux-build requires --development-only; use fresh disposable clone")
    else:linux_build(a.jobs)
if __name__=="__main__":main()
