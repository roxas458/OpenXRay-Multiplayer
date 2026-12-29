"""Static regression: actual host owns separate authenticated checkpoint listener."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
def read(n):return (r/n).read_text(encoding="utf-8-sig")
def ordered(s,*tokens):
    at=0
    for token in tokens:at=s.index(token,at)+len(token)
core=read("core/include/oxrmp/checkpoint_transfer.hpp")
wire=read("net/src/checkpoint_transfer_impl.inc")
ep=read("net/src/checkpoint_transfer_endpoint.inc")
decl=read("net/include/oxrmp/endpoint.hpp")
poll=read("net/src/endpoint.cpp")
dropin=read("net/src/dropin_impl.inc")
assert "OXRMP_CHECKPOINT_ATTACHED_LISTENER_PRESENT" in decl
ordered(wire,"ENetHost* checkpoint_listener=nullptr","struct CheckpointAttachment","lifetime::Mark owner;Profile target;bootstrap::BaselineId base;party_profile::Guid campaign","std::thread::id thread","checkpoint_attached_current()","!local_control_address","self!=1","!session","!sent_ready","!ground_open()","travel_frozen","dialogue_blocked","a.owner.alive()","a.thread!=std::this_thread::get_id()","a.generation!=ground_generation","checkpoint_same_profile(a.target,profile)","if(!dropin)return !probe_host","return probe_host&&entity_base&&a.base==*entity_base&&a.campaign==entity_campaign","checkpoint_server_active()","checkpoint_socket()","checkpoint_source_current()","checkpoint_source->native.alive()","checkpoint_source->base==checkpoint_attachment->base","checkpoint_revoke()","checkpoint_peers.clear()","checkpoint_stop_attached()","enet_host_destroy(checkpoint_listener)")
ordered(wire,"service_checkpoint_transfer(","e.peer->host!=checkpoint_socket()","checkpoint_peer_address","poll_attached_checkpoint_transfer()","checkpoint_attached_current()","budget<32","enet_host_service(checkpoint_listener","service_checkpoint_transfer(event)","flush_checkpoint_transfer","enet_host_flush(checkpoint_listener)")
attach=ep[ep.index("bool Endpoint::attach_checkpoint_transfer_listener("):ep.index("bool Endpoint::attached_checkpoint_transfer_listener(")]
ordered(attach,"!consent","p_->relay","p_->checkpoint_listener","!p_->local_control_address","!is_ready()","id()!=1","!p_->session","!p_->ground_open()","p_->dialogue_blocked","owner.alive()","bootstrap::valid_base(target,base)","if(p_->dropin)","!p_->entity_base","base==*p_->entity_base","campaign!=p_->entity_campaign","else if(p_->probe_host)","credential->role()!=ra::Role::host","!credential->durable()","credential->binding().campaign()!=campaign","CheckpointAttachment attached","ground_generation","std::this_thread::get_id()","enet_host_create(&address,bootstrap::max_managed_guests","listener->maximumPacketSize=ct::packet_limit","checkpoint_attachment.emplace","checkpoint_listener=listener.release()","checkpoint_attached_current()")
for banned in ("checkpoint_only=true","self=0","session.reset()","probe_host.emplace","observer_host_enabled","listen_impl("):
    assert banned not in attach,banned
ordered(ep,"attached_checkpoint_transfer_listener(","checkpoint_attachment->owner.same(owner)","pump_attached_checkpoint_transfer_listener(","same_retirement_origin(owner)","checkpoint_stop_attached()","poll_attached_checkpoint_transfer()","attached_checkpoint_transfer_peer_count(","checkpoint_host_grant(row)","stop_attached_checkpoint_transfer_listener(","same_retirement_origin(owner)","checkpoint_stop_attached()","publish_attached_checkpoint_transfer(","publish_checkpoint_transfer_impl(","if(owner)","attached_checkpoint_transfer_listener(*owner)","base==attached.base","campaign!=attached.campaign","native_source.same(*owner)","else if(!p_->checkpoint_only)return false")
ordered(ep,"checkpoint_native_guest_requests(","checkpoint_server_active()","checkpoint_source_current()","checkpoint_attachment->owner","approve_checkpoint_native_guest(","checkpoint_server_active()","owner.same(p_->checkpoint_attachment->owner)","checkpoint_native_host_receipts(","checkpoint_server_active()","checkpoint_attachment->owner")
assert "attachment_.alive()" in core
ordered(poll,"void Endpoint::release_transport()","checkpoint_stop_attached()","enet_host_destroy(p_->host)")
ordered(poll,"if(p_->checkpoint_only){","never ordinary/OB/OV dispatch","p_->poll_attached_checkpoint_transfer()","if(p_->dropin&&!p_->server","enet_host_service(p_->host")
assert "void invalidate_probe(){checkpoint_stop_attached();" in dropin and "void revoke_probes(){\n    checkpoint_stop_attached()" in dropin
test=read("tests/checkpoint_transfer_enet.cpp")
ordered(test,"Endpoint primary,normal,reader,legacy_probe","!primary.attach_checkpoint_transfer_listener","primary.ready()","legacy_probe.listen_dropin","!legacy_probe.attach_checkpoint_transfer_listener","normal.connect(primary_port","primary.sync_members().size()==1","primary.attach_checkpoint_transfer_listener(secondary_port,profile","!primary.stop_attached_checkpoint_transfer_listener(wrong_owner.mark())","!primary.publish_checkpoint_transfer(","primary.publish_attached_checkpoint_transfer(","reader.connect_checkpoint_transfer(secondary_port","primary.pump_attached_checkpoint_transfer_listener(attachment_owner.mark())","primary.attached_checkpoint_transfer_peer_count(attachment_owner.mark())==1","primary.sync_members()==std::vector<std::uint64_t>{normal_id}","!reader.id()&&!reader.is_ready()","!primary.enable_observer_control_host()","primary.checkpoint_native_guest_requests()","!primary.approve_checkpoint_native_guest(attached_request,attachment_owner.mark(),true)","attached_receipt.live()","attachment_owner.retire()","!attached_receipt.live()","primary.active()&&primary.is_ready()","!primary.stop_attached_checkpoint_transfer_listener(attachment_owner.mark())","primary.dialogue_barrier(true)","!primary.attached_checkpoint_transfer_listener(replacement_owner.mark())")
print("CHECKPOINT_ATTACHED_LISTENER_SOURCE_OK actual primary host ownership, strict legacy scope, separate ENet routing, owner and world fencing, ordinary session unaffected")

# Actual native title host uses a separately read-back OS socket; loopback
# guests must reach the authenticated service, never the ordinary primary
# OX/legacy Probe dispatcher. The visible configured port remains unchanged.
ordered(poll,"bool Endpoint::listen_native_menu_control(","!public_port",'listen_impl(0,profile,"127.0.0.1",false,wire_channels,false,true)',
    "native_menu_control_port()!=public_port","close();")
ordered(poll,"bool Endpoint::listen_impl(","native_control","(!port&&!native_control)",
    "enet_host_create(&address","if(native_control)","enet_socket_get_address(p_->host->socket,&bound)",
    "bound.host!=address.host","!bound.port","p_->native_control_port=bound.port")
ordered(poll,"p_->poll_attached_checkpoint_transfer()","enet_host_service(p_->host,&e,0)",
    "if(p_->native_control_port)","enet_peer_disconnect_now","enet_packet_destroy","continue;","if(p_->dropin)")
ordered(attach,"enet_host_create(&address","enet_socket_get_address(listener->socket,&bound)",
    "bound.host!=address.host","bound.port!=address.port","checkpoint_listener=listener.release()")
bridge=read("adapters/openxray16/bridge.cpp")
ordered(bridge,"menu_session::native_menu_host_requested()",'address="127.0.0.1"',"endpoint=std::make_unique<Endpoint>()",
    "endpoint->listen_native_menu_control(port,profile)","endpoint->native_menu_control_port()")
host=read("adapters/openxray16/remote_checkpoint_host.hpp")
assert 'ip.substr(0,4)=="127."' not in host
for proof in ("menu_listener_address()","menu_listener_port()","authenticated_readers()","active_guests()"):
    assert proof in host,proof
ordered(test,"Endpoint control,ordinary_intruder,misdirected,loop_reader","control.listen_native_menu_control(public_port,profile)",
    "internal_port!=public_port","control.attach_checkpoint_transfer_listener(public_port","misdirected.connect_checkpoint_transfer(internal_port",
    "loop_reader.connect_checkpoint_transfer(public_port","loop_reader.begin_checkpoint_ip_pairing","control.approve_checkpoint_ip_pairing",
    "loop_reader.authorize_checkpoint_transfer","loop_reader.received_checkpoint_transfer()->member().player()==loop_invite->member")
print("NATIVE_LOOPBACK_CHECKPOINT_SOURCE_OK owner-only ephemeral primary, separate visible exact service, same-PC OE2/OM with strict no ordinary guest admission")
