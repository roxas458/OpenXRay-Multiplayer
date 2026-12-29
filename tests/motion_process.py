"""Run one real ENet host and three clients via fixed, localhost-only link fixtures.
Apply reproducible loss/delay to genuine datagrams in both directions. The caller
provides only the fixture executable, never a network destination.
"""
import heapq, pathlib, socket, subprocess, sys, tempfile, time
from relay_datagrams import ready_datagrams
from ordinary_wire_markers import ordinary_marker
IP="127.0.0.1"
BATCH_MARKER=ordinary_marker("agent_batch", 1)
GROUND_MARKER=ordinary_marker("ground_snapshot", 1)
MOTION_MARKER=ordinary_marker("agent_motion")
def has_ground_items(data):
    at=data.find(GROUND_MARKER)
    # Frame-level count byte: target a report showing at least one item,
    # not an empty initial owner snapshot.
    return at>=0 and len(data)>at+36 and 1<=data[at+36]<=12

def udp():
    s=socket.socket(socket.AF_INET,socket.SOCK_DGRAM);s.bind((IP,0));return s
def main():
    count=int(sys.argv[2]) if len(sys.argv)>2 else 4
    nominal=int(sys.argv[3]) if len(sys.argv)>3 else 0
    mode=sys.argv[4] if len(sys.argv)>4 else "motion"
    if mode not in ("motion","ground","campaign_saturated"):raise ValueError("fixed scenario only")
    if nominal not in (0,150,180,200): raise ValueError("fixed loopback link profiles only")
    if count not in (4,8):raise ValueError("fixed four/eight-process fixtures only")
    binary=str(pathlib.Path(sys.argv[1]).resolve());reserve=udp();port=reserve.getsockname()[1];reserve.close()
    fronts=[udp() for _ in range(count-1)];backs=[udp() for _ in range(count-1)]
    latest=[None]*(count-1);pending=[];serial=0;dropped=0;delayed=0;withheld=0;children=[];counter={};reordered=0;last_delivery={}
    # Diagnostic markers only, not parsed ENet commands. A discarded UDP
    # datagram may coalesce lossy motion with a reliable agent_batch. Count
    # candidate co-drops without changing the existing impairment schedule.
    withheld_batch_marker=0;random_drop_batch_marker=0
    with tempfile.TemporaryDirectory(prefix="oxrmp-motion-") as work:
        try:
            for role in range(count):
                p=port if role==0 else fronts[role-1].getsockname()[1]
                children.append(subprocess.Popen([binary,str(role),str(p),work,str(count),str(nominal)],stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True))
            last_tick=time.monotonic();limit=last_tick+(38 if mode=="campaign_saturated" else 22);max_gap=0
            while time.monotonic()<limit and any(p.poll() is None for p in children):
                if any(p.poll() not in (0,None) for p in children):break
                current=time.monotonic();max_gap=max(max_gap,current-last_tick);last_tick=current
                while pending and pending[0][0]<=current:
                    _,_,s,data,dst,key,ordinal=heapq.heappop(pending);s.sendto(data,dst)
                    if ordinal<last_delivery.get(key,0):reordered+=1
                    last_delivery[key]=max(last_delivery.get(key,0),ordinal)
                for s, data, source in ready_datagrams(fronts+backs, .002):
                    if source[0]!=IP:continue
                    down=s in backs;i=backs.index(s) if down else fronts.index(s)
                    if down:
                        if source!=(IP,port) or latest[i] is None:continue
                        out=fronts[i];dst=latest[i]
                    else:
                        latest[i]=source;out=backs[i];dst=(IP,port)
                    key=(i,down);n=counter.get(key,0)+1;counter[key]=n
                    # Only this fixture's final NPC motion datagrams to player 1;
                    # a reliable baseline must repair its final position.
                    # The loot scenario instead discards one real reliable host
                    # snapshot addressed to guest #1. Normal ENet recovery must
                    # deliver one copy, followed by the authoritative withdrawal.
                    if mode=="ground" and down and i==0 and not withheld:
                        if has_ground_items(data):
                            withheld+=1;continue
                    if mode=="motion" and down and i==0 and MOTION_MARKER in data and (pathlib.Path(work)/"withhold-final-motion").exists() and not (pathlib.Path(work)/"restore-live-motion").exists():
                        withheld+=1;withheld_batch_marker+=BATCH_MARKER in data;continue
                    if n>15 and n%(23 if nominal else 11)==0:
                        dropped+=1
                        if mode=="motion" and down and i==0:random_drop_batch_marker+=BATCH_MARKER in data
                        continue
                    delay=(.080 if n%7==2 else .025 if n%7==3 else .003)
                    if nominal:
                        # Both host->guest AND guest->host have 75, 90 or 100 ms of
                        # baseline transit. Variations include spikes and reordering.
                        skew=(-10,5,0,45,-8,-12,7,-14,-13)[(n+i)%9]
                        delay=(nominal/2+skew)*.001
                        if skew==45:delayed+=1
                    elif n%7==2:delayed+=1
                    serial+=1;heapq.heappush(pending,(current+delay,serial,out,data,dst,key,n))
            # A failing child previously caused its siblings to be killed before
            # they could report admission state. This grace is diagnostic only:
            # the result is already fixed, and the payload/RTT deadlines do not move.
            failed = any(p.poll()!=0 for p in children)
            if failed:
                (pathlib.Path(work)/"dump-failure-state").touch()
                stop=time.monotonic()+.75
                for p in children:
                    try:p.wait(timeout=max(0.,stop-time.monotonic()))
                    except subprocess.TimeoutExpired:pass
                print(f"failure snapshot: max proxy scheduling gap={max_gap*1000:.0f}ms; datagrams per (guest,down)={counter}")
                if mode=="motion":print(f"first guest candidate reliable agent_batch co-drops: {withheld_batch_marker} withheld-motion datagrams, {random_drop_batch_marker} periodic-loss datagrams (wire marker only)")
            ok=not failed
            for i,p in enumerate(children):
                if p.poll() is None:p.kill()
                output=p.communicate()[0];print(output.strip())
                ok=ok and p.returncode==0 and f"{mode.upper()}_PROCESS_OK {i}" in output
            print(f"loopback impairment: dropped {dropped} actual ENet datagrams; {delayed} extra-delayed; {reordered} delivered out of order; nominal host/guest RTT {nominal} ms; {withheld} target {mode} datagrams withheld")
            if not ok or dropped<(2 if mode=="ground" else 10) or delayed<10 or (mode!="campaign_saturated" and withheld<1) or (nominal and reordered<1):raise SystemExit(1)
        finally:
            for p in children:
                if p.poll() is None:p.kill();p.wait()
            for s in fronts+backs:s.close()
if __name__=="__main__":main()
