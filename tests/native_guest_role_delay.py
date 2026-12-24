"""Run the actual managed-role fixture with a fixed, private loopback delay.
Only two fixture-owned sockets and its one local guest are used; datagrams
are not synthesized or modified. Exercise 180/200 ms RTT and loss/duplicate
of one legitimate disposable own-role movement datagram each.
"""
import heapq
import pathlib
import select
import socket
import subprocess
import sys
import time

IP = "127.0.0.1"


def udp():
    s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    s.bind((IP, 0))
    return s


def main():
    binary = str(pathlib.Path(sys.argv[1]).resolve())
    transit = {"wan180": .090, "wan200": .100}[sys.argv[2]]
    reserve = udp()
    host = (IP, reserve.getsockname()[1])
    reserve.close()
    front, back = udp(), udp()
    p = None
    guest = None
    queue = []
    serial = 0
    moves = 0
    dropped = False
    duplicated = False

    def enqueue(data, outgoing, destination, extra=0):
        nonlocal serial
        serial += 1
        heapq.heappush(queue, (time.monotonic() + transit + extra, serial, outgoing, data, destination))

    try:
        p = subprocess.Popen([binary, str(host[1]), str(front.getsockname()[1]), str(round(transit * 1000))],
                             stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
        deadline = time.monotonic() + 22
        while time.monotonic() < deadline and p.poll() is None:
            now = time.monotonic()
            while queue and queue[0][0] <= now:
                _, _, out, data, target = heapq.heappop(queue)
                out.sendto(data, target)
            for s in select.select([front, back], [], [], .002)[0]:
                data, source = s.recvfrom(65535)
                if source[0] != IP:
                    continue
                if s is back:
                    if source == host and guest is not None:
                        enqueue(data, front, guest)
                else:
                    if guest is None:
                        guest = source
                    if source != guest:
                        continue
                    if b"OV\x04\x06" in data:
                        moves += 1
                        if not dropped:
                            dropped = True
                            continue
                        if not duplicated:
                            duplicated = True
                            enqueue(data, back, host, .015)
                    enqueue(data, back, host)
        if p.poll() is None:
            p.kill()
        output = p.communicate()[0]
        print(output.strip())
        print(f"Own game fixture RTT {round(transit * 2000)} ms; movement datagrams {moves}; dropped {int(dropped)}, duplicated {int(duplicated)}")
        if p.returncode != 0 or "NATIVE_MANAGED_ROLE_ENET_OK" not in output or not dropped or not duplicated:
            raise SystemExit(1)
    finally:
        if p is not None and p.poll() is None:
            p.kill()
            p.wait()
        front.close()
        back.close()


if __name__ == "__main__":
    main()
