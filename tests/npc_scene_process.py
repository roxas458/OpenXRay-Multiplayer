"""Three OS processes: one loopback host, a camera observer, and legacy preflight."""
import socket
import subprocess
import sys
import time

with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as sock:
    sock.bind(("127.0.0.1", 0))
    port = str(sock.getsockname()[1])

children = []
try:
    host = subprocess.Popen([sys.argv[1], "host", port], stdout=subprocess.PIPE,
                            stderr=subprocess.STDOUT, text=True)
    children.append(host)
    time.sleep(.15)
    for role in ("scene", "legacy"):
        child = subprocess.Popen([sys.argv[1], role, port], stdout=subprocess.PIPE,
                                 stderr=subprocess.STDOUT, text=True)
        children.append(child)
    markers=["HOST_CLEAN", "SCENE_FRAME_AND_WITHDRAWAL", "LEGACY_OBSERVATION_ONLY"]
    if len(sys.argv)==3: # optional executable from the preceding NPS2 revision
        child=subprocess.Popen([sys.argv[2], "scene", port], stdout=subprocess.PIPE,
                               stderr=subprocess.STDOUT, text=True)
        children.append(child);markers.append("SCENE_FRAME_AND_WITHDRAWAL")
    for child, marker in zip(children,markers):
        out, _ = child.communicate(timeout=14)
        print(out, end="")
        if child.returncode != 0 or marker not in out:
            raise RuntimeError(f"{marker}: process exit {child.returncode}")
finally:
    for child in children:
        if child.poll() is None:
            child.kill()
            child.communicate()
