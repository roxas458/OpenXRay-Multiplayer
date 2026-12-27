#!/usr/bin/env python3
from pathlib import Path
root=Path(__file__).resolve().parents[1]
def read(name):return (root/name).read_text(encoding="utf-8-sig")
codec=read("core/include/oxrmp/remote_dialogue_watch.hpp")
source=read("net/src/checkpoint_dialogue_watch_impl.inc")
channel=read("net/src/checkpoint_transfer_impl.inc")
api=read("net/src/checkpoint_dialogue_watch_endpoint.inc")
stock=read("adapters/openxray16/dialogue_native.inc")
host=read("adapters/openxray16/dialogue_runtime.hpp")
guest=read("adapters/openxray16/remote_checkpoint_scene_owner.inc")
ui=read("adapters/openxray16/dialogue_watch_display.hpp")
assert "Op:std::uint8_t {join=1,leave,withdraw,page}" in codec
assert "!f.basis&&!f.publication&&!f.total&&!f.offset&&empty(f.value)" in codec
assert "f.total<=dialogue_options_max" in codec and "static_assert(limit<=checkpoint_transfer::packet_limit)" in codec
assert "f.publication!=f.serial" in codec and "f.offset!=partial_->options.size()" in codec
assert "partial_->options.size()==total_" in codec and "current_.reset()" in codec
assert "checkpoint_watch_peer_position" in source and "lane->sample.body.position" in source
assert "cw::nearby(viewer,a->position)&&cw::nearby(leader,a->position)&&cw::nearby(viewer,leader)" in source
assert "native_agent_roster_world==ground_generation" in source and "now-native_agent_roster_sampled" in source
assert "checkpoint_dialogue_provider_current(row,now)" in source and "d.watch_visit" in source
assert "return ambiguous?std::nullopt:selected" in source and "state.key=WatchKey{value->leader,value->agent,value->visit}" in source
assert "grant->verify(ra::Direction::guest_to_host" in source and "grant->verify(ra::Direction::host_to_guest" in source
assert "packet->basis!=state.request||!state.joined" in source and "state.mirror.clear();state.skipping=true" in source
assert "!(*candidate==*state.pending)" in source and "state.pending.reset()" in source
assert "service_checkpoint_dialogue_watch" in channel and "flush_checkpoint_dialogue_watch" in channel
assert channel.index("flush_checkpoint_dialogue(peer,row")<channel.index("flush_checkpoint_dialogue_watch(peer,row")
assert "live.options!=sample.options" in api and "checkpoint_watch_host_position(now)" in api
assert "owner.scene.same(receipt->install_lifetime())" in api and "owner.socket.same(receipt->link_lifetime())" in api
assert "offer.options.size()==m_oxrmpRows.size()" in stock and "m_oxrmpRowsOverflow" in stock
assert "if(!prior)view.update(native::talk_watch({}))" in host and "else if(auto key=view.key())" in host
assert "watch_.input(key,down" in guest and "watch_.joined()&&(key==SDL_SCANCODE_E" in guest
assert "if(watch_.joined()){watch_.leave();return;}" in guest
assert "managed_dialogue_display::draw(dialogue_,watch_.joined())" in guest
assert "SDL_SCANCODE_F10" in ui and "SDL_SCANCODE_PAGEUP" in ui and "SDL_SCANCODE_PAGEDOWN" in ui
assert "submit_checkpoint_native_dialogue" not in source+api+ui
assert "Last accepted:" in ui and "state_.value=std::move(value)" in ui
assert "visit{}" in codec and "Key{value->leader,value->agent,value->visit}" in source
print("REMOTE_DIALOGUE_WATCH_SOURCE_OK complete host-native/managed choices, exact nearby signed read-only source, voluntary watch/leave, no dialogue input")
