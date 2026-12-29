"""Source/Python regression for every versioned ordinary local-loss target.

No sockets, subprocess fixture, native build or networking are started.
The byte strings below are only in-memory inputs to existing classifiers.
"""
from pathlib import Path
import ast
import re
import ordinary_wire_markers as wire
import agent_baseline_process as baseline
import agent_repair_visibility_process as repair
import journal_reorder_bound as journal
import motion_process as motion
import rescue_network as rescue
import travel_receipt_loss as travel

ROOT = Path(__file__).resolve().parents[1]
headers = ROOT / "core/include/oxrmp"
motion_source = (headers / "motion.hpp").read_text(encoding="utf-8-sig")
protocol_source = (headers / "protocol.hpp").read_text(encoding="utf-8-sig")
version, kinds = wire.parse_contract(motion_source, protocol_source)
assert version == wire.WIRE_VERSION and kinds == wire.KINDS

# All actual ordinary envelope matches are derived from the exact C++ Kind,
# version, and (where originally required) host sender, not stale v18 bytes.
expected = {
    "agent batch": (baseline.BASE, "agent_batch", 1),
    "agent movement": (baseline.MOVE, "agent_motion", 1),
    "repair batch": (repair.BASE, "agent_batch", 1),
    "repair movement": (repair.MOVE, "agent_motion", 1),
    "journal row": (journal.PREFIX, "journal_row", 1),
    "motion reliable co-drop": (motion.BATCH_MARKER, "agent_batch", 1),
    "disposable motion": (motion.MOTION_MARKER, "agent_motion", None),
    "ground snapshot": (motion.GROUND_MARKER, "ground_snapshot", 1),
    "rescue commit": (rescue.COMMIT_MARKER, "rescue_command", 1),
    "travel sync command": (wire.ordinary_marker("sync_command"), "sync_command", None),
    "travel sync reply": (wire.ordinary_marker("sync_reply"), "sync_reply", None),
}
for name, (actual, kind, sender) in expected.items():
    exact = b"OX" + bytes((version, kinds[kind]))
    if sender is not None:
        exact += sender.to_bytes(8, "little")
    assert actual == exact, name

# A future version or Kind change must be consumed by the contract reader
# rather than silently selecting zero targeted datagrams. Old packets do
# not match the new marker, and ambiguous/missing contracts fail closed.
next_version = version - 1 if version == 255 else version + 1
modified = re.sub(r"\bwire_version\s*=\s*\d+\s*;", f"wire_version={next_version};", motion_source)
new_version, same_kinds = wire.parse_contract(modified, protocol_source)
assert new_version == next_version and same_kinds == kinds
available = next(n for n in range(1, 256) if n not in kinds.values())
changed_kind = re.sub(r"\bground_snapshot\s*=\s*\d+", f"ground_snapshot={available}", protocol_source)
assert wire.parse_contract(modified, changed_kind)[1]["ground_snapshot"] == available
try:
    wire.parse_contract("/* no version */", protocol_source)
    raise AssertionError("a missing contract must not silently use a stale version")
except ValueError:
    pass

def old(data):
    other = version - 1 if version != 1 else 2
    return data[:2] + bytes((other,)) + data[3:]

# Exact frame-level offset and rejection checks for the real target
# predicates. Retain the original positive-target loss requirements.
row = journal.PREFIX + b"\0"*8 + (1).to_bytes(4, "little") + (7).to_bytes(2, "little")
assert list(journal.rows_in(b"header"+row)) == [7]
assert not list(journal.rows_in(old(row))) and not list(journal.rows_in(row[:-1]))

ground = motion.GROUND_MARKER + bytes(36-len(motion.GROUND_MARKER)) + b"\x01"
assert motion.has_ground_items(ground) and not motion.has_ground_items(old(ground))
assert not motion.has_ground_items(ground[:-1]) and not motion.has_ground_items(ground[:-1]+b"\x00")
assert not motion.has_ground_items(ground[:-1]+b"\x0d")

commit = rescue.COMMIT_MARKER + bytes(52-len(rescue.COMMIT_MARKER)) + b"\x05"
assert rescue.carries_commit(commit) and not rescue.carries_commit(old(commit))
assert not rescue.carries_commit(commit[:-1]+b"\x04") and not rescue.carries_commit(commit[:-1])

for kind, verb in (("sync_reply", 8), ("sync_command", 9)):
    body = (99).to_bytes(8, "little") + (1).to_bytes(4, "little") + bytes(8)
    body += (44).to_bytes(8, "little") + (55).to_bytes(8, "little") + bytes((verb,))
    packet = wire.ordinary_marker(kind) + (1).to_bytes(8, "little") + body
    assert travel.carries(packet, kind, verb)
    assert not travel.carries(old(packet), kind, verb)
    assert not travel.carries(packet, kind, verb+1) and not travel.carries(packet[:-1], kind, verb)

checks = {
    "agent_baseline_process.py": ("released and motions>0 and baselines>0",),
    "agent_repair_visibility_process.py": ("from agent_baseline_process import BASE, MOVE, IP, udp",
                                           "blocked_motion > 0 and released > 0 and held_count > 0",
                                           "renewed > 0 if late else renewed == 0"),
    "journal_reorder_bound.py": ("retransmissions >= 2", "5 <= len(later) <= 64"),
    "motion_process.py": ("has_ground_items(data)", "MOTION_MARKER in data", 'mode!="campaign_saturated" and withheld<1'),
    "rescue_network.py": ("carries_commit(data)", "withheld!=1"),
    "travel_receipt_loss.py": ('carries(data, "sync_reply", 8)', 'carries(data, "sync_command", 9)',
                               'dropped != {"departing": 1, "recorded": 1}', 'dropped[mode[4:]] < 2'),
}
# Include any future fixed local-link relay, not only the known 13
# impacted test names. Do not prohibit deliberate in-memory negative
# protocol-version vectors in independent parser unit tests.
literal = re.compile(r"""(?:b['"]OX\\x[0-9a-fA-F]{2}|bytes\(\(79,\s*88,\s*\d+)""")
for path in (ROOT / "tests").glob("*.py"):
    text = path.read_text(encoding="utf-8-sig")
    tree = ast.parse(text, filename=str(path))
    calls = [node.func for node in ast.walk(tree) if isinstance(node, ast.Call)]
    starts_child = any(isinstance(f, ast.Attribute) and f.attr == "Popen" and
                       isinstance(f.value, ast.Name) and f.value.id == "subprocess" for f in calls)
    direct_receive = any(isinstance(f, ast.Attribute) and f.attr == "recvfrom" for f in calls)
    ready_receive = any(isinstance(f, ast.Name) and f.id == "ready_datagrams" for f in calls)
    if starts_child and (direct_receive or ready_receive):
        assert not literal.search(text), f"{path.name}: ordinary relay must derive the live wire marker"
        # All subprocess-owned loopback links share the narrow WinSock
        # asynchronous-ICMP receive handling. A direct recvfrom bypass can
        # abort before a fixture has actually exercised its packet targets.
        assert "from relay_datagrams import ready_datagrams" in text, path.name
        assert not direct_receive, f"{path.name}: bypasses shared relay receive helper"
for script, protected in checks.items():
    text = (ROOT / "tests" / script).read_text(encoding="utf-8")
    assert not literal.search(text), script
    for token in protected:
        assert token in text, (script, token)

print(f"ORDINARY_RELAY_WIRE_MARKERS_OK source OX v{version}, {len(expected)} exact marker uses, stale-version/invalid-target negatives; fixture drop assertions preserved")
