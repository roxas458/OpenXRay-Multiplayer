"""Three independent shipped Endpoint processes. A fixed loopback link drops one
legitimate movement datagram and duplicates one legitimate USE datagram for
each guest. No bytes are synthesized, modified, rerouted to others or exported.
"""
import heapq, pathlib, select, socket, subprocess, sys, tempfile, time
IP="127.0.0.1"
def udp():
    s=socket.socket(socket.AF_INET,socket.SOCK_DGRAM);s.bind((IP,0));return s
def main():
    binary=str(pathlib.Path(sys.argv[1]).resolve());reserve=udp();port=reserve.getsockname()[1];reserve.close()
    profile=sys.argv[2] if len(sys.argv)>2 else "local"
    if profile not in ("local","wan180","wan200"):raise ValueError("fixed loopback link profiles only")
    transit={"local":0,"wan180":.090,"wan200":.100}[profile]
    resident=len(sys.argv)>3 and sys.argv[3]=="resident"
    scheduled=[];serial=0
    def forward(data,out,dst,extra=0):
        nonlocal serial
        serial+=1;heapq.heappush(scheduled,(time.monotonic()+transit+extra,serial,out,data,dst))
    fronts=[udp(),udp()];backs=[udp(),udp()];latest=[None,None];loss=set();duplicate=set();peers=[]
    try:
        with tempfile.TemporaryDirectory(prefix="oxrmp-companion-input-") as work:
            for role in range(3):
                if role==1:
                    limit=time.monotonic()+3
                    while not (pathlib.Path(work)/"listening").exists() and time.monotonic()<limit:time.sleep(.002)
                p=port if not role else fronts[role-1].getsockname()[1]
                peers.append(subprocess.Popen([binary,str(role),str(p),work],stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True))
            limit=time.monotonic()+16
            while time.monotonic()<limit and any(p.poll() is None for p in peers):
                if any(p.poll() not in (0,None) for p in peers):break
                while scheduled and scheduled[0][0]<=time.monotonic():
                    _,_,out,data,dst=heapq.heappop(scheduled);out.sendto(data,dst)
                for s in select.select(fronts+backs,[],[],.002)[0]:
                    data,source=s.recvfrom(65535)
                    if source[0]!=IP:continue
                    down=s in backs;i=backs.index(s) if down else fronts.index(s)
                    if down:
                        if source!=(IP,port) or latest[i] is None:continue
                        out=fronts[i];dst=latest[i]
                        if resident and i not in duplicate and b"OC\x01\x06" in data:duplicate.add(i);forward(data,out,dst,.015)
                    else:
                        latest[i]=source;out=backs[i];dst=(IP,port)
                        if i not in loss and b"OC\x01\x03" in data and b"OC\x01\x04" not in data:loss.add(i);continue
                        if not resident and i not in duplicate and b"OC\x01\x04" in data:duplicate.add(i);forward(data,out,dst,.015)
                    forward(data,out,dst)
            ok=True
            for i,p in enumerate(peers):
                if p.poll() is None:p.kill()
                output=p.communicate()[0];print(output.strip())
                ok=ok and p.returncode==0 and f"CONTROL_PROCESS_OK {i}" in output
            label="feedback" if resident else "use"
            print(f"Actual UDP (nominal {transit*2000:.0f} ms RTT): movement drops {len(loss)}, duplicate {label} datagrams {len(duplicate)}; other actor unchanged.")
            if not ok or len(loss)!=2 or len(duplicate)!=2:raise SystemExit(1)
    finally:
        for p in peers:
            if p.poll() is None:p.kill();p.wait()
        for s in fronts+backs:s.close()
if __name__=="__main__":main()
