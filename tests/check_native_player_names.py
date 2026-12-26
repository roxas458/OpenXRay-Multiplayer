#!/usr/bin/env python3
"""Read-only native nickname scope, no stock Ready/member or arbitrary visual mapping."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
def read(path):return (r/path).read_text(encoding="utf-8")
def ordered(s,*tokens):
    at=0
    for token in tokens:at=s.index(token,at)+len(token)
core=read("core/include/oxrmp/native_player_names.hpp")
host=read("net/src/native_player_names_impl.inc")
ep=read("net/src/native_player_names_endpoint.inc")
ticket=read("adapters/openxray16/static_surface_ticket.hpp")
viewer=read("adapters/openxray16/static_surface_native.inc")
state=read("net/src/native_guest_actor_state.inc")
ordered(core,"constexpr std::size_t max_rows", "valid_nickname(f.nickname)", "r.visual==f.ack.scope.grant", "class Mirror","f.proposal!=requested.proposal","f.nickname!=requested.nickname","f.sequence<=frame_->sequence")
ordered(host,"quest_marker_host_ack(peer,p,now)", "roster.find(self)", "host_preview_actor->model", "companion_scene_bodies", "same_lifetime(body.lease)", "quest_marker_host_ack(entry.first,source,now)", "body.row.visual==other->scope.grant", "names.nickname")
assert "roster.find(body.row.visual)" not in host and "snapshot_identity(" not in host
ordered(host,"probe_scene_room(peer,bytes.size())", "send_bytes(peer,bytes)", "++stage.sequence")
ordered(host,"np::Op::subscribe", "same_ack(f->ack,*ack)", "stage.proposal", "stage.nickname", "action_guest_retained(f->ack)", "native_player_names_mirror.apply")
ordered(ep,"native_guest_role_view(verified,local,grant,owner)", "dialogue_guest_ack(now)", "same_ack(*own,*ack)", "valid_nickname(nickname)", "probe_control_room(p_->remote)", "send_bytes(p_->remote,bytes)")
ordered(ep,"native_player_name(", "dialogue_guest_ack(now)", "native_player_names_mirror.fresh", "npc_host_view(verified)", "observer_scene_view(verified)", "r.visual==visual&&r.model==model")
assert "native_player_names_request.reset();native_player_names_mirror={};" in state
assert "subscribe_native_player_names(offer_,*action_binding_,grant,owner,nickname)" in ticket
assert "subscribe_native_player_names(grant_,*owner,identity_native::desired())" in viewer
assert "case probe_scene_schedule::Stream::player_names:return flush_native_player_names" in read("net/src/dropin_impl.inc")
assert "native_player_names::wire::prefix(d,n)" in read("net/src/native_guest_actor_impl.inc")
fixture=read("tests/native_guest_party_enet.cpp")
for phrase in ('OV15 exact independent nickname and companion projection','host.identities().size()==1','OV15 departed visual cannot retain nickname','host.native_managed_player_name(*a->lease).empty()'):
    assert phrase in fixture
pure=read("tests/native_player_names.cpp")
for phrase in ('invalid.rows[1].visual=ack.scope.grant','!mirror.fresh(rename,retained','++retained.scope.grant','!mirror.fresh(request,ack,time+np::ttl)'):
    assert phrase in pure
print("NATIVE_PLAYER_NAMES_SOURCE_OK exact current role and nonauthoritative host/companion labels, local nickname only")
