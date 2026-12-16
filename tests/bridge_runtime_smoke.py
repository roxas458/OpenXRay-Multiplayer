"""Exercise the actual game bridge in two independent processes."""
import os
import pathlib
import socket
import subprocess
import sys
import time

def main():
    exe = str(pathlib.Path(sys.argv[1]).resolve())
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as sock:
        sock.bind(("127.0.0.1", 0))
        port = str(sock.getsockname()[1])
    children = []
    try:
        for role in ("host", "client"):
            env = dict(os.environ, OXRMP_MODE=role, OXRMP_GAME="cop",
                       OXRMP_ADDRESS="127.0.0.1", OXRMP_MANIFEST="bridge-smoke",
                       OXRMP_PORT=port)
            children.append(subprocess.Popen([exe, role], env=env, stdout=subprocess.PIPE,
                                             stderr=subprocess.STDOUT, text=True))
            time.sleep(0.1)
        logs = [proc.communicate(timeout=13)[0] for proc in reversed(children)]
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
