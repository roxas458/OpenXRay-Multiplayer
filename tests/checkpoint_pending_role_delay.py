"""One real signed OT role intent at 180/200ms RTT with upstream retransmit.

This fixed localhost relay delays the first exact actual signed role-interest
datagram beyond the 750ms gameplay TTL, drops retransmitted copies until its
release, and continues transmitting fresh host actor/Game context. It neither
creates nor modifies protocol bytes, credentials, nor a packet destination.
"""
import heapq
import pathlib
import re
import subprocess
import sys
import time

from agent_baseline_process import IP, udp
from relay_datagrams import ready_datagrams

ROOT = pathlib.Path(__file__).resolve().parents[1]
HEADER = ROOT / "core/include/oxrmp/checkpoint_transfer.hpp"
ROLE_HEADER = ROOT / "core/include/oxrmp/native_guest_role.hpp"


def contract():
    source = HEADER.read_text(encoding="utf-8-sig")
    match = re.search(r"enum class Op:\s*std::uint8_t\s*\{([^}]+)\}", source)
    if not match:
        raise ValueError("missing exact OT operation contract")
    kinds = {}
    number = 0
    for part in match.group(1).split(","):
        item = re.fullmatch(r"\s*(\w+)\s*(?:=\s*(\d+)\s*)?", part)
        if not item:
            raise ValueError("unsupported OT operation contract")
        name, explicit = item.groups()
        number = int(explicit) if explicit is not None else number + 1
        if name in kinds or number in kinds.values() or not 1 <= number <= 255:
            raise ValueError("ambiguous OT operation contract")
        kinds[name] = number
    magic = re.search(r"d\[0\]=='O'&&d\[1\]=='T'&&d\[2\]==(\d+)", source)
    header = re.search(r"signed_header\s*=\s*([\d+]+)\s*;", source)
    role = ROLE_HEADER.read_text(encoding="utf-8-sig")
    role_size = re.search(r"constexpr std::size_t size=(\d+);", role)
    if not magic or not header or not role_size:
        raise ValueError("missing signed OT/role layout")
    return (b"OT"+bytes((int(magic.group(1)),)),
            kinds, sum(map(int, header.group(1).split("+"))), int(role_size.group(1)))


PREFIX, OPS, SIGNED_HEADER, ROLE_BYTES = contract()


def role_frames(data):
    marker = PREFIX + bytes((OPS["native_role_interest"],))
    start = data.find(marker)
    while start >= 0:
        body = start + SIGNED_HEADER
        # The closed original OT payload length is the final u16 in the
        # header; a role-interest contains exactly one typed OV4 request.
        if (len(data) >= body + ROLE_BYTES + 32 and
                int.from_bytes(data[body-2:body], "little") == ROLE_BYTES and
                data[body:body+4] == b"OV\x04\x01"):
            yield data[start:body + ROLE_BYTES + 32]
        start = data.find(marker, start + 1)


def contexts(data):
    marker = PREFIX + bytes((OPS["native_actor_context"],))
    start = data.find(marker)
    while start >= 0:
        body = start + SIGNED_HEADER
        if len(data) >= body:
            count = int.from_bytes(data[body-2:body], "little")
            if count and len(data) >= body + count + 32:
                # The exact OT serial is after its 4-byte prefix + 32-byte
                # checkpoint token. Distinct signed serials, not repeats.
                yield data[start+36:start+44]
        start = data.find(marker, start + 1)


def main():
    binary = str(pathlib.Path(sys.argv[1]).resolve())
    transit = {"wan180": .090, "wan200": .100}[sys.argv[2]]
    reserve = udp()
    host = (IP, reserve.getsockname()[1])
    reserve.close()
    front, back = udp(), udp()
    guest, original, withheld = None, None, None
    release_at = 0.0
    released = False
    retries = 0
    advancing = set()
    queue, serial = [], 0
    process = None

    def enqueue(data, outgoing, destination):
        nonlocal serial
        serial += 1
        heapq.heappush(queue, (time.monotonic()+transit, serial, outgoing, data, destination))

    try:
        process = subprocess.Popen(
            [binary, "--delayed-role-interest", str(host[1]), str(front.getsockname()[1])],
            stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
        end = time.monotonic() + 55
        while time.monotonic() < end and process.poll() is None:
            now = time.monotonic()
            if withheld is not None and not released and now >= release_at:
                back.sendto(withheld, host)  # genuine entire original datagram; no byte modification
                released = True
            while queue and queue[0][0] <= now:
                _, _, sock, data, target = heapq.heappop(queue)
                sock.sendto(data, target)
            for sock, data, src in ready_datagrams([front, back], .002):
                if src[0] != IP:
                    continue
                if sock is back:
                    if src != host or guest is None:
                        continue
                    if original is not None and not released:
                        advancing.update(contexts(data))
                    enqueue(data, front, guest)
                    continue
                if guest is None:
                    guest = src
                if src != guest:
                    continue
                found = tuple(role_frames(data))
                if found:
                    if len(set(found)) != 1:
                        raise RuntimeError("expected one exact actual signed pending-role interest")
                    if original is None:
                        original, withheld = found[0], data
                        release_at = time.monotonic() + .90 + transit
                        continue
                    if original != found[0]:
                        raise RuntimeError("unexpected second role intent or changed signed scope")
                    if not released:
                        retries += 1
                        continue
                enqueue(data, back, host)
        if process.poll() is None:
            process.kill()
        out = process.communicate()[0]
        print(out.strip())
        print(f"OT pending role RTT={round(transit*2000)}ms original held={original is not None}, "
              f"released={released}, exact retransmissions withheld={retries}, fresh host actor contexts={len(advancing)}")
        if (process.returncode != 0 or "CHECKPOINT_DELAYED_ROLE_INTEREST_OK" not in out
                or "CHECKPOINT_NATIVE_LATE_FIRST_OK" not in out or not released or retries < 1 or len(advancing) < 2):
            raise SystemExit(1)
    finally:
        if process is not None and process.poll() is None:
            process.kill()
            process.wait()
        front.close()
        back.close()


if __name__ == "__main__":
    main()
