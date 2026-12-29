"""Receive at most one packet per ready socket in a fixed loopback UDP fixture."""
import select


def ready_datagrams(sockets, timeout):
    for sock in select.select(sockets, [], [], timeout)[0]:
        try:
            data, source = sock.recvfrom(65535)
        except ConnectionResetError as exc:
            # WinSock reports an ICMP Port Unreachable for a *previous send*
            # on an unconnected UDP socket as WSAECONNRESET on the next read.
            # A delayed/reordered packet can outlive a peer's bound port. This
            # notification is not a datagram and has no source or payload.
            if getattr(exc, "winerror", None) != 10054:
                raise
            continue
        yield sock, data, source
