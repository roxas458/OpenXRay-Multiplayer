"""Compile unmodified client startup methods from the pinned CoP engine with observable doubles."""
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
    parser.add_argument("--ubsan", action="store_true")
    args = parser.parse_args()
    engine = args.engine.resolve()
    git = ["git", "-C", str(engine)]
    if subprocess.check_output(git + ["rev-parse", "HEAD"], text=True).strip() != PIN:
        raise SystemExit("Incorrect OpenXRay source revision.")

    def stock(path):
        return subprocess.check_output(git + ["show", PIN + ":src/" + path]).decode("utf-8-sig")

    def between(s, a, b):
        i = s.index(a)
        return s[i:s.index(b, i + len(a))]

    start = stock("xrGame/Level_start.cpp")
    client = stock("xrGame/Level_network_start_client.cpp")
    sp = stock("xrGame/game_cl_single.cpp")
    bodies = between(start, "bool CLevel::net_start1()", "bool CLevel::net_start3()")
    bodies += between(client, "bool CLevel::net_start_client2()", "void rescan_mp_archives()")
    bodies += between(client, "bool CLevel::net_start_client3()", "bool CLevel::net_start_client4()")
    bodies += between(sp, "void game_cl_Single::SetGameTimeFactor(", "ALife::_TIME_ID game_cl_Single::GetEnvironmentGameTime()")
    fixture = Path(__file__).with_suffix(".inc").read_text(encoding="utf-8")
    if fixture.count("/* STOCK_STARTUP */") != 1:
        raise RuntimeError("Missing or repeated fixture splice")
    with tempfile.TemporaryDirectory(prefix="oxrmp-stock-client-entry-") as tmp:
        cpp = Path(tmp)/"test.cpp"
        exe = Path(tmp)/("test.exe" if os.name == "nt" else "test")
        cpp.write_text(fixture.replace("/* STOCK_STARTUP */", bodies), encoding="utf-8")
        flags = ["-std=c++20", "-fsanitize=undefined", "-fno-sanitize-recover=all"] if args.ubsan else ["-std=c++17", "-O2"]
        subprocess.run([args.compiler, *flags, "-Wall", "-Wextra", "-Wpedantic", "-Werror", str(cpp), "-o", str(exe)], check=True)
        subprocess.run([str(exe)], check=True)


if __name__ == "__main__":
    main()
