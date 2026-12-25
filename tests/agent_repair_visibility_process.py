"""Fixed two-process localhost ENet fixture. Only withhold whole fixture datagrams."""
import pathlib, select, subprocess, sys, tempfile, time
from agent_baseline_process import BASE, MOVE, IP, udp


def run(binary, late):
    reserve = udp()
    port = reserve.getsockname()[1]
    reserve.close()
    front, back = udp(), udp()
    children, guest = [], None
    blocked_motion = released = renewed = 0
    held = []
    reliable_gate_open = False
    held_count = 0
    cut = None
    with tempfile.TemporaryDirectory(prefix="oxrmp-repair-") as name:
        work = pathlib.Path(name)
        try:
            for role, dest in (("host", port), ("guest", front.getsockname()[1])):
                children.append(subprocess.Popen(
                    [binary, role, str(dest), name, "late" if late else "early"],
                    stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True))
            end = time.monotonic() + 14
            while time.monotonic() < end and any(p.poll() is None for p in children):
                if any(p.poll() not in (0, None) for p in children):
                    break
                now = time.monotonic()
                if cut is None and (work/"first").exists():
                    cut = now
                    (work/"cut").touch()
                if cut is not None and not reliable_gate_open and now-cut >= (2.35 if late else .55):
                    for data in held:
                        front.sendto(data, guest)
                        released += 1
                    held.clear()
                    reliable_gate_open = True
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
                    if cut is not None:
                        if MOVE in data:
                            if not (work/"resume").exists():
                                blocked_motion += 1
                                continue
                            renewed += 1
                        if BASE in data:
                            if not reliable_gate_open:
                                # Keep only complete genuine datagrams without any
                                # motion; release them at a fixed time independent
                                # of ENet's retry backoff. Mixed packets were lost.
                                if len(held) >= 64:
                                    raise RuntimeError("unexpected reliable backlog")
                                held.append(data)
                                held_count += 1
                                continue
                            released += 1
                    front.sendto(data, guest)
            ok = cut is not None and blocked_motion > 0 and released > 0 and held_count > 0
            ok = ok and (renewed > 0 if late else renewed == 0)
            for i, p in enumerate(children):
                if p.poll() is None:
                    p.kill()
                output = p.communicate()[0]
                print(output.strip())
                ok = ok and p.returncode == 0 and ("REPAIR_HOST_OK" if i==0 else "REPAIR_GUEST_OK") in output
            print(f"{'late' if late else 'early'} repair: motion withheld={blocked_motion}, "
                  f"reliable held/delivered={held_count}/{released}, renewed motion={renewed}")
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
    exe = str(pathlib.Path(sys.argv[1]).resolve())
    run(exe, False)
    run(exe, True)
