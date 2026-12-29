"""Two real ENet processes on loopback. Lose the last receipt on either leg of a level transition."""
import pathlib
import select
import socket
import subprocess
import sys
import time
from ordinary_wire_markers import ordinary_marker

IP = "127.0.0.1"

def bound_socket():
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    sock.bind((IP, 0))
    return sock

def carries(data, kind, verb):
    # All fields below are fixed by the test transaction. Do not confuse an
    # ENet-level ACK or an unrelated sync message with the application receipt.
    prefix = ordinary_marker(kind)
    start = data.find(prefix)
    while start >= 0:
        body = data[start + 12:start + 49]
        if (len(body) == 37 and body[:12] == (99).to_bytes(8, "little") + (1).to_bytes(4, "little")
                and body[20:28] == (44).to_bytes(8, "little") and body[28:36] == (55).to_bytes(8, "little")
                and body[-1] == verb):
            return True
        start = data.find(prefix, start + 1)
    return False

def run(binary, mode):
    with bound_socket() as reservation:
        port = reservation.getsockname()[1]
    with bound_socket() as front, bound_socket() as back:
        dropped = {"departing": 0, "recorded": 0}
        children = []
        client = None
        try:
            for role, at in (("host", port), ("guest", front.getsockname()[1])):
                children.append(subprocess.Popen([binary, role, str(at), mode], stdout=subprocess.PIPE,
                                                 stderr=subprocess.STDOUT, text=True))
            limit = time.monotonic() + 22
            while any(p.poll() is None for p in children) and time.monotonic() < limit:
                for s in select.select([front, back], [], [], .01)[0]:
                    data, addr = s.recvfrom(65535)
                    name = None
                    if s is front:
                        client = addr
                        if carries(data, "sync_reply", 8):
                            name = "departing"
                    elif carries(data, "sync_command", 9):
                        name = "recorded"
                    if name and (mode == "all_" + name or (mode == "first_both" and not dropped[name])):
                        dropped[name] += 1
                        continue
                    if s is front:
                        back.sendto(data, (IP, port))
                    elif client:
                        front.sendto(data, client)
            for p in children:
                if p.poll() is None:
                    raise RuntimeError(f"{mode}: no bounded release")
                out = p.communicate()[0].strip()
                print(mode, out, flush=True)
                if p.returncode or "TRAVEL_RELEASED_ONCE" not in out:
                    raise RuntimeError(f"{mode}: failed, status {p.returncode}")
            if mode == "first_both" and dropped != {"departing": 1, "recorded": 1}:
                raise RuntimeError(f"did not exercise both retries: {dropped}")
            if mode.startswith("all_") and dropped[mode[4:]] < 2:
                raise RuntimeError(f"did not exercise missing repeated receipts: {dropped}")
            print(mode, "dropped", dropped, flush=True)
        finally:
            for p in children:
                if p.poll() is None:
                    p.kill()
                    p.communicate()

if __name__ == "__main__":
    exe = str(pathlib.Path(sys.argv[1]).resolve())
    for test in ("clean", "first_both", "all_departing", "all_recorded"):
        run(exe, test)
