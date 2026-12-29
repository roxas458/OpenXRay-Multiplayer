"""Fixed localhost ENet fixture: delay genuine reliable metadata behind disposable motion.
No packet is synthesized, modified, sent externally, or directed to another peer.
"""
import pathlib,select,socket,subprocess,sys,tempfile,time
from ordinary_wire_markers import ordinary_marker
IP="127.0.0.1"
BASE=ordinary_marker("agent_batch", 1)
MOVE=ordinary_marker("agent_motion", 1)
def udp():
    s=socket.socket(socket.AF_INET,socket.SOCK_DGRAM);s.bind((IP,0));return s

def run(binary,mode):
    reservation=udp();port=reservation.getsockname()[1];reservation.close()
    front,back=udp(),udp();guest=None;children=[];held=[];released=False;motions=0;baselines=0;end=None
    with tempfile.TemporaryDirectory(prefix="oxrmp-npc-baseline-") as work:
        try:
            for role,dest in (("host",port),("guest",front.getsockname()[1])):
                children.append(subprocess.Popen([binary,role,str(dest),work,mode],stdout=subprocess.PIPE,stderr=subprocess.STDOUT,text=True))
            deadline=time.monotonic()+13
            while time.monotonic()<deadline and any(p.poll() is None for p in children):
                if any(p.poll() not in (0,None) for p in children):break
                now=time.monotonic()
                if end is None and (pathlib.Path(work)/"capture-ended").exists():end=now
                if not released and end is not None and now-end>=(2.35 if mode=="stale" else .55):
                    # Release only actual reliable metadata datagrams. Mixed
                    # unreliable motion/reliable metadata packets were dropped
                    # as indivisible UDP datagrams, so ENet retransmits the
                    # same reliable payload normally (no synthetic bytes).
                    for data in held:front.sendto(data,guest)
                    baselines+=len(held);held.clear();released=True
                for s in select.select([front,back],[],[],.002)[0]:
                    data,source=s.recvfrom(65535)
                    if source[0]!=IP:continue
                    if s==front:
                        guest=source;back.sendto(data,(IP,port));continue
                    if source!=(IP,port) or guest is None:continue
                    base,move=BASE in data,MOVE in data
                    # Mixed/coalesced datagrams are always disposable as a
                    # whole in this fixed test. Reliable recovery is genuine.
                    if base and move:continue
                    if base and not released:
                        if len(held)>=64:raise RuntimeError("unexpected reliable baseline backlog")
                        held.append(data);continue
                    if move:
                        # Complete final capture was received on the lossy
                        # channel before the semantic row. Never deliver a
                        # post-release movement packet to mask the regression.
                        if released or (end is not None and now-end>.25):continue
                        motions+=1
                    if base:baselines+=1
                    front.sendto(data,guest)
            ok=released and motions>0 and baselines>0
            for i,p in enumerate(children):
                if p.poll() is None:p.kill()
                out=p.communicate()[0];print(out.strip());ok=ok and p.returncode==0 and ("AGENT_BASELINE_HOST_OK" if i==0 else "AGENT_BASELINE_GUEST_OK") in out
            print(f"{mode}: actual pre-baseline motion datagrams={motions}, released reliable baseline datagrams={baselines}")
            if not ok:raise SystemExit(1)
        finally:
            for p in children:
                if p.poll() is None:p.kill();p.wait()
            front.close();back.close()
if __name__=="__main__":
    binary=str(pathlib.Path(sys.argv[1]).resolve());run(binary,"fresh");run(binary,"stale")
