"""Diagnostic OX markers for the fixed local ENet loss fixtures.

Read the exact checked-out C++ wire contract. No hardcoded protocol version,
packet-kind number, synthetic runtime traffic, or external endpoint.
"""
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]
NUM = r"(?:0[xX][0-9a-fA-F]+|[0-9]+)"


def parse_contract(motion_source, protocol_source):
    version = re.findall(
        rf"\bwire_version\s*=\s*({NUM})\s*;", motion_source)
    if len(version) != 1:
        raise ValueError("could not uniquely identify C++ wire_version")
    wire_version = int(version[0], 0)
    if not 0 < wire_version <= 255:
        raise ValueError("ordinary OX version no longer fits one byte")

    enums = re.findall(r"enum\s+class\s+Kind\s*:\s*std::uint8_t\s*\{([^}]+)\}\s*;",
                       protocol_source)
    if len(enums) != 1:
        raise ValueError("could not uniquely identify ordinary C++ packet kinds")
    kinds = {}
    for entry in enums[0].split(","):
        match = re.fullmatch(rf"\s*(\w+)\s*=\s*({NUM})\s*", entry)
        if not match:
            raise ValueError("expected an explicitly numbered ordinary packet kind")
        name, number = match[1], int(match[2], 0)
        if not 0 < number <= 255 or name in kinds or number in kinds.values():
            raise ValueError("ambiguous ordinary packet kind")
        kinds[name] = number
    return wire_version, kinds


def load_contract(root=ROOT):
    headers = root / "core/include/oxrmp"
    return parse_contract((headers / "motion.hpp").read_text(encoding="utf-8-sig"),
                          (headers / "protocol.hpp").read_text(encoding="utf-8-sig"))


WIRE_VERSION, KINDS = load_contract()


def ordinary_marker(kind, sender=None):
    """Match diagnostic prefix or the exact leading little-endian sender."""
    prefix = b"OX" + bytes((WIRE_VERSION, KINDS[kind]))
    if sender is not None:
        prefix += int(sender).to_bytes(8, "little")
    return prefix
