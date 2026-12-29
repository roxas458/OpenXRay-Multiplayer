"""Detect shadowed packet families at the actual local probe and ordinary socket dispatch sites."""
from itertools import combinations
from pathlib import Path
import re

root = Path(__file__).resolve().parents[1]
headers = root / 'core/include/oxrmp'
src = root / 'net/src'

def read(path):
    return path.read_text(encoding='utf-8-sig')

def value(token, src):
    if token.startswith("'"):
        return ord(token[1])
    if token.isdigit():
        return int(token)
    m = re.search(r'constexpr\s+std::uint8_t\s+' + re.escape(token) + r'\s*=\s*(\d+)\s*;', src)
    assert m, f'unresolved wire byte: {token}'
    return int(m[1])

def predicate(path, name='prefix'):
    src = read(headers / (path + '.hpp'))
    m = re.search(r'inline bool ' + name + r'\([^)]*\)\s*\{return (.+?);\}', src)
    assert m, (path, name)
    pairs = re.findall(r"\bd\[(\d+)\]\s*==\s*(('[A-Z]')|(\w+))", m[1])
    sig = {int(i): value(v, src) for i, v, _, _ in pairs}
    assert {0, 1} <= sig.keys(), (path, name)
    return sig

def disjoint(families):
    for (a, pa), (b, pb) in combinations(families.items(), 2):
        assert any(pa[k] != pb[k] for k in pa.keys() & pb.keys()), f'shadowed: {a} {pa} / {b} {pb}'

def discover(text):
    return list(dict.fromkeys(re.findall(r'(\w+)::(wire|game_wire)::(prefix(?:_extended)?|(?:camera_|host_)?header)\(', text)))

dropin = read(src / 'dropin_impl.inc')
actor = read(src / 'native_guest_actor_impl.inc')
role = read(src / 'native_guest_role_impl.inc')
parent = ('native_guest_actor', 'wire', 'prefix')
direct = discover(dropin)
children = discover(actor)
assert parent in direct and len(children) > 10
# OV dispatch is intentionally broad: sibling handlers must precede it;
# OV1 is the only version handled after registered children return.
assert dropin.index('native_guest_dialogue::wire::prefix') < dropin.index('native_guest_actor::wire::prefix')
assert dropin.index('native_guest_action::wire::prefix') < dropin.index('native_guest_actor::wire::prefix')
fallback = read(headers / 'native_guest_actor.hpp')
broad = predicate('native_guest_actor')
assert broad == {0: ord('O'), 1: ord('V')}
version = int(re.search(r'!prefix\(d,n\)\|\|n<header\|\|d\[2\]!=(\d+)', fallback)[1])
leaves = {'native actor default': {**broad, 2: version}}
for family, space, fn in direct + children:
    if (family, space, fn) == parent:
        continue
    path = 'native_guest_game' if (family, space) == ('native_guest_actor', 'game_wire') else family
    sig = predicate(path, fn)
    assert (family, space, fn) not in leaves
    leaves[family, space, fn] = sig
    if (family, space, fn) in children:
        assert all(sig[k] == v for k,v in broad.items())
        assert actor.index(f'{family}::{space}::{fn}(') < actor.index('native_guest_actor::wire::decode(d,n)')

# OV4 additionally multiplexes disposable motion over one dedicated opcode.
# It is not a separate sibling prefix. The role decoder must not consume
# that opcode and the dispatch must try motion before role.
motion = read(headers / 'native_guest_motion_input.hpp')
ordinary_role = read(headers / 'native_guest_role.hpp')
assert 'nr::wire::prefix(d,n)&&n>=4&&d[3]==op' in motion
motion_op = value('op', motion)
bounds = re.search(r'd\[3\]<(\d+)\|\|d\[3\]>(\d+)', ordinary_role)
assert bounds and not int(bounds[1]) <= motion_op <= int(bounds[2])
assert role.index('native_guest_motion::wire::prefix(d,n)') < role.index('nr::wire::decode(d,n)')

def envelope(text, version):
    m = re.search(r"d\[0\]\s*!=\s*'([A-Z])'\s*\|\|\s*d\[1\]\s*!=\s*'([A-Z])'\s*\|\|\s*d\[2\]\s*!=\s*" + version, text)
    assert m
    return {0:ord(m[1]), 1:ord(m[2])}

# Non-prefix fallback codecs share the same probe socket.
leaf_entity = predicate('entity_probe_wire')
bootstrap = read(headers / 'dropin_bootstrap_wire.hpp')
leaves['entity'] = leaf_entity
leaves['bootstrap'] = {**envelope(bootstrap, 'version'), 2:value('version',bootstrap)}
assert 'entity_probe::wire::subscribed(d,n)' in dropin and 'entity_probe::wire::decode(d,n)' in dropin and 'wire::unpack(d,n)' in dropin
disjoint(leaves)

# Ordinary OX intentionally delegates only journal kinds to journal_wire;
# OC is the sole separate ordinary-socket dispatcher ahead of OX.
endpoint = read(src / 'endpoint.cpp')
primary = read(root / 'core/src/protocol.cpp')
legacy_journal = read(headers / 'journal_wire.hpp')
assert discover(endpoint[endpoint.index('if(p_->dropin){if(!p_->service_probe'):]) == [('companion_input','wire','prefix')]
assert endpoint.index('companion_input::wire::prefix(packet->data') < endpoint.index('decode(packet->data,packet->dataLength)')
regular = {'OX':envelope(primary,'wire_version'),'input':predicate('companion_input_wire')}
assert envelope(legacy_journal,'wire_version') == regular['OX']
assert 'journal_wire::kind(d[3]))return journal_wire::decode_packet(d,n)' in primary
disjoint(regular)
print(f'WIRE_DISPATCH_PREFIXES_OK {len(leaves)} local probe families and {len(regular)} ordinary families; OV actor/role and OX journal fallbacks')
