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
ordered(transport,"checkpoint_scene_host_open","checkpoint_host_grant(row)","CheckpointNativePhase::active","row.pending_link->armed","checkpoint_motion_host_open","checkpoint_pending_link_open","lane.acknowledged","source_ttl","same_lifetime(lane.lease)","checkpoint_scene_guest_open","checkpoint_motion_guest_open","checkpoint_guest_grant","local.acknowledged","checkpoint_native.owner","checkpoint_link->mark()","matched_offer","checkpoint_scene_send","checkpoint_disposable_budget::display_flags(peer,rs::channel(frame.op),payload.size()+32,16)","grant.sign","Direction::host_to_guest","enet_packet_create(bytes.data(),bytes.size(),*flags)","service_checkpoint_native_scene","rs::wire::decode","if(server)","frame->op!=rs::Op::subscribe","Direction::guest_to_host","checkpoint_scene_host_open","rs::same_grant(lane.acknowledged->frame,frame->role)","state.scene_request_serial","event.peer!=remote","frame->op!=rs::Op::snapshot","grant->verify(ra::Direction::host_to_guest","local.scene_mirror.sequence()","rs::follows_grant(*local.scene_subscription","rs::follows_grant(frame->role,local.acknowledged->grant)","local.scene_mirror.apply")
ordered(wire,"#include \"checkpoint_native_scene_impl.inc\"","service_checkpoint_transfer(","e.peer->host!=checkpoint_socket()","remote_native_motion::wire::prefix","remote_live_scene::wire::prefix","service_checkpoint_native_scene","if(e.channelID!=0)")
ordered(ep,"publish_checkpoint_native_scene","capture_checkpoint_native_scene()","agent_scan_verified()","native_agent_roster_actual","native_agent_roster_world==p_->ground_generation","ar::source_ttl_ms","ar::exact","p_->campaign.agent(id)","a->life!=AgentLife::alive","p_->checkpoint_scene_host_open","rs::follows_grant","state.scene_sequence","rs::nearest_living(actual,lane.sample.body.position)","frame.living=std::move(nearest)","checkpoint_scene_send","request_checkpoint_native_scene","checkpoint_native_guest_receipt","owner.same(owner)","local.acknowledged->grant","checkpoint_scene_send","checkpoint_native_scene_view","checkpoint_native_guest_receipt","owner.same(owner)","scene_mirror.fresh")
ordered(host,"native::capture_checkpoint_native_scene()","legacy_render_scan||remote_scene","legacy_host_scan||remote_scene","actor.getReady()","npc_scene::capture_host","remote_host=shot","HostAgentSource::bind(actor)","visible_model(*obj)","source->reverse_matches(admitted)","census.commit(","native::publish_agent_scan(complete,std::move(roster))","native::publish_checkpoint_native_scene(complete&&published,models,remote_host,observed_actions,observed_death,settled_corpses,remote_host_animation,remote_host_gadgets,npc_communities)")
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

# A retransmitted native motion ACK may be classified stale (no role update).
# Its immediately following signed visual read must be a no-op, not the
# checkpoint_drop() path. No new proof or subscription can emerge here.
helper=transport.split('static bool checkpoint_scene_read_retry(',1)[1].split('bool checkpoint_scene_send(',1)[0]
ordered(helper,'const CheckpointMotionHostLane& lane','!lane.acknowledged','requested.op!=nr::Op::grant',
        'auto ack=requested;ack.op=nr::Op::acknowledge','rm::classify_ack(ack,lane.scope,lane.solved,',
        'lane.first_issued_sequence,lane.feedback_sequence','lane.acknowledged->frame.sequence,lane.issued,now)',
        '.kind==rm::AckDisposition::stale')
for denied in ('lane.ack_at=', 'lane.acknowledged=', 'grant.sign', 'send_bytes(', 'subscribe('):
    assert denied not in helper,denied
for kind,handler,installed in [
    ('scene','service_checkpoint_native_scene','state.scene_request_serial'),
    ('scene_detail','service_checkpoint_native_scene_detail','state.detail_request_serial'),
    ('scene_death','service_checkpoint_native_scene_death','state.death_request_serial'),
    ('party','service_checkpoint_native_party','state.party_request_serial'),
    ('weather','service_checkpoint_native_weather','state.weather_request_serial'),
    ('artifacts','service_checkpoint_artifacts','state.artifact_request_serial')
]:
    server=read('net/src/checkpoint_native_'+kind+'_impl.inc').split('bool '+handler+'(',1)[1].split('if(event.peer!=remote',1)[0]
    ordered(server,'if(server)','::Op::subscribe','checkpoint_host_grant(row)','frame->request!=row.native.request_serial',
            'grant->verify(','checkpoint_scene_host_open(row,now)','!','::same_grant(','return checkpoint_scene_read_retry(',
            'frame->role,now);',installed)
    if kind in ('scene_detail','scene_death'):
        ordered(server,'frame->scene>state.scene_sequence','!rs::follows_grant(*state.scene_subscription,frame->role)',
                'return false','return checkpoint_scene_read_retry(')
print('CHECKPOINT_SCENE_LATE_READ_SOURCE_OK six display subscriptions, exact retained motion classification and no stale state install')
# The same actual classify_ack fixture covers a reliable reply arriving at
# the first expired instant, duplicate prior confirmation, overwritten
# ordinal, newer live receipt and a changed owner. These C++ rows run only
# in a separately authorized build; this source pass does not execute them.
ordered(fixture,'brief reliable HOL stalls','ack_receive=ack_epoch+std::chrono::milliseconds(950)',
        'rm::classify_ack(actual_ack','AckDisposition::stale','AckDisposition::fresh',
        '105,retained,ack_receive).kind==rm::AckDisposition::stale',
        'forged_ack.scope.identity.birth','classify_ack(overwritten','AckDisposition::stale',
        'future.sequence=112','AckDisposition::invalid')
