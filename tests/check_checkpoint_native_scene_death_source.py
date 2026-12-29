"""Source audit only: actual finite native death/settled shell, no gameplay death command."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
def read(n):return (r/n).read_text(encoding="utf-8-sig")
def ordered(s,*tokens):
    at=0
    for token in tokens:at=s.index(token,at)+len(token)
core=read("core/include/oxrmp/remote_native_scene_death.hpp")
scene=read("core/include/oxrmp/remote_native_scene.hpp")
capture=read("adapters/openxray16/native_death_capture.hpp")
host=read("adapters/openxray16/campaign_native.hpp")
transport=read("net/src/checkpoint_native_scene_death_impl.inc")
ep=read("net/src/checkpoint_native_scene_endpoint.inc")
wire=read("net/src/checkpoint_transfer_impl.inc")
render=read("adapters/openxray16/remote_npc_display.hpp")
ordered(scene,"struct DeathPhase","p.cycle.stop","p.parts","struct NativeDeathSample","s.row.domain==native_combat::Domain::npc","s.row.stock.kind==visual_overlay::Kind::death","s.phase.cycle.clip==s.row.stock.clip","struct DeathPresentation","struct DeathProjection","std::shared_ptr<const corpse_pose::Received> corpses","std::shared_ptr<const DeathProjection> death")
ordered(core,"max_dying=6,max_corpses=3","enum class Op","struct Frame","f.checkpoint==f.role.scope.token","f.role.op!=nr::Op::grant","f.dying->op!=nc::Op::timed_snapshot","f.dying->sequence!=f.serial","f.phases.size()!=f.dying->rows.size()","used.test(key)","cp::valid(row)","used.test(key)","static_assert(header+32","d[1]=='F'","nc::wire::encode(*f.dying)","np::wire::put_cycle","cp::wire::encode(page)","nc::wire::decode","np::wire::read_cycle","cp::wire::decode","canonical.size()!=n-32","class Mirror","image.roster->sequence!=f.scene","f.dying->rows","census::life(image.roster,row.id)!=AgentLife::dead","f.corpses","census::life(image.roster,row.id)!=AgentLife::dead","settled_[campaign_agent_slot(row.id)]","bool receive","f.serial<=serial_","stage(std::move(r))","bool on_scene","receipt.received","fresh(","age>=corpse_ttl_ms","census::life(image.roster,row.id)==AgentLife::dead","known_age>=np::cycle_ttl_ms","row.id<=settled_[campaign_agent_slot(row.id)]")
ordered(capture,"state.life!=AgentLife::dead","living->g_Alive()","visual_overlay::observe","native_combat::from_world","Kind::death","resolve_local_clip","(def->flags&esmStopAtEnd)","native_creature_cycle::full_parts","parts!=all","native_creature_cycle::dominant","b->motionID!=motion","b->stop_at_end","b->timeTotal!=total","capture_cycle","phase&&!(*phase==*sampled)","NativeDeathSample sample","Clock::now()")
assert "PlayCycle(" not in capture and "UpdateTracks(" not in capture
ordered(host,"remote_death=remote_scene&&native::capture_checkpoint_native_death()","legacy_corpse_scan||remote_death","visible_model(*obj)","remote_live_scene::native_death::observe(*obj,a,id)","corpse_pose::sleeping_shell(*obj)","source->reverse_matches(admitted)","census.commit(","native::publish_agent_scan(complete,std::move(roster))","native::checkpoint_native_death_interests()","corpse_pose::source_ids","objects.net_Find(candidate.local)","corpse_pose::observe(*obj","s.corpse_settled.observe","native::publish_checkpoint_native_scene(complete&&published,models,remote_host,observed_actions,observed_death,settled_corpses,remote_host_animation,remote_host_gadgets,npc_communities)")
ordered(transport,"checkpoint_scene_death_send","grant.sign","Direction::host_to_guest","enet_packet_create(bytes.data(),bytes.size(),*flags)","service_checkpoint_native_scene_death","rd::wire::decode","if(server)","frame->op!=rd::Op::subscribe","grant->verify(ra::Direction::guest_to_host","checkpoint_scene_host_open","frame->scene>state.scene_sequence","rs::same_grant","frame->op!=rd::Op::snapshot","grant->verify(ra::Direction::host_to_guest","local.death_mirror.sequence()","local.death_mirror.receive","checkpoint_scene_death_publish","scene.roster->complete","rs::follows_grant(*state.death_subscription","state.lane->sample.body.position","cp::recipient_rows","campaign.agent(corpse.id)","a->life!=AgentLife::dead","a->position!=corpse.root_cm","campaign.agent(sample.row.id)","a->position!=sample.row.cm","now-sample.observed","nc::source_ttl_ms","rd::max_dying","nc::Op::timed_snapshot","duration_cast<std::chrono::milliseconds>(now-sample.observed)","checkpoint_scene_death_send")
ordered(wire,"#include \"checkpoint_native_scene_death_impl.inc\"","service_checkpoint_transfer(","e.peer->host!=checkpoint_socket()","remote_live_scene::wire::prefix","remote_live_scene::death::wire::prefix","service_checkpoint_native_scene_death","if(e.channelID!=0)")
ordered(ep,"checkpoint_scene_send(item.first","checkpoint_scene_death_publish","checkpoint_scene_detail_publish","request_checkpoint_native_scene","death::Op::subscribe","checkpoint_scene_death_send","checkpoint_native_scene_view","local.death_mirror.fresh")
ordered(render,"correct_remote_death_phase(","receipt.sequence<corrected_death_","const bool novel","np::advance_phase","LL_PartBlend","b->Callback","if(novel)for(auto* blend","*phase>blend->timeCurrent","corrected_death_=receipt.sequence","supports_remote_death(","row.clip!=receipt.phase.cycle.clip","motion_parts","receipt.phase.parts","np::advance_phase","void place(","supports_remote_death(*overlay,*remote_death)","play_parts(*anim,local_action_","correct_remote_death_phase(*anim,*remote_death)","anim->UpdateTracks()","correct_remote_death_phase(*anim,*remote_death)","void update_deaths(","current_life(row.id,LifePhase::dying)","remote->phases.find(row.id)","supports_remote_death(row,*phase)","e.mesh->place(pos,pose.yaw,false,Direction::forward,&row,0,nullptr,0,0,nullptr,nullptr,phase)","current_remote_death(","native_agent_roster::life(image.roster,row.id)!=AgentLife::dead","same_remote_death(","update_remote(","remote_death_=current_remote_death(*image)","observe_lifecycle(image->living,{},dying,remote_death_->corpses,true,image->roster)","update_corpses(remote_death_->corpses,created)","update_deaths(dying,created,&*remote_death_)","same_remote_death(*remote_death_,current_remote_death(*still))")
assert "OXRMP_CHECKPOINT_NATIVE_SCENE_DEATH_PRESENT" in read("net/include/oxrmp/endpoint.hpp")
assert "death_mirror.on_scene" in read("net/src/checkpoint_native_scene_impl.inc")
for forbidden in ("GE_HIT", "Hit(", "Die(", "create_actor(", "session->join("):
    assert forbidden not in transport and forbidden not in capture, forbidden
fixture=read("tests/native_guest_motion_input.cpp")
ordered(fixture,"dd::Frame death_request","dd::Frame death_frame","dd::wire::encode(death_frame)","dd::wire::decode(death_bytes.data()","dd::Mirror death_mirror","death_mirror.receive","death_mirror.on_scene","death_projection->phases.at(1).age_ms==140","stale_death->dying->rows.empty()","cp::Snapshot corpse","corpse_frame.corpses={corpse}","death_projection->corpses->rows==corpse_frame.corpses","death_projection->dying->rows.empty()","death_mirror.on_scene({},4")
# OF and OY use separate ENet lanes: a later future OF must not
# overwrite an earlier received OF before that exact parent has arrived.
ordered(core,'std::array<std::optional<Receipt>,2> pending_','bool stage(','native_npc_identity::same_owner',
        'std::find_if','std::min_element','f.scene<(*slot)->frame.scene','*slot=std::move(r)')
ordered(core,'bool on_scene','!image||!image->roster||!image->roster->complete','current_.reset();pending_={}',
        'for(auto& slot:pending_)','native_npc_identity::same_owner','slot->frame.scene>scene',
        'auto receipt=std::move(*slot);slot.reset()','receipt.frame.scene==scene','now-receipt.received',
        'install(receipt,*image)')
ordered(fixture,'dd::Mirror overlapping_death','overlapping_death.receive(death_frame',
        'overlapping_death.receive(future_corpse','overlapping_death.on_scene(exact_dead3',
        'exact_death->phases.at(1).age_ms==140','overlapping_death.on_scene(exact_dead4',
        'exact_corpse->corpses->rows==future_corpse.corpses','old_revival',
        'dd::Mirror incomplete_death','incomplete_death.on_scene({},3','dd::Mirror skipped_death')
# Independent receipt/parent oracle: no future corpse, no delayed animation
# resurrection across an incomplete image, and no new timestamp on install.
future={}
def stage(scene,serial,at):
    if scene not in future and len(future)>=2:
        if scene<min(future):return
        del future[min(future)]
    future[scene]=(serial,at)
def parent(scene,now,complete=True,owner=True):
    if not complete or not owner:future.clear();return None
    match=None
    for generation in list(future):
        if generation<=scene:
            serial,received=future.pop(generation)
            if generation==scene and now-received<1200:match=(serial,now-received)
    return match
stage(3,1,100);stage(4,2,150)
assert parent(3,200)==(1,100) and parent(4,400)==(2,250)
stage(3,1,100);stage(4,2,150)
assert parent(3,200,complete=False) is None and parent(4,400) is None
stage(3,1,100);stage(4,2,150);stage(5,3,160)
assert parent(3,200) is None and parent(4,400)==(2,250)
assert parent(5,1400) is None # expired actual receipt, never new age
stage(3,1,100);stage(4,2,150)
assert parent(4,400)==(2,250) and not future # skip exact older parent
stage(5,3,410);assert parent(4,420,owner=False) is None and not future
print("CHECKPOINT_NATIVE_SCENE_DEATH_SOURCE_OK actual complete canonical death blend/phase + sleeping corpse rig, closed signed OF and terminal life fence, no gameplay death")
