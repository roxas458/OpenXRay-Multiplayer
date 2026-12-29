"""Delay the first genuine journal row on a fixed two-process localhost link.

The remaining packets are delivered normally. No bytes are synthesized,
modified or forwarded to an external address. A bounded sender must stop
accumulating the ordered sequence gap and recover after release.
"""
import pathlib, select, subprocess, sys, tempfile, time
from agent_baseline_process import IP, udp
from ordinary_wire_markers import ordinary_marker

PREFIX = ordinary_marker("journal_row", 1)


def rows_in(data):
    at = 0
    while True:
        at = data.find(PREFIX, at)
        if at < 0:
            return
        if data[at+20:at+24] == (1).to_bytes(4, "little") and len(data) >= at+26:
            yield int.from_bytes(data[at+24:at+26], "little")
        at += len(PREFIX)


def run(binary):
    reserve = udp()
    port = reserve.getsockname()[1]
    reserve.close()
    front, back = udp(), udp()
    guest, first = None, None
    gap, released, retransmissions = None, False, 0
    later = set()
    children = []
    with tempfile.TemporaryDirectory(prefix="oxrmp-journal-gap-") as name:
        work = pathlib.Path(name)
        try:
            for role, at in (("host", port), ("guest", front.getsockname()[1])):
                children.append(subprocess.Popen([binary, role, str(at), name], text=True,
                                                stdout=subprocess.PIPE, stderr=subprocess.STDOUT))
            end = time.monotonic() + 16
            while time.monotonic() < end and any(p.poll() is None for p in children):
                if any(p.poll() not in (0, None) for p in children):
                    break
                now = time.monotonic()
                if gap is not None and not released and now-gap >= 2.2:
                    (work/"gap-released").touch()
                    front.sendto(first, guest)
                    released = True
                for s in select.select([front, back], [], [], .002)[0]:
                    data, src = s.recvfrom(65535)
                    if src[0] != IP:
                        continue
                    if s is front:
                        guest = src
                        back.sendto(data, (IP, port))
                        continue
                    if src != (IP, port) or guest is None:
                        continue
                    if not released:
                        rows = tuple(rows_in(data))
                        if 0 in rows:
                            retransmissions += 1
                            if gap is None:
                                gap, first = now, data
                                (work/"gap").touch()
                            continue
                        later.update(rows)
                    front.sendto(data, guest)
            ok = released and retransmissions >= 2 and 5 <= len(later) <= 64
            for i, p in enumerate(children):
                if p.poll() is None:
                    p.kill()
                output = p.communicate()[0]
                print(output.strip())
                ok = ok and p.returncode == 0 and ("JOURNAL_REORDER_HOST_OK" if i == 0 else "JOURNAL_REORDER_GUEST_OK") in output
            print(f"withheld original reliable row datagrams={retransmissions}; distinct later rows before release={len(later)}")
            if not ok:
                raise SystemExit(1)
        finally:
            for p in children:
                if p.poll() is None:
                    p.kill()
                    p.wait()
            front.close()
            back.close()


if __name__ == "__main__":
    run(str(pathlib.Path(sys.argv[1]).resolve()))
