"""Run one real ENet host and three clients via fixed, localhost-only link fixtures.
Apply reproducible loss/delay to genuine datagrams in both directions. The caller
provides only the fixture executable, never a network destination.
"""
import heapq, pathlib, select, socket, subprocess, sys, tempfile, time
IP="127.0.0.1"
def udp():
    s=socket.socket(socket.AF_INET,socket.SOCK_DGRAM);s.bind((IP,0));return s
def main():
    count=int(sys.argv[2]) if len(sys.argv)>2 else 4
    if count not in (4,8):raise ValueError("fixed four/eight-process fixtures only")
    binary=str(pathlib.Path(sys.argv[1]).resolve());reserve=udp();port=reserve.getsockname()[1];reserve.close()
    fronts=[udp() for _ in range(count-1)];backs=[udp() for _ in range(count-1)]
    latest=[None]*(count-1);pending=[];serial=0;dropped=0;delayed=0;withheld=0;children=[];counter={}
    with tempfile.TemporaryDirectory(prefix="oxrmp-motion-") as work:
        try:
            for role in range(count):
                p=port if role==0 else fronts[role-1].getsockname()[1]
                children.append(subprocess.Popen([binary,str(role),str(p),work,str(count)],stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True))
            limit=time.monotonic()+22
            while time.monotonic()<limit and any(p.poll() is None for p in children):
                if any(p.poll() not in (0,None) for p in children):break
                current=time.monotonic()
                while pending and pending[0][0]<=current:
                    _,_,s,data,dst=heapq.heappop(pending);s.sendto(data,dst)
                for s in select.select(fronts+backs,[],[],.002)[0]:
                    data,source=s.recvfrom(65535)
                    if source[0]!=IP:continue
                    down=s in backs;i=backs.index(s) if down else fronts.index(s)
                    if down:
                        if source!=(IP,port) or latest[i] is None:continue
                        out=fronts[i];dst=latest[i]
                    else:
                        latest[i]=source;out=backs[i];dst=(IP,port)
                    key=(i,down);n=counter.get(key,0)+1;counter[key]=n
                    # Only this fixture's final NPC motion datagrams to player 1;
                    # a reliable periodic baseline must repair its final position.
                    if down and i==0 and b"OX\x0e\x17" in data and (pathlib.Path(work)/"withhold-final-motion").exists():
                        withheld+=1;continue
                    if n>15 and n%11==0:dropped+=1;continue
                    delay=(.080 if n%7==2 else .025 if n%7==3 else .003)
                    if n%7==2:delayed+=1
                    serial+=1;heapq.heappush(pending,(current+delay,serial,out,data,dst))
            ok=True
            for i,p in enumerate(children):
                if p.poll() is None:p.kill()
                output=p.communicate()[0];print(output.strip())
                ok=ok and p.returncode==0 and f"MOTION_PROCESS_OK {i}" in output
            print(f"loopback impairment: dropped {dropped} actual ENet datagrams; {delayed} delayed 80 ms; {withheld} last NPC-motion datagrams withheld")
            if not ok or dropped<10 or delayed<10 or withheld<1:raise SystemExit(1)
        finally:
            for p in children:
                if p.poll() is None:p.kill();p.wait()
            for s in fronts+backs:s.close()
if __name__=="__main__":main()
