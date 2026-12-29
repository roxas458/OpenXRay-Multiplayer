"""Portable regression for WinSock's asynchronous loopback UDP errors (no network)."""
import unittest
from unittest.mock import Mock, patch

from relay_datagrams import ready_datagrams


class RelayReads(unittest.TestCase):
    def read(self, *ready):
        with patch("relay_datagrams.select.select", return_value=(ready, (), ())) as poll:
            packets = list(ready_datagrams(ready, .002))
            poll.assert_called_once_with(ready, [], [], .002)
        return packets

    def test_closed_port_notice_does_not_consume_another_peers_datagram(self):
        stale = Mock()
        closed = ConnectionResetError("test port no longer bound")
        closed.winerror = 10054
        stale.recvfrom.side_effect = closed
        live = Mock()
        # Even a zero-length datagram with its real source is a real packet.
        peer = ("127.0.0.1", 54321)
        live.recvfrom.return_value = (b"", peer)
        self.assertEqual(self.read(stale, live), [(live, b"", peer)])
        stale.recvfrom.assert_called_once_with(65535)
        live.recvfrom.assert_called_once_with(65535)

    def test_other_socket_errors_are_not_suppressed(self):
        for error in [ConnectionResetError(), OSError("closed descriptor"), TimeoutError()]:
            with self.subTest(error=type(error)):
                sock = Mock()
                sock.recvfrom.side_effect = error
                with self.assertRaises(type(error)) as result:
                    self.read(sock)
                self.assertIs(result.exception, error)


if __name__ == "__main__":
    unittest.main()
