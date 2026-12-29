"""Two independent fixed localhost ENet relays for the managed party fixture.

Deliver genuine datagrams only between this fixture's host and each of its
own guests. Reconnect uses a new guest socket; never redirect queued packets
for an earlier socket. Lose and duplicate one real disposable motion frame
per initial guest at 180/200 ms RTT, plus drop and duplicate the actual
first reliable managed heal request on Fox’s own original socket. Delay the
initial exact OA pairing claim past the host permit lifetime while continuing
ordinary fresh permits on the same connection.
"""
import heapq
import pathlib
import subprocess
import sys
import time
from agent_baseline_process import IP, udp
from relay_datagrams import ready_datagrams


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
    # Fox disconnects/rejoins once. Raven also disconnects/rejoins; the
    # right relay then carries two distinct sleep admission probes: denied
    # during execution and permitted after the terminal receipt.
    expected_connects = [2, 4]
    action_lost = action_duplicated = False
    first_pair_claim = None
    pair_release_at = 0.0
    fresh_pair_retries = set()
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
            for s, data, src in ready_datagrams(fronts + backs, .002):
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
                # Actual OA claim has a 60-byte exact offer/permit header
                # then a 16-byte locally provisioned member. Hold only the
                # first permit's claim (including retransmitted copies) long
                # enough that the host's 650ms window is definitely stale.
                claim_mark = data.find(b"OA\x01\x01")
                if i == 0 and connects[0] == 1 and claim_mark >= 0 and len(data) >= claim_mark + 76:
                    frame = data[claim_mark:claim_mark + 76]
                    if first_pair_claim is None:
                        first_pair_claim = frame
                        pair_release_at = time.monotonic() + .80
                        enqueue(data, backs[i], host, .80)
                        continue
                    if first_pair_claim in data and time.monotonic() < pair_release_at:
                        continue
                    if frame != first_pair_claim:
                        # Equal member/offer/key; the only changed bytes are
                        # the current permit window. Never a second identity.
                        if frame[:56] != first_pair_claim[:56] or frame[60:] != first_pair_claim[60:]:
                            raise SystemExit("unexpected candidate change on pairing retry")
                        fresh_pair_retries.add(frame[56:60])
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
              f"OV11 request lost={action_lost}, duplicate={action_duplicated}, "
              f"OA original delayed={first_pair_claim is not None}, fresh permits={len(fresh_pair_retries)}")
        if (p.returncode != 0 or "NATIVE_MANAGED_PARTY_OK" not in out or
                not all(dropped) or not all(duplicated) or not action_lost or not action_duplicated or connects != expected_connects or
                first_pair_claim is None or not fresh_pair_retries):
            raise SystemExit(1)
    finally:
        if p is not None and p.poll() is None:
            p.kill()
            p.wait()
        for s in fronts + backs:
            s.close()


if __name__ == "__main__":
    main()
