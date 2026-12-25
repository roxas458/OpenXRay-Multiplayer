#!/usr/bin/env python3
"""Read-only mutual exclusion audit for original guest dialogue and self-actions."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]
def read(p):return (root/p).read_text(encoding='utf-8-sig')
def ordered(s,*tokens):
    pos=0
    for token in tokens:pos=s.index(token,pos)+len(token)
d=read('net/src/native_guest_dialogue_impl.inc');end=read('net/src/native_guest_dialogue_endpoint.inc')
a=read('net/src/native_guest_action_impl.inc');ae=read('net/src/native_guest_action_endpoint.inc')
stage=read('net/src/dropin_impl.inc')
assert 'recovery{}' in stage[stage.index('struct ActionStage'):stage.index('struct VisualSceneStage')]
assert 'dialogue_inventory_blocks_guest()const' in d and 'native_guest_action_outstanding' in d and 'native_guest_action_response->value.status==na::Status::recovery' in d
assert 'dialogue_inventory_block_host(const Probe& p)const' in d and 'a.recovery' in d and 'a.deferred' in d and 'a.response&&a.response->first' in d
assert 'current->status==nd::Status::recovery||p_->dialogue_inventory_blocks_guest()' in end
ordered(d,'req->verb==nd::Verb::subscribe','stage.seen=req->ordinal','dialogue_inventory_block_host(p)','stage.current.status==nd::Status::recovery||inventory','stage.response=std::make_pair(req->ordinal,stage.current);return true;','stage.pending=*req')
ordered(end,'dialogue_expire(row.second,now)','const auto& pending=*d.pending','dialogue_inventory_block_host(row.second)','d.current.status==nd::Status::recovery||inventory','d.response=std::make_pair(pending.ordinal,d.current);d.pending.reset();return false;','request=*d.pending')
assert 'action_dialogue_blocks_guest()const' in a and 'native_guest_dialogue_outstanding' in a and 'nd::has_offer(native_guest_dialogue_reply->value.status)' in a
assert 'action_dialogue_blocks_host(const Probe& p)const' in a and 'd.deferred' in a and 'd.current.status==nd::Status::recovery' in a
assert 'p_->action_dialogue_blocks_guest()' in ae and 'p_->action_dialogue_blocks_host(row.second)' in ae
assert 'a.recovery=a.recovery||' in ae
panel=read('adapters/openxray16/managed_dialogue_panel.hpp')
assert panel.count('view_->status==nd::Status::recovery')==2
display=read('adapters/openxray16/managed_dialogue_display.hpp')
ordered(display,'if(status==native_guest_dialogue::Status::recovery)','Do not retry the dialogue.','else{','E: talk to nearby NPC')
fixture=read('tests/native_guest_role_enet.cpp')
assert 'R still in flight, no stale E' in fixture and 'E outstanding, no native T' in fixture and 'T after exact closed dialogue' in fixture
assert 'terminal dialogue receipt' in fixture
quest=read('tests/typed_stock_quest.cpp')
assert 'personal::managed_armed_starter()' in quest and 'managed_supply::reload::project' in quest and quest.count('managed_supply::hand::project')>=2
print('DIALOGUE_INVENTORY_SERIALIZATION_SOURCE_OK exact mutually exclusive lanes, typed closed/recovery receipts, first-armed R/T/Y stale snapshot')
