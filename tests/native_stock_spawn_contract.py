"""Run pinned xrServer attach/export bodies against explicit test doubles, no game data.
Usage: python3 tests/native_stock_spawn_contract.py /path/to/clean/or/patched/pinned/engine
"""
from pathlib import Path
import argparse
import os
import subprocess
import tempfile

PIN = "e973013044fd9afcfa4eb214a811988d14b71a0d"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("engine", type=Path)
    parser.add_argument("--compiler", default=os.environ.get("CXX", "c++"))
    args = parser.parse_args()
    engine = args.engine.resolve()
    sha = subprocess.check_output(["git", "-C", str(engine), "rev-parse", "HEAD"], text=True).strip()
    if sha != PIN:
        raise SystemExit("Expected the pinned OpenXRay source.")
    # Read the object from git rather than executing an arbitrary working-tree change.
    src = subprocess.check_output(["git", "-C", str(engine), "show",
                                   "HEAD:src/xrGame/xrServer_CL_connect.cpp"]).decode("utf-8-sig")
    a = src.index("void xrServer::Perform_connect_spawn(")
    b = src.index("void xrServer::SendConfigFinished(", a)
    c = src.index("void xrServer::SendConnectionData(", b)
    d = src.index("void xrServer::OnCL_Connected(", c)
    fixture = Path(__file__).with_name("native_stock_spawn_contract.inc").read_text(encoding="utf-8")
    assert fixture.count("/* GENERATED_STOCK_METHODS */") == 1
    with tempfile.TemporaryDirectory(prefix="oxrmp-stock-connect-") as tmp:
        cpp = Path(tmp) / "fixture.cpp"
        exe = Path(tmp) / ("fixture.exe" if os.name == "nt" else "fixture")
        cpp.write_text(fixture.replace("/* GENERATED_STOCK_METHODS */", src[a:b] + src[c:d]), encoding="utf-8")
        subprocess.run([args.compiler, "-std=c++17", "-Wall", "-Wextra", "-Werror", str(cpp), "-o", str(exe)], check=True)
        subprocess.run([str(exe)], check=True)


if __name__ == "__main__":
    main()
