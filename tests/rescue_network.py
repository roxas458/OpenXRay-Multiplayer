"""Private loopback only. Real ENet peers; reproducibly delay/drop both ways,
reorder datagrams and explicitly withhold a reliable COMMIT for retransmission."""
import heapq
import pathlib
import select
import socket
import subprocess
import sys
import tempfile
import time
from ordinary_wire_markers import ordinary_marker

IP = "127.0.0.1"
COMMIT_MARKER = ordinary_marker("rescue_command", 1)
def carries_commit(data):
    # The RescueVerb byte is 52 bytes from the OX header (fixed schema).
    at=data.find(COMMIT_MARKER)
    return at>=0 and len(data)>at+52 and data[at+52]==5

def udp():
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    sock.bind((IP, 0))
    return sock

def main():
    binary, count, rtt = sys.argv[1], int(sys.argv[2]), int(sys.argv[3])
    if (count, rtt) not in ((4, 150), (8, 200)):
        raise ValueError("fixed loopback link profiles only")
    with udp() as s:
        port = s.getsockname()[1]
    fronts = [udp() for _ in range(count-1)]
    backs = [udp() for _ in range(count-1)]
    clients, sockets = [None]*(count-1), fronts+backs
    pending, procs, counts, last = [], [], {}, {}
    sequence = dropped = reordered = withheld = 0
    with tempfile.TemporaryDirectory(prefix="oxrmp-rescue-") as work:
        try:
            for role in range(count):
                p = port if not role else fronts[role-1].getsockname()[1]
                procs.append(subprocess.Popen([binary,str(role),str(p),work,str(count)], stdout=subprocess.PIPE,
                                              stderr=subprocess.STDOUT, text=True))
            limit = time.monotonic()+31
            while time.monotonic()<limit and any(p.poll() is None for p in procs):
                if any(p.poll() not in (0,None) for p in procs):
                    break
                now=time.monotonic()
                while pending and pending[0][0]<=now:
                    _,_,key,n,s,data,dst=heapq.heappop(pending)
                    s.sendto(data,dst)
                    reordered+=n<last.get(key,0)
                    last[key]=max(last.get(key,0),n)
                for sock in select.select(sockets,[],[],.003)[0]:
                    data,src=sock.recvfrom(65535)
                    down=sock in backs
                    i=backs.index(sock) if down else fronts.index(sock)
                    if src[0]!=IP or (down and (src!=(IP,port) or not clients[i])):
                        continue
                    if down:
                        out,dst=fronts[i],clients[i]
                    else:
                        clients[i]=src
                        out,dst=backs[i],(IP,port)
                    key=i,down
                    n=counts.get(key,0)+1
                    counts[key]=n
                    if down and i==0 and carries_commit(data) and not withheld:
                        withheld+=1
                        continue
                    if n>=8 and n%13==0:
                        dropped+=1
                        continue
                    skew=(-10,5,0,45,-8,-12,7,-14,-13)[(n+i)%9]
                    sequence+=1
                    heapq.heappush(pending,(now+.001*(rtt/2+skew),sequence,key,n,out,data,dst))
            ok=True
            for role,p in enumerate(procs):
                if p.poll() is None:
                    p.kill()
                output=p.communicate()[0]
                print(output.strip())
                ok=ok and p.returncode==0 and f"RESCUE_PROCESS_OK {role} " in output
            print(f"{count} ENet processes, {rtt}ms nominal RTT; {dropped} drops, {reordered} out of order, {withheld} targeted COMMIT loss")
            if not ok or not dropped or not reordered or withheld!=1:
                raise SystemExit(1)
        finally:
            for p in procs:
                if p.poll() is None:
                    p.kill()
                    p.wait()
            for sock in sockets:
                sock.close()
if __name__=="__main__":
    main()
