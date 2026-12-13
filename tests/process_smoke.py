"""Run two independent executable processes; no game data required."""
import pathlib
import socket
import subprocess
import sys
import time

def main():
    exe=str(pathlib.Path(sys.argv[1]).resolve())
    with socket.socket(socket.AF_INET,socket.SOCK_DGRAM) as sock:
        sock.bind(("127.0.0.1",0))
        port=str(sock.getsockname()[1])
    host=subprocess.Popen([exe,"host",port],stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True)
    client=None
    try:
        # Host initialization is fast; ENet retransmits while the peer starts.
        time.sleep(0.25)
        client=subprocess.Popen([exe,"client",port],stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True)
        client_log=client.communicate(timeout=13)[0]
        host_log=host.communicate(timeout=13)[0]
        print("HOST:",host_log,"CLIENT:",client_log,sep="\n")
        if host.returncode or client.returncode or any("REMOTE_POSE_OK" not in s for s in (host_log,client_log)):
            raise SystemExit(1)
    finally:
        for proc in (client,host):
            if proc is not None and proc.poll() is None:
                proc.kill()
                proc.communicate()
if __name__=="__main__":
    main()
