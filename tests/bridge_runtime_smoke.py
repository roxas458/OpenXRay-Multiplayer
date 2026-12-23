"""Exercise the actual game bridge in three independent processes."""
import os
import pathlib
import socket
import subprocess
import sys
import tempfile
import time

def main():
    exe = str(pathlib.Path(sys.argv[1]).resolve())
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as sock:
        sock.bind(("127.0.0.1", 0))
        port = str(sock.getsockname()[1])
    with tempfile.TemporaryDirectory(prefix="oxrmp-bridge-") as sync:
        run(exe, port, sync, len(sys.argv)>2 and sys.argv[2]=="--late-quest")

def run(exe, port, sync, late_quest=False):
    children = []
    try:
        for role in (("host", "guest1", "guest2", "late") if late_quest else ("host", "guest1", "guest2")):
            env = dict(os.environ, OXRMP_MODE="host" if role == "host" else "client", OXRMP_GAME="cop",
                       OXRMP_ADDRESS="127.0.0.1", OXRMP_MANIFEST="bridge-smoke",
                       OXRMP_PORT=port)
            if late_quest:
                env["OXRMP_QUEST_TEST_LATE"] = "1"
            children.append(subprocess.Popen([exe, role, sync], env=env, stdout=subprocess.PIPE,
                                             stderr=subprocess.STDOUT, text=True))
            time.sleep(0.1)
        logs = [proc.communicate(timeout=22)[0] for proc in reversed(children)]
        for log in logs:
            print(log)
        if any(proc.returncode for proc in children) or any("BRIDGE_RUNTIME_OK" not in log for log in logs):
            raise SystemExit(1)
    finally:
        for proc in children:
            if proc.poll() is None:
                proc.kill()
                proc.communicate()

if __name__ == "__main__":
    main()
