"""Source audit only: actual canonical host scene, closed authenticated read stream."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
def read(n):return (r/n).read_text(encoding="utf-8-sig")
def ordered(s,*tokens):
    at=0
    for token in tokens:at=s.index(token,at)+len(token)
core=read("core/include/oxrmp/remote_native_scene.hpp")
transport=read("net/src/checkpoint_native_scene_impl.inc")
wire=read("net/src/checkpoint_transfer_impl.inc")
ep=read("net/src/checkpoint_native_scene_endpoint.inc")
host=read("adapters/openxray16/campaign_native.hpp")
ordered(core,"enum class Op","subscribe=1,snapshot=2","struct Presentation","struct Frame","f.checkpoint==f.role.scope.token","f.role.op!=nr::Op::grant","f.roster->sequence!=f.serial","native_npc_identity::same_owner","row.id<=previous","i->second!=AgentLife::alive","static_assert(header+32","census::wire::encode","npc_scene::wire::host_encode","npc_scene::wire::encode(page)","nr::wire::decode","census::wire::decode","npc_scene::wire::host_decode","npc_scene::wire::decode","page->offset!=f.living.size()","canonical.size()!=n-32","std::equal","class Mirror","f.serial<=sequence_","follows_grant(*role_,f.role)","row.first<old.first","row.second<old.second","slots_[k].first&&!seen.test(k)","now-shown_->received")
ordered(transport,"checkpoint_scene_host_open","checkpoint_host_grant(row)","CheckpointNativePhase::active","row.pending_link->armed","checkpoint_motion_host_open","checkpoint_pending_link_open","lane.acknowledged","source_ttl","same_lifetime(lane.lease)","checkpoint_scene_guest_open","checkpoint_motion_guest_open","checkpoint_guest_grant","local.acknowledged","checkpoint_native.owner","checkpoint_link->mark()","matched_offer","checkpoint_scene_send","checkpoint_disposable_budget::room(peer,payload.size()+32,16)","grant.sign","Direction::host_to_guest","ENET_PACKET_FLAG_UNRELIABLE_FRAGMENT","service_checkpoint_native_scene","rs::wire::decode","if(server)","frame->op!=rs::Op::subscribe","Direction::guest_to_host","checkpoint_scene_host_open","rs::same_grant(lane.acknowledged->frame,frame->role)","state.scene_request_serial","event.peer!=remote","frame->op!=rs::Op::snapshot","grant->verify(ra::Direction::host_to_guest","local.scene_mirror.sequence()","rs::follows_grant(*local.scene_subscription","rs::follows_grant(frame->role,local.acknowledged->grant)","local.scene_mirror.apply")
ordered(wire,"#include \"checkpoint_native_scene_impl.inc\"","service_checkpoint_transfer(","e.peer->host!=checkpoint_socket()","remote_native_motion::wire::prefix","remote_live_scene::wire::prefix","service_checkpoint_native_scene","if(e.channelID!=0)")
ordered(ep,"publish_checkpoint_native_scene","capture_checkpoint_native_scene()","agent_scan_verified()","native_agent_roster_actual","native_agent_roster_world==p_->ground_generation","ar::source_ttl_ms","ar::exact","p_->campaign.agent(id)","a->life!=AgentLife::alive","p_->checkpoint_scene_host_open","rs::follows_grant","state.scene_sequence","rs::nearest_living(actual,lane.sample.body.position)","frame.living=std::move(nearest)","checkpoint_scene_send","request_checkpoint_native_scene","checkpoint_native_guest_receipt","owner.same(owner)","local.acknowledged->grant","checkpoint_scene_send","checkpoint_native_scene_view","checkpoint_native_guest_receipt","owner.same(owner)","scene_mirror.fresh")
ordered(host,"native::capture_checkpoint_native_scene()","legacy_render_scan||remote_scene","legacy_host_scan||remote_scene","actor.getReady()","npc_scene::capture_host","remote_host=shot","HostAgentSource::bind(actor)","visible_model(*obj)","source->reverse_matches(admitted)","census.commit(","native::publish_agent_scan(complete,std::move(roster))","native::publish_checkpoint_native_scene(complete&&published,models,remote_host,observed_actions,observed_death,settled_corpses,remote_host_animation,remote_host_gadgets)")
assert "OXRMP_CHECKPOINT_NATIVE_SCENE_PRESENT" in read("net/include/oxrmp/endpoint.hpp")
assert '#include "checkpoint_native_scene_endpoint.inc"' in read("net/src/endpoint.cpp")
assert "native::publish_checkpoint_native_scene(false,{},{});" in host
for forbidden in ("session->join(", "observe_agent(", "native_guest_motion::Buffer", "checkpoint_guest_frame(", "checkpoint_host_frame("):
    assert forbidden not in transport and forbidden not in ep, forbidden
enet=read("third_party/enet/include/enet/enet.h")
assert "ENET_PACKET_FLAG_UNRELIABLE_FRAGMENT" in enet
fixture=read("tests/native_guest_motion_input.cpp")
ordered(fixture,"rs::Frame scene_request","rs::wire::encode(scene_request)","rs::Frame scene","for(std::uint64_t id=1;id<=max_campaign_agents","rs::wire::encode(scene)","rs::wire::decode(scene_bytes.data()","rs::Mirror scene_mirror","scene_mirror.apply(scene","scene.roster->complete=false","scene_mirror.fresh","scene.roster->rows.erase","scene.roster->rows[0].second=AgentLife::dead","scene.roster->rows[0].second=AgentLife::alive")
print("CHECKPOINT_NATIVE_SCENE_SOURCE_OK attached exact signed role, atomic complete roster + native living/host, no guest scene mutation; independent lossy channel")
