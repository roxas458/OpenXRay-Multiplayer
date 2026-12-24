"""Compile the actual stock xrServer/CSE staged-guest owner fixture; no retail assets."""
from pathlib import Path
import argparse, json, os, shlex, shutil, subprocess, sys, tempfile
PIN="e973013044fd9afcfa4eb214a811988d14b71a0d"
def main():
    p=argparse.ArgumentParser(description=__doc__)
    for name in ("engine","build-dir","library-dir","network-build"):
        p.add_argument("--"+name,type=Path,required=True)
    p.add_argument("--dependency-dir",type=Path,action="append",default=[])
    p.add_argument("--repeat",type=int,choices=range(1,6),default=1)
    p.add_argument("--ubsan",action="store_true",help="instrument fixture and link matching sanitizer runtime")
    p.add_argument("--verbose",action="store_true")
    a=p.parse_args()
    if not sys.platform.startswith("linux"):raise SystemExit("Use the pinned Linux native build")
    root=Path(__file__).resolve().parents[1]
    eng,libs=a.engine.resolve(),a.library_dir.resolve()
    git=["git","-C",str(eng)]
    if subprocess.check_output(git+["rev-parse","HEAD"],text=True).strip()!=PIN:raise SystemExit("Incorrect engine pin")
    def stock(path):return subprocess.check_output(git+["show",PIN+":src/xrGame/"+path]).decode("utf-8-sig")
    entries=json.loads((a.build_dir/"compile_commands.json").read_text())
    e=next(x for x in entries if "xrGame.dir/" in x["command"] and "cmake_pch.hxx.cxx" not in x["file"])
    cc,*flags=shlex.split(e["command"]);flags=flags[:flags.index("-o")]
    if "-I"+str(eng/"src/xrGame") not in flags or not (libs/"xrGame.so").is_file():raise SystemExit("Mismatched native source/build")
    if "resident::stock_actor_section()" not in (eng/"src/xrServerEntities/xrServer_Object_Base.cpp").read_text():
        raise SystemExit("Use the patched native build with the closed resident constructor tag")
    sanitizer=["-fsanitize=undefined","-fno-sanitize-recover=all"] if a.ubsan else []
    if "-include" in flags:
        at=flags.index("-include");del flags[at:at+2]
    deps=[d.resolve() for d in a.dependency_dir]
    env=os.environ.copy();env["LD_LIBRARY_PATH"]=os.pathsep.join(map(str,[libs,*deps]));env["SDL_VIDEODRIVER"]="dummy"
    names=("xrGame","xrPhysics","xrUICore","xrEngine","xrAICore","xrCDB","xrNetServer","xrScriptEngine","xrAPI","xrLuabind","xrCore")
    with tempfile.TemporaryDirectory(prefix="oxr-guest-registry-") as tmp:
        d=Path(tmp);hdr=stock("xrServer.h")
        marker="class xrServer : public IPureServer\n{\nprivate:"
        if hdr.count(marker)!=1:raise SystemExit("Unexpected pinned registry context")
        hdr=hdr.replace(marker,"namespace oxrmp::native_guest { class Registry; class Fixture; }\n"+marker+
            "\n    friend class oxrmp::native_guest::Registry;\n    friend class oxrmp::native_guest::Fixture;")
        (d/"xrServer.h").write_text(hdr)
        sx=stock("StdAfx.h").split('#include "Level.h"',1);lx=stock("Level.h").split('#include "xrServer.h"',1)
        if len(sx)!=2 or len(lx)!=2:raise SystemExit("Unexpected pinned PCH")
        early=d/"early.hpp";early.write_text(sx[0]+lx[0]+'\n#include "xrServer.h"\n#include "StdAfx.h"\n')
        inc=["-I"+str(d),*["-I"+str(root/path) for path in ("adapters/openxray16","core/include","net/include")]]
        obj=d/"fixture.o";exe=d/"fixture"
        cmd=[cc,*inc,"-include",str(early),*flags,*sanitizer,"-g0","-c",str(root/"tests/native_guest_registry.cpp"),"-o",str(obj)]
        if a.verbose:subprocess.run(cmd,cwd=e["directory"],env=env,check=True)
        else:
            with tempfile.TemporaryFile() as logs:
                r=subprocess.run(cmd,cwd=e["directory"],env=env,stdout=logs,stderr=subprocess.STDOUT)
                if r.returncode:
                    logs.seek(0);shutil.copyfileobj(logs,sys.stderr.buffer);r.check_returncode()
        net=a.network_build.resolve()
        static=[str(net/path) for path in ("liboxrmp_net.a","liboxrmp_core.a","third_party/enet/libenet.a")]
        subprocess.run([cc,*sanitizer,str(obj),*static,"-Wl,--no-as-needed","-Wl,-rpath,"+str(libs),
                        *["-Wl,-rpath-link,"+str(x) for x in deps],*[str(libs/(name+".so")) for name in names],"-o",str(exe)],env=env,check=True)
        for _ in range(a.repeat):subprocess.run([str(exe)],cwd=tmp,env=env,check=True,timeout=30)
if __name__=="__main__":main()
