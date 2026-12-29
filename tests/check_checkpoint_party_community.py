#!/usr/bin/env python3
"""Checkpoint-only original player faction observation and hover proof."""
from pathlib import Path
import sys
ROOT=Path(__file__).resolve().parents[1]; ENGINE=Path(sys.argv[1])
def read(p):return (ROOT/p).read_text(encoding='utf-8-sig')
def ordered(s,*tokens):
    p=0
    for token in tokens:
        q=s.find(token,p);assert q>=0,token;p=q+len(token)
codec=read('core/include/oxrmp/native_player_names.hpp')
assert 'snapshot_community=3' in codec,'checkpoint-only native player faction op absent'
assert 'community_row_header=row_header+8' in codec and 'static_assert(limit<1200' in codec
assert 'f.op==Op::snapshot&&r.community' in codec and 'f.op==Op::snapshot_community' in codec
assert 'if(f.op==Op::snapshot_community)row.community=r.get(8)' in codec
assert 'f.op!=Op::snapshot||' in codec.split('class Mirror')[1]
party=read('core/include/oxrmp/remote_native_party.hpp')
assert 'pn::wire::community_row_header+pn::name_limit' in party and 'limit=1199' in party
assert 'f.names->op!=pn::Op::snapshot&&f.names->op!=pn::Op::snapshot_community' in party
capture=read('adapters/openxray16/npc_community_native.hpp')
ordered(capture,'capture_owner(','CharacterInfo().Community().index()','CHARACTER_COMMUNITY::GetByIndex(index,true)','local.id!=native->id.c_str()','capture_actor(','g_pGameLevel','&actor==g_actor','Level().Objects.net_Find(actor.ID())!=&actor','OXRMP_ExactHostParticipant(&actor)','capture_owner(static_cast<const CInventoryOwner&>(actor)')
ordered(capture,'PartyCommunity','same_lifetime','role.same','step','Device.dwFrame')
source=read('adapters/openxray16/native_combat_capture.hpp')
assert 'party_communities' not in source.split('inline void update()noexcept{',1)[1]
assert source.count('npc_community_native::publish_party(std::move(party_communities))')==1
ordered(source,'publish_remote_party(','clear_party()','installed_catalogue()','host_community','visit_visuals(','actor.ID()!=pose.id','capture_actor(actor','party_communities.emplace_back','source.community=community','if(!current)rows.clear()','publish_party(','publish_checkpoint_native_party(current,rows,host_model,nickname,host_community)')
endpoint=read('net/src/checkpoint_native_party_endpoint.inc')
ordered(endpoint,'publish_checkpoint_native_party(','rp::valid(source)','p_->checkpoint_remote_peer(source.lease)','row->native.owner.same(source.role)','source.solved.solved.step<lane.solved.step','source.community','pn::Op::snapshot_community','actual_host_community','visual.community','rp::valid(frame)')
visual=read('adapters/openxray16/remote_npc_display.hpp')
ordered(visual,'collide::rqtStatic','aimed_name_=player_name','aimed_community_=player_community','draw_npc_name','npc_community_native::label(aimed_community_,ru)','line(name)','line(role_line)')
assert 'native_player_names::match(p.names,visual,model)' in visual
assert 'npc_community_native::party_community(lease,role,step)' in read('adapters/openxray16/runtime_impl.hpp')
assert 'npc_community_native::label(actual.community,ru)' in read('adapters/openxray16/peer_label_native.hpp')
stock=(ENGINE/'src/xrGame/InventoryOwner.cpp').read_text(encoding='utf-8-sig');assert 'm_pCharacterInfo(xr_new<CCharacterInfo>())' in stock
stock=(ENGINE/'src/xrGame/HUDTarget.cpp').read_text(encoding='utf-8-sig');assert 'CharacterInfo().Community().id()' in stock
print('CHECKPOINT_PARTY_COMMUNITY_SOURCE_OK actual signed stock player faction, exact same-frame local lease and rendered model, bounded optional OG metadata')
