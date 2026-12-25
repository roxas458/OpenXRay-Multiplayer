"""Two independent fixed localhost ENet relays for the managed party fixture.

Deliver genuine datagrams only between this fixture's host and each of its
own guests. Reconnect uses a new guest socket; never redirect queued packets
for an earlier socket. Lose and duplicate one real disposable motion frame
per initial guest at 180/200 ms RTT, plus drop and duplicate the actual
first reliable managed heal request on Fox’s own original socket.
"""
import heapq
import pathlib
import select
import subprocess
import sys
import time
from agent_baseline_process import IP, udp


def main():
    binary = str(pathlib.Path(sys.argv[1]).resolve())
    transit = {"wan180": .090, "wan200": .100}[sys.argv[2]]
    reserve = udp()
    host = (IP, reserve.getsockname()[1])
    reserve.close()
    fronts = [udp(), udp()]
    backs = [udp(), udp()]
    current = [None, None]
    retired = [set(), set()]
    queue, serial = [], 0
    moves, dropped, duplicated = [0, 0], [False, False], [False, False]
    connects = [0, 0]
    action_lost = action_duplicated = False
    p = None

    def enqueue(data, out, dst, extra=0):
        nonlocal serial
        serial += 1
        heapq.heappush(queue, (time.monotonic() + transit + extra, serial, out, data, dst))

    try:
        p = subprocess.Popen([binary, str(host[1]), *(str(f.getsockname()[1]) for f in fronts)],
                             stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
        end = time.monotonic() + 55
        while time.monotonic() < end and p.poll() is None:
            now = time.monotonic()
            while queue and queue[0][0] <= now:
                _, _, s, data, dst = heapq.heappop(queue)
                s.sendto(data, dst)
            for s in select.select(fronts + backs, [], [], .002)[0]:
                data, src = s.recvfrom(65535)
                if src[0] != IP:
                    continue
                if s in backs:
                    i = backs.index(s)
                    if src == host and current[i] is not None:
                        enqueue(data, fronts[i], current[i])
                    continue
                i = fronts.index(s)
                if src != current[i]:
                    if src in retired[i]:
                        continue
                    if current[i] is not None:
                        retired[i].add(current[i])
                    current[i] = src
                    connects[i] += 1
                # Fixed-width OV11 request: nested 106-byte role ACK, u32
                # ordinal, one closed verb. Only the fixture's own datagram.
                mark = data.find(b"OV\x0b\x01")
                if i == 0 and connects[0] == 1 and mark >= 0 and len(data) >= mark + 115 and data[mark + 110:mark + 115] == b"\x01\0\0\0\x02":
                    if not action_lost:
                        action_lost = True
                        continue
                    if not action_duplicated:
                        action_duplicated = True
                        enqueue(data, backs[i], host, .015)
                if b"OV\x04\x06" in data:
                    moves[i] += 1
                    if not dropped[i]:
                        dropped[i] = True
                        continue
                    if not duplicated[i]:
                        duplicated[i] = True
                        enqueue(data, backs[i], host, .015)
                enqueue(data, backs[i], host)
        if p.poll() is None:
            p.kill()
        out = p.communicate()[0]
        print(out.strip())
        print(f"managed party RTT={round(transit*2000)}ms per guest, real motion={moves}, "
              f"lost={dropped}, duplicated={duplicated}, exact local sockets={connects}, "
              f"OV11 request lost={action_lost}, duplicate={action_duplicated}")
        if (p.returncode != 0 or "NATIVE_MANAGED_PARTY_OK" not in out or
                not all(dropped) or not all(duplicated) or not action_lost or not action_duplicated or connects != [2, 1]):
            raise SystemExit(1)
    finally:
        if p is not None and p.poll() is None:
            p.kill()
            p.wait()
        for s in fronts + backs:
            s.close()


if __name__ == "__main__":
    main()
