#!/usr/bin/env python3
"""Read-only guard for exact accepted dialogue speech and display identity."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
def read(p):return (r/p).read_text(encoding='utf-8-sig')
feed=read('adapters/openxray16/dialogue_feed.hpp')
hud=read('adapters/openxray16/dialogue_hud.hpp')
provider=read('adapters/openxray16/typed_stock_native.inc')
names=read('net/src/native_player_names_endpoint.inc')
endpoint=read('net/include/oxrmp/endpoint.hpp')
display=read('adapters/openxray16/managed_dialogue_display.hpp')
assert 'std::string npc_reply;' in feed,'NPC reply must share accepted speech lifetime'
assert 'dialogue_speaker_name(const native_guest_dialogue::Event&' in endpoint
proof=names[names.index('Endpoint::dialogue_speaker_name('):]
for token in ('nd::valid(event)','event.speaker==','event.ack.scope.token','nr::follows(event.ack.scope,ack->scope)','event.ack.solved.role==ack->solved.role','event.ack.sequence<=ack->sequence','native_managed_player_name('):
    assert token in proof, token
host=provider[provider.index('for(auto& line:endpoint.take_native_guest_dialogue_events())'):]
assert 'endpoint.dialogue_speaker_name(line)' in host
assert 'line.selected,false,line.npc_reply' in host
assert 'dialogue_hud::push(line.contact.npc' not in host
assert 's.npc_reply' in hud and 's.speech={}' in hud
assert 'panel.lines().rbegin()' in display and 'panel.lines().rend()' in display
# The authenticated remote listener is not the old Probe server. Its own
# accepted source ACK (not the substituted recipient ACK) carries the
# exact owner whose current signed name can be borrowed.
checkpoint=read('net/src/checkpoint_native_dialogue_endpoint.inc').split('Endpoint::checkpoint_dialogue_speaker_name(')[1]
assert 'checkpoint_dialogue_speaker_name(const native_guest_dialogue::Event&' in endpoint
for token in ('p_->checkpoint_attached_current()','p_->checkpoint_source_current()','nd::valid(event)',
    'event.speaker!=event.ack.scope.token.peer','p_->checkpoint_peers','item.first->host!=p_->checkpoint_listener',
    'ENET_PEER_STATE_CONNECTED','lease.alive()','event.speaker!=lease.peer()','event.ack.scope.token==lease.offer().token',
    'checkpoint_dialogue_host_ack(row,now)','nr::follows(event.ack.scope,ack->scope)',
    'event.ack.solved.role!=ack->solved.role','event.ack.sequence>ack->sequence','event.ack.solved.step>ack->solved.step',
    'if(matched)return {}','row.control.party_subscription','pn::valid(*own)','pn::follows(own->ack,event.ack)',
    '!own->nickname.empty()','valid_nickname(own->nickname)','checkpoint_native_member_slot(lease,lane.member)'):
    assert token in checkpoint,token
assert 'p_->probes' not in checkpoint and 'p_->server' not in checkpoint
remote=provider.split('for(auto& line:endpoint.take_checkpoint_native_dialogue_host_events())')[1]
assert 'endpoint.checkpoint_dialogue_speaker_name(line)' in remote and 'line.selected,false,line.npc_reply' in remote
source=read('net/src/checkpoint_native_dialogue_impl.inc')
assert source.index('checkpoint_dialogue_host_events.push_back(event)')<source.index('event.ack=*recipient')
print('MANAGED_DIALOGUE_FEED_SOURCE_OK exact accepted speaker, atomic rollback-safe NPC reply, newest guest dialogue first')
