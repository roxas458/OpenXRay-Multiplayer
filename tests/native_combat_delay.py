"""Developer-run local fixture: one lost and one delayed disposable OV9 shot.

Only forwards datagrams between the test binary's own two loopback sockets.
No external server/test is involved. Keep the older guest directly attached.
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
    transit = {"wan150": .075, "wan200": .100}[sys.argv[2]]
    reserve = udp()
    host = (IP, reserve.getsockname()[1])
    reserve.close()
    front, back = udp(), udp()
    client = None
    queue, serial = [], 0
    lost, delayed, duplicated = False, False, False
    old_retransmit = False
    p = None

    def enqueue(data, out, dst, extra=0):
        nonlocal serial
        serial += 1
        heapq.heappush(queue, (time.monotonic() + transit + extra, serial, out, data, dst))

    try:
        p = subprocess.Popen([binary, str(host[1]), str(front.getsockname()[1])],
                             stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
        until = time.monotonic() + 50
        while time.monotonic() < until and p.poll() is None:
            now = time.monotonic()
            while queue and queue[0][0] <= now:
                _, _, sock, data, dst = heapq.heappop(queue)
                sock.sendto(data, dst)
            for sock in select.select([front, back], [], [], .002)[0]:
                data, src = sock.recvfrom(65535)
                if src[0] != IP:
                    continue
                if sock is front:
                    if client is None:
                        client = src
                    if src == client:
                        enqueue(data, back, host)
                    continue
                if src != host or client is None:
                    continue
                # The exact test-only 150-byte op9 receipt: 82-byte scope,
                # one domain byte, 8-byte ID, 8-byte serial at offset 91.
                mark = data.find(b"OV\x09\x09")
                if mark >= 0 and len(data) >= mark + 150:
                    shot_serial = int.from_bytes(data[mark+91:mark+99], "little")
                    if shot_serial == 1:
                        if lost:
                            old_retransmit = True
                        lost = True
                        continue
                    if shot_serial == 2 and not delayed:
                        delayed = True
                        enqueue(data, front, client, .42)
                        continue
                    if shot_serial == 3 and not duplicated:
                        duplicated = True
                        enqueue(data, front, client, .015)
                enqueue(data, front, client)
        if p.poll() is None:
            p.kill()
        out = p.communicate()[0]
        print(out.strip())
        print(f"disposable OV9 loopback RTT={round(transit*2000)}ms lost={lost} delayed={delayed} duplicate={duplicated} retransmit={old_retransmit}")
        if p.returncode != 0 or "NATIVE_COMBAT_OV9_ENET_OK" not in out or not (lost and delayed and duplicated) or old_retransmit:
            raise SystemExit(1)
    finally:
        if p is not None and p.poll() is None:
            p.kill()
            p.wait()
        front.close()
        back.close()


if __name__ == "__main__":
    main()
