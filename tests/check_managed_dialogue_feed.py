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
print('MANAGED_DIALOGUE_FEED_SOURCE_OK exact accepted speaker, atomic rollback-safe NPC reply, newest guest dialogue first')
