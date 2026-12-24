"""Four separate loopback processes: host, early, late, and legacy observer."""
import socket, subprocess, sys, time
with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as sock:
    sock.bind(("127.0.0.1", 0)); port = str(sock.getsockname()[1])
children = []
try:
    def start(role):
        child = subprocess.Popen([sys.argv[1], role, port], stdout=subprocess.PIPE,
                                 stderr=subprocess.STDOUT, text=True)
        children.append(child); return child
    host = start("host"); time.sleep(.15)
    early = start("early"); legacy = start("legacy"); time.sleep(2.0)
    late = start("late")
    for child, marker in ((host,"HOST_CLEAN"),(early,"EARLY_CHAIN_AND_WITHDRAWAL"),(late,"LATE_CURRENT_CHAIN"),(legacy,"LEGACY_NO_JOURNAL")):
        out, _ = child.communicate(timeout=10); print(out,end="")
        if child.returncode != 0 or marker not in out:
            raise RuntimeError(f"{marker}: process exit {child.returncode}")
finally:
    for child in children:
        if child.poll() is None: child.kill(); child.communicate()
