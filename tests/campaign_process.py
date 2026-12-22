"""Four actual ENet processes; no engine assets or external network needed."""
import os
import pathlib
import socket
import subprocess
import sys
import tempfile
import time

def main():
    label = sys.argv[2] if len(sys.argv)>2 else "campaign"
    binary = str(pathlib.Path(sys.argv[1]).resolve())
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as sock:
        sock.bind(("127.0.0.1", 0))
        port = str(sock.getsockname()[1])
    with tempfile.TemporaryDirectory(prefix="oxrmp-campaign-") as directory:
        children = {}
        try:
            for role in ("host", "first", "second", "late"):
                children[role] = subprocess.Popen([binary, role, port, directory],
                    stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
            until = time.monotonic() + 24
            while any(p.poll() is None for p in children.values()):
                if any(p.poll() not in (0, None) for p in children.values()) or time.monotonic() > until:
                    break
                time.sleep(.025)
            ok = True
            for role, p in children.items():
                if p.poll() is None:
                    p.kill()
                output = p.communicate()[0]
                print(role, p.returncode, output)
                ok = ok and p.returncode == 0 and label + " OK: " + role in output
            if not ok:
                print("Reached phases:", sorted(os.listdir(directory)))
                raise SystemExit(1)
        finally:
            for p in children.values():
                if p.poll() is None:
                    p.kill()
                    p.communicate()

if __name__ == "__main__":
    main()
