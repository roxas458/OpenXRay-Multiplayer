#!/usr/bin/env python3
"""Independent authored remote packet families must not shadow one another."""
from pathlib import Path
import re
r=Path(__file__).resolve().parents[1]
headers=r/'core/include/oxrmp'
impl=(r/'net/src/checkpoint_transfer_impl.inc').read_text()
def family(s):
    ns=re.search(r'namespace\s+oxrmp::(remote[\w:]*)\s*\{',s)
    prefix=re.search(r'inline bool prefix\([^)]*\)\s*\{([^}]+)\}',s)
    if not ns or not prefix:return None
    body=prefix.group(1)
    a=re.search(r"\b\w+\[0\]\s*==\s*'([A-Z])'",body)
    b=re.search(r"\b\w+\[1\]\s*==\s*'([A-Z])'",body)
    assert a and b,ns.group(1)
    return ns.group(1),a.group(1)+b.group(1)
families={}
prefixes={}
for path in sorted(headers.glob('remote*.hpp')):
    parsed=family(path.read_text())
    if not parsed:continue
    space,prefix=parsed
    assert prefix not in prefixes,f"remote frames shadow one another: {prefix}: {prefixes[prefix]} and {path.name}"
    assert space not in families,space
    families[space]=path.name
    prefixes[prefix]=path.name
dispatch=re.findall(r'if\((remote[\w:]*)::wire::prefix\(packet->data,packet->dataLength\)\)',impl)
assert len(dispatch)==len(set(dispatch)),'duplicate dispatcher'
assert set(dispatch)==set(families),(set(dispatch)-set(families),set(families)-set(dispatch))
# Authentication and checkpoint metadata are dispatched AFTER the feature
# lanes and their prefix implementations aren't both in remote*.hpp. An
# overlapping prefix would silently divert legitimate preflight packets.
def reserved_source(path):
    s=(r/path).read_text()
    m=re.search(r'bool prefix\([^)]*\)(?:noexcept)?\s*\{([^}]+)\}',s)
    assert m, path
    a,b=(re.search(rf"\b\w+\[{i}\]\s*==\s*'([A-Z])'",m.group(1)).group(1) for i in (0,1))
    return a+b
reserved = {reserved_source(path) for path in (
    'core/src/remote_member_auth.cpp', 'core/include/oxrmp/checkpoint_transfer.hpp',
    'core/include/oxrmp/observer_control.hpp')}
assert not (reserved & prefixes.keys()), f"remote feature lane shadows handshake/control family: {reserved & prefixes.keys()}"
assert prefixes['QM']=='remote_native_markers.hpp' and prefixes['OH']=='remote_native_bag.hpp'
print(f'REMOTE_TYPED_PACKET_PREFIXES_OK {len(dispatch)} exact independent remote packet families, no prefix shadowing')
