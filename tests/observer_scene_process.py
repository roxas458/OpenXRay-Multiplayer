"""A host and two private pending observer OS processes, over real loopback ENet."""
import pathlib
import socket
import subprocess
import sys
import tempfile
import time

with socket.socket(socket.AF_INET,socket.SOCK_DGRAM) as sock:
    sock.bind(("127.0.0.1",0))
    port=str(sock.getsockname()[1])

children=[]
try:
    with tempfile.TemporaryDirectory(prefix="oxrmp-observer-scene-") as work:
        for role in range(3):
            if role==1:
                until=time.monotonic()+3
                while not (pathlib.Path(work)/"listening").exists() and time.monotonic()<until:
                    time.sleep(.005)
            children.append(subprocess.Popen([sys.argv[1],str(role),port,work],
                stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True))
        for role, child in enumerate(children):
            out,_=child.communicate(timeout=14)
            print(out,end="")
            if child.returncode!=0 or f"OBSERVER_SCENE_PROCESS_OK {role}" not in out:
                raise RuntimeError(f"observer scene process {role}: {child.returncode}")
finally:
    for child in children:
        if child.poll() is None:
            child.kill()
            child.communicate()
