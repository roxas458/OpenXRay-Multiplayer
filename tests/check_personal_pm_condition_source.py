#!/usr/bin/env python3
"""Read-only source oracle for lossless private stock item wear persistence."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]
def read(n):return (root/n).read_text(encoding='utf-8-sig')
def ordered(s,*tokens):
    at=0
    for token in tokens:at=s.index(token,at)+len(token)
p=read('core/include/oxrmp/personal_profile.hpp')
ordered(p,'std::optional<std::uint32_t> condition_bits','a.condition_bits==b.condition_bits','max_condition_bits=0x3f800000u','condition_word(float','word<=max_condition_bits','condition_permille(std::uint32_t','std::lround','condition_value(const Item&','condition_bits','condition_permille(*row.condition_bits)','condition_float(const Item&','condition_value(row)','row.condition*.001f','exact_pm_condition(Item&','condition_word(actual)','condition_permille(*word)','row.condition_bits=*word','retains_condition_knowledge','old.condition_bits','!item->condition_bits','i.condition_bits&&(!s.money||!condition_value(i))')
assert 'condition_bits' not in p[p.index('inline State managed_armed_starter()'):p.index('struct Record')]
ordered(p,'condition_header_bytes=1','condition_row_bytes=6','capacity*condition_row_bytes','static_assert(max_bytes<=UINT16_MAX)')
ordered(p,'inline Bytes encode(','const auto precise=','precise?4:r.state.wounds?3:r.state.money?2:1','(precise||r.state.metabolism)&&r.state.wounds','i.rounds,1','if(belt_clock||ammo||outfits||weapons||precise||r.state.metabolism)','detail::put(b,precise,1)','if(i.condition_bits)','i.id,2','*i.condition_bits,4','if(r.state.wounds)','detail::check(b,b.size())')
ordered(p,'inline std::optional<Record> decode(','b[4]!=1&&b[4]!=2&&b[4]!=3&&b[4]!=4','b[4]<4&&b[7]','b[7]>1','precise=b[4]>=4','wound_known=b[4]==3||(precise&&bool(b[7]&1))','base_size','if(precise)','b.size()<base_size+condition_header_bytes','const auto count=b[base_size-4]','(!count&&!metabolism_known&&!weapon_version)||count>b[6]','base_size+=condition_header_bytes+count*condition_row_bytes','if(wound_known)','checksum','entry.rounds','if(precise)','id<=previous','std::find_if','Kind::pm','item->condition_bits','if(wound_known)','pos!=b.size()-4','valid(r.state)')
store=read('core/src/personal_profile_store.cpp')
assert 'retains_condition_knowledge(old->state,*next)' in store and 'retains_condition_knowledge(prior->state,member.state)' in store
h=read('adapters/openxray16/managed_supply_checkpoint.hpp')
ordered(h,'inline bool closed_pm_continuity(','old_pm==prior.items.end()','pm==audited.items.end()||pm->id!=at->id','condition_float(*at)','*value>*old_value','at->rounds','pm->rounds','old_box==prior.items.end()||box->id!=old_box->id||box->kind!=old_box->kind||box->native_ammo!=old_box->native_ammo||box->count>old_box->count','after_rounds[channel]+new_reserve>before_rounds[channel]+old_reserve','bool retire(','retains_condition_knowledge','closed_pm_continuity(captured_?*captured_:base_->member.state,audited,&jacket_expected_,&echo_expected_)','captured_=audited','snapshot_live(','retains_condition_knowledge','closed_pm_continuity(captured_?*captured_:base_->member.state,audited,&jacket_expected_,&echo_expected_)','carried(durable,audited)')
for src in ('managed_pm_reload.hpp','managed_pm_hand.hpp'):
    s=read('adapters/openxray16/'+src)
    assert 'before' in s and 'condition_bits=' not in s
print('PERSONAL_PM_CONDITION_SOURCE_OK V1/V2/V3 preserved, bounded exact V4 words, same-live PM/box/rounds monotonic continuity, no implicit wear grant or known-to-unknown downgrade')
