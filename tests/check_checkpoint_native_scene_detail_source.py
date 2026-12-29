"""Source audit only: actual native NPC detail on a distinct signed display lane."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
def read(n):return (r/n).read_text(encoding="utf-8-sig")
def ordered(s,*tokens):
    at=0
    for token in tokens:at=s.index(token,at)+len(token)
core=read("core/include/oxrmp/remote_native_scene_detail.hpp")
wire=read("net/src/checkpoint_transfer_impl.inc")
transport=read("net/src/checkpoint_native_scene_detail_impl.inc")
ep=read("net/src/checkpoint_native_scene_endpoint.inc")
source=read("net/src/checkpoint_native_scene_detail_endpoint.inc")
scan=read("adapters/openxray16/campaign_native.hpp")
bridge=read("adapters/openxray16/bridge.cpp")
perception=read("adapters/openxray16/native_npc_perception_capture.hpp")
ordered(core,"page_size=8","enum class Op","struct Frame","f.checkpoint==f.role.scope.token","f.role.op!=nr::Op::grant","names::Op::snapshot_community","combat::Op::weapon_mount_snapshot","cycles::Op::sight_snapshot","exact(f.identity->scope","row.id<=prior","combat::Domain::companion","row.engagement!=cycles::Engagement::unknown","AgentKind::stalker","return op==Op::snapshot?checkpoint_transfer::detail_channel+lane(serial):checkpoint_transfer::control_channel","static_assert(header+32","d[1]=='D'","names::wire::encode","combat::wire::encode","cycles::wire::encode","names::wire::decode","combat::wire::decode","cycles::wire::decode","canonical.size()!=n-32","census::life(image.roster,id)!=AgentLife::alive","class Mirror","bool install","image.roster->sequence!=f.scene","member(image,name.id,name.model)","image.host->actor.cm!=row.cm","p->cm!=row.cm","std::make_shared<const combat::Frame>","entries_[name.id]","bool receive","seen(f.serial)","stage(f,now)","sequence_=(std::max)(sequence_,f.serial)","bool on_scene","prune(image)","install(row->frame,*image,row->received)","fresh(","member(image,id,row.model)","combat::presentation(row.gear,age)","age+row.motion->source_age_ms")
ordered(transport,"checkpoint_scene_detail_send","grant.sign","Direction::host_to_guest","enet_packet_create(bytes.data(),bytes.size(),*flags)","service_checkpoint_native_scene_detail","rd::wire::decode","if(server)","frame->op!=rd::Op::subscribe","grant->verify(ra::Direction::guest_to_host","checkpoint_scene_host_open","frame->scene>state.scene_sequence","rs::same_grant(proof,frame->role)","state.detail_request_serial","event.peer!=remote","rd::Op::snapshot","grant->verify(ra::Direction::host_to_guest","local.detail_mirror.seen(frame->serial)","rs::follows_grant(*local.detail_subscription","rs::follows_grant(frame->role,local.acknowledged->grant)","local.detail_mirror.receive","checkpoint_scene_detail_publish","scene.roster->complete","rs::follows_grant(*state.detail_subscription","state.lane->sample.body.position","cycle_source.world==ground_generation","np::cycle_ttl_ms","rd::page_size","ni::Op::snapshot_community","nc::Op::weapon_mount_snapshot","np::Op::sight_snapshot","campaign.agent(pose.id)","a->position!=pose.cm","a->name","include_gear(pose.id,pose.model)","it->model==pose.model","np::for_recipient","checkpoint_scene_detail_send")
ordered(wire,"#include \"checkpoint_native_scene_detail_impl.inc\"","service_checkpoint_transfer(","e.peer->host!=checkpoint_socket()","remote_live_scene::wire::prefix","remote_live_scene::detail::wire::prefix","service_checkpoint_native_scene_detail","if(e.channelID!=0)")
ordered(ep,"publish_checkpoint_native_scene","ar::exact","checkpoint_scene_models=complete?models","native_combat::from_world(action)","observed->model!=host->model","observed->cm!=host->cm","observed->cm!=a->position","observed->stock.health!=a->health","checkpoint_scene_send","checkpoint_scene_detail_publish","request_checkpoint_native_scene","local.scene_mirror.fresh","local.detail_subscription","rd::Op::subscribe","local.acknowledged->grant","checkpoint_scene_detail_send","checkpoint_native_scene_view","local.detail_mirror.fresh")
ordered(source,"capture_checkpoint_native_scene_details","checkpoint_scene_host_open","checkpoint_native_scene_interests","lane->sample.body.position","observe_checkpoint_native_npc_cycles","world!=p_->ground_generation","agent_scan_verified()","checkpoint_scene_model_world!=world","np::valid(row)","p_->campaign.agent(row.id)","model->second!=row.model","np::cycle_only(row)","checkpoint_scene_cycles={world,now")
ordered(scan,"legacy_animation_scan","remote_scene&&native::capture_checkpoint_native_scene_details()","visual_overlay::observe(actor","visible_model(*obj)","visual_overlay::observe(*obj","census.commit(","native::publish_agent_scan(complete,std::move(roster))","native::publish_checkpoint_native_scene(complete&&published,models,remote_host,observed_actions,observed_death,settled_corpses,remote_host_animation,remote_host_gadgets,npc_communities)")
assert "endpoint->capture_checkpoint_native_scene_details()" in bridge
assert "endpoint->observe_checkpoint_native_npc_cycles(world,rows)" in bridge
ordered(perception,"native::checkpoint_native_scene_interests()","HostAgentSource::bind(actor)","same_birth(id,birth)","native_creature_cycle::observe","observe_stalker_parts","OXRMP_ObserveOrdinarySight","native::publish_native_npc_perception(world,rows)")
assert "detail_mirror.on_scene" in read("net/src/checkpoint_native_scene_impl.inc")
assert "OXRMP_CHECKPOINT_NATIVE_SCENE_DETAIL_PRESENT" in read("net/include/oxrmp/endpoint.hpp")
assert '#include "checkpoint_native_scene_detail_endpoint.inc"' in read("net/src/endpoint.cpp")
for forbidden in ("session->join(", "observe_agent(", "native_guest_motion::Buffer", "checkpoint_guest_frame(", "checkpoint_host_frame("):
    assert forbidden not in transport and forbidden not in source, forbidden
fixture=read("tests/native_guest_motion_input.cpp")
ordered(fixture,"rd::Frame detail_request","rd::Frame detail","npc_gear.stock.reload_phase","npc_gear.stock.weapon_mount","rd::wire::encode(detail)","rd::wire::decode(detail_bytes.data()","rd::Mirror details","nc::reload_phase_age(gear,row)","rd::Mirror crossed","crossed.receive","crossed.on_scene(parent","projection->cycles.at(1).age_ms==200","wrong_detail.gear->rows[1].cm[0]++","detail.gear->rows.clear()","crossed.on_scene({},3")
# The dedicated subtype is not a reused OY / OZ / legacy ON/OV prefix.
assert "d[1]=='D'&&d[2]==1" in core
print("CHECKPOINT_NATIVE_SCENE_DETAIL_SOURCE_OK actual stock canonical names, held mesh/attachments/mount/phase and native cycles; exact signed parent and independently staged receipt")
