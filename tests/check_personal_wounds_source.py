#!/usr/bin/env python3
"""Read-only source oracle: dormant wound persistence, not native wound gameplay."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]
def read(n):return (root/n).read_text(encoding='utf-8-sig')
def ordered(s,*tokens):
    at=0
    for token in tokens:at=s.index(token,at)+len(token)
def between(s,a,b):return s[s.index(a):s.index(b,s.index(a))]
w=read('core/include/oxrmp/managed_wound.hpp')
ordered(w,'hit_types=12','max_rows=64','max_bones=64','max_size_bits=0x41200000u','is_iec559','bits(float','value(std::uint32_t','struct Row','size_bits','struct Snapshot','bool bleeding','bool valid(const Snapshot&','rows.size()>max_rows','row.bone>=max_bones','seen[row.bone]','word>max_size_bits','any|=word!=0','if(!any)')
p=read('core/include/oxrmp/personal_profile.hpp')
ordered(p,'std::optional<managed_wound::Snapshot> wounds','a.wounds==b.wounds','retains_wound_knowledge','!before.wounds||after.wounds.has_value()','s.wounds&&(!s.money||!managed_wound::valid(*s.wounds))')
assert '.wounds' not in between(p,'inline State managed_starter()','struct Record')
ordered(p,'wound_header_bytes=2','wound_row_bytes=1+4*managed_wound::hit_types','managed_wound::max_rows*wound_row_bytes','static_assert(max_bytes<=UINT16_MAX)')
enc=between(p,'inline Bytes encode(','inline std::optional<Record> decode(')
ordered(enc,'!valid(r.state)','precise?4:r.state.wounds?3:r.state.money?2:1','if(r.state.money)','i.condition,2','i.rounds,1','if(r.state.wounds)','wounds->rows.size()','wounds->bleeding','row.bone','row.size_bits','detail::check(b,b.size())')
dec=p[p.index('inline std::optional<Record> decode('):]
ordered(dec,'b.size()<fixed_bytes','b[4]!=1&&b[4]!=2&&b[4]!=3&&b[4]!=4','b[7]','known=b[4]>=2','wound_known=b[4]==3||(precise&&bool(b[7]&1))','base_size','b.size()<base_size+wound_header_bytes','wound_pos=base_size-4','rows>managed_wound::max_rows','b[wound_pos+1]>1','b.size()!=base_size+wound_header_bytes+rows*wound_row_bytes','checksum','if(known)r.state.money','entry.rounds','if(wound_known)','wound.rows.reserve','r.state.wounds=std::move(wound)','pos!=b.size()-4','valid(r.state)')
store=read('core/src/personal_profile_store.cpp')
assert 'retains_wound_knowledge(old->state,*next)' in store and 'retains_wound_knowledge(prior->state,member.state)' in store
assert 'group_row+max_bytes' in store and 'row.size()>max_bytes' in store and 'n>max_bytes' in store
handoff=read('adapters/openxray16/managed_supply_checkpoint.hpp')
ordered(handoff,'bool retire(','retains_wound_knowledge','captured_=audited','snapshot_live(','retains_wound_knowledge','durable.member.expected_revision,audited')
legacy=read('adapters/openxray16/pending_inventory_activation.hpp')
assert 'state.wounds' in between(legacy,'inline bool legacy_state(','inline bool exact_group(')
assert 'next.wounds=profile->state.wounds;' in read('core/include/oxrmp/personal_apply.hpp')
assert 'retains_wound_knowledge(source.state,audited)' in read('adapters/openxray16/live_inventory_capture.hpp')
print('PERSONAL_WOUNDS_SOURCE_OK V1/V2 unknown, bounded ordered V3 bits, no known-to-unknown downgrade; no native wound action enabled')
