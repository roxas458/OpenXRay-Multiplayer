"""Actual Registry/Runtime managed host bootstrap wiring; no fake role grant."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]
frame=(root/'adapters/openxray16/native_guest_managed_frame.inc').read_text()
registry=(root/'adapters/openxray16/native_guest_registry.hpp').read_text()
runtime=(root/'adapters/openxray16/native_guest_host_runtime.hpp').read_text()
pending=(root/'adapters/openxray16/pending_resident_actor.hpp').read_text()
body=(root/'adapters/openxray16/native_host_body_owner.inc').read_text()
handoff=(root/'adapters/openxray16/native_guest_seed_gate.hpp').read_text()
display=(root/'adapters/openxray16/pending_resident_render.hpp').read_text()
slots=(root/'adapters/openxray16/pending_resident_display.hpp').read_text()
def ordered(source,*seams):
    # Every seam must exist and execute after the previous one in its owner.
    at=0
    for seam in seams:
        at=source.index(seam,at)+len(seam)
start=frame[frame.index('bool begin_managed('):frame.index('bool frame_managed(')]
assert start.index('claim_managed(')<start.index('managed_hooks_.begin(')<start.index('activate_body(role)')<start.index('controller.open(')<start.index('controller.drive(')
assert 'ManagedEvidence(scope,role,*controller,owner_current,witness,{},motion)' in start
active=frame[frame.index('bool frame_managed('):frame.index('bool close_managed_participant(')]
ordered(active,'body_native_exact(current_step)','controller.observe(','observe_body(*solved)',
        'actual->step!=solved->step','!(actual->body==solved->body)','actual->pitch!=solved->pitch',
        'actor->apply(','managed_hooks_.feedback(','actual->rig','verify(h,lease,binding)',
        'publish_guest_actor(','publish_solved_body_observation(','controller.drive(','body_native_exact(still)')
assert 'advanced!=bool(solved)' in active and 'solved->step!=current_step' in active and 'still!=current_step' in active
# A native terminal sample must never proceed through alive-only animation,
# feedback or a new movement grant.
life=frame[frame.index('bool sample_managed_life('):frame.index('bool frame_managed(')]
ordered(life,'auto confirmed=','r->actor->set_health(0.f)','party_rollback::managed_death(edge)','return false;',
        'if(!before_alive)return terminal_ack(before)','observe_wound_step(*r,current_step)','native_life.observe_wound_clock(',
        'return confirmed(*edge)','if(!after_alive)return terminal_ack(after)','consume_managed_damage(','apply_static_impact(m.damage_armed','native_life.observe(','return confirmed(*edge)')
ordered(active,'body_native_exact(current_step)','sample_managed_life(r,lease,binding,current_step)','managed_medkit_step(','controller.observe(')
write=registry[registry.index('bool managed_checkpoint_clear()'):registry.index('bool close_managed(',registry.index('bool managed_checkpoint_clear()'))]
ordered(write,'frame_active_','verify(h,lease,binding)','body_native_exact(step)','sample_managed_life(r,lease,binding,step)','projectiles.pending()','zones.pending()','medkit.active()','guest_motion::living_health(','r->actor->set_health(*hp*.001f)')
# An equal solver step cannot prove that the *game* clock stayed put.
# A native clock advance or rewind (e.g. original script time jump) after
# that step must not become a new private bag checkpoint or a retired bag.
clock_clear=registry[registry.index('bool checkpoint_clock_clear('):registry.index('bool managed_checkpoint_clear()')]
ordered(clock_clear,'if(!r.managed||!r.participant)return false;','if(!r.managed->wound_known)return true;', 'r.participant->wound_clock_current(step)')
# sample_managed_life already reborrowed the real native body. The clock
# query itself must not re-enter anchor() / the virtual stock can_save()
# callbacks a second time merely to read the same consumed clock.
assert 'p.anchor()' not in clock_clear and 'body_native_exact(' not in clock_clear
native_clock=(root/'adapters/openxray16/managed_wound_native.inc').read_text()
exact_read=native_clock[native_clock.index('bool HostParticipant::wound_clock_current('):native_clock.index('bool HostParticipant::damage_wound_owner(')]
ordered(exact_read,'checkpoint_blocked()','wound_clock_step_','scope_.active()', 'registry_.alive()', 'row_.alive()', 'client_.alive()', 'dynamic_cast<CLevel*>(g_pGameLevel)', 'level==scope_.scene', 'level->Server==scope_.server','managed_clock_change::current_step(wound_clock_step_,wound_clock_game_,step,level->GetGameTime())')
assert 'auto* level=anchor()' not in exact_read and '->can_save()' not in exact_read
ordered(write,'sample_managed_life(r,lease,binding,step)','checkpoint_clock_clear(*r,step)','r->actor->set_health','checkpoint_managed_ruck(h,lease,binding,step)')
assert 'checkpoint_wounds(*r,step)' not in write # managed full capture once, not duplicate condition probes
ruck=(root/'adapters/openxray16/managed_ruck_registry.inc').read_text()
proof=ruck[ruck.index('bool checkpoint_managed_ruck('):ruck.index('bool retire_ruck(')]
ordered(proof,'find(h)','!r->managed->ruck','!pending_inventory::managed_requested()','checkpoint_wounds(*r,step)','const auto owner=', 'checkpoint_resources_clear()', 'complete_supply_scene(', 'bag->capture(', 'pending_inventory::checkpoint_managed(', 'checkpoint_clock_clear(')
assert proof.count('bag->capture(')==1
resources=(root/'adapters/openxray16/native_host_resources.inc').read_text()
clear=resources[resources.index('bool HostParticipant::checkpoint_resources_clear()'):resources.index('bool HostParticipant::return_original_jacket_skin()')]
assert 'resource_busy_' in clear and 'retained_jacket_skin' in clear and 'GetOutfit()' in clear and 'anchor()' not in clear and 'can_save()' not in clear
custody_runtime=(root/'adapters/openxray16/pending_inventory_native.inc').read_text()
preflight=custody_runtime[custody_runtime.index('bool checkpoint_managed('):custody_runtime.index('void abandon(lifetime::Mark owner)')]
ordered(preflight,'custody_.owns(owner)','current_anchor()', 'matches_offer(', 'managed_source(', 'custody_.snapshot_live(', 'current_anchor()', 'equal(*a,*now)')
assert 'view_(' not in preflight # no nested managed callback or second native capture
assert 'managed_checkpoint_faulted()' in custody_runtime and 'managed_failed_load_.store(load?load:UINT64_MAX,std::memory_order_release)' in custody_runtime
assert 'return failed==UINT64_MAX?!load:failed&&(!load||load<=failed);' in custody_runtime
shutdown=custody_runtime[custody_runtime.index('void shutdown(){'):custody_runtime.index('Runtime& runtime()')]
assert 'managed_failed_load_.store(' not in shutdown # actual completed native load, not early shutdown request


close_clock=frame[frame.index('bool close_managed_participant('):]
ordered(close_clock,'sample_managed_life(&r,r.lease,r.member,step)','else if(!checkpoint_clock_clear(r,step))','m.wound_capture_fault=true','party_rollback::managed_condition_fault(','m.closing=true','retire_ruck(r)')
rollback=(root/'adapters/openxray16/party_rollback_runtime.inc').read_text()
writer_guard=rollback[rollback.index('static bool native_checkpoint_inputs_blocked('):rollback.index('bool native_custody_clear()')]
ordered(writer_guard,'managed_checkpoint_faulted()','managed_world_drop_blocked()','transaction_active()','r.managed_frozen','checkpoints::travel_active()','native_guest_host_runtime::checkpoint_clear()')
# Original native clock changes can be observed while the guest's exact
# condition state cannot be settled. The durable checkpoint must remain
# fenced, even if its socket/owner disappeared before the next body solve.
ordered(writer_guard,'menu_session::wants_campaign()&&managed_clock_change::checkpoint_blocked()','native_guest_host_runtime::checkpoint_clear()')
host_context=rollback[rollback.index('host_save_baseline::Context host_context()'):rollback.index('void host_save_started()')]
assert 'managed_clock_change::checkpoint_blocked()' in host_context
recover=rollback[rollback.index('bool recovery_required() noexcept'):rollback.index('bool loot_snapshot_only()')]
ordered(recover,'managed_clock_change::checkpoint_blocked()','bool blocks_travel()','recovery_required()','bool actions_blocked()','blocks_travel()')
assert rollback.count('managed_clock_change::reset_stock_world()')==1
world_done=rollback[rollback.index('void managed_emission_native_history_loaded()'):rollback.index('void managed_emission_fault(')]
ordered(world_done,'managed_scripted_emission::native_load_completed()','managed_clock_change::reset_stock_world()')
for first,last in (('void fence_local(', 'std::uint32_t baseline_sequence'),('bool recovery_image(', 'void loaded('),('void local_lineage_new_game()', 'void local_lineage_loaded('),('void reset() noexcept', 'bool recovery_required()')):
    assert 'managed_clock_change::reset_stock_world()' not in rollback[rollback.index(first):rollback.index(last,rollback.index(first))], "clock fault lost before successful stock world replacement"
route=(root/'adapters/openxray16/checkpoint_runtime.inc').read_text()
ordered(route[route.index('bool gate_exit('):route.index('bool confirmed_route(')],'native_write_blocked()','private_route_native::prepare(','freeze(peers)','party_rollback::begin_travel()')
assert 'owner_.frame([](Registry& registry,const Borrow&){return registry.checkpoint_clear();})' in runtime
assert 'native_guest_host_runtime::retire_for_recovery()' in rollback
ordered(rollback[rollback.index('if(r.managed_schedule)'):], 'retire_for_recovery()','GetClientsCount()==1','host_recovery_key()')
# The protected participant's own native body independently proves the
# controller step, actual root and health before selecting the stock pose.
# Refresh CForm, prove the step again, and only then capture its real bones.
observe=body[body.index('HostParticipant::observe_body('):body.index('HostParticipant::primary_motion_pair(')]
ordered(observe,'oxrmp_read_host_participant_body(','active_sample_&&actual.step<=active_sample_->step',
        'a.Position().distance_to_sqr(actual.foot)','guest_motion::living_health(',
        'solved.step!=actual.step','!(solved.body==pose)','solved.pitch!=look->pitch',
        'managed_avatar::solved(','managed_weapon_visual::sample(a,identity_)','r.animation.apply(',
        'refresh_resources()','body_native_exact(still)','still!=actual.step','managed_avatar::capture(*k,a.XFORM()',
        'oxrmp_read_host_foot_path(','active_sample_=ActiveSample{pose,look->pitch,actual.step,path,std::move(rig)}')
# Unavailable appearance remains optional, not counterfeit or a replacement
# for a valid physics receipt. Only a genuine same-step avatar is rendered.
assert 'animated?managed_avatar::capture' in observe and ':std::nullopt' in observe
assert 'sample.rig->step!=sample.step' in handoff and 'managed_avatar::valid(*sample.rig,sample.seed.body)' in handoff
assert 'live(scope,lease)&&row_->actual' in handoff and 'sample.step<=row_->actual->solved.step' in handoff
assert 'v&&v->solved.rig&&v->role.alive()' in pending
assert 'row.role.alive()' in display and 'exact_pose_.bind(*bones,row.actual->bones)' in display
assert 'exact_pose_.verify(row.actual->bones)' in display and 'if(exact_step_)return false;' in display
assert 'exact_role_.alive()&&exact_lease_&&exact_lease_->alive()' in display
assert 'slot.role&&!slot.role->alive()' in slots
assert start.index('activate_body(role)')<start.index('primary_motion_pair(true)')<start.index('controller.open(')
assert active.index('publish_solved_body_observation(')<active.index('primary_motion_pair(false)')<active.index('publish_movement_grant(')<active.index('take_native_guest_motion(')<active.index('controller.submit(')<active.index('controller.drive(')
assert 'OXRMP_HOST_NATIVE_MANAGED_MOTION_FIXTURE' in runtime
proof=frame[frame.index('movement_grant_sample('):frame.index('static Direction')]
assert 'endpoint_.native_solved_body_published(lease)' in proof and 'endpoint_.native_guest_role_current(lease)' in proof and 'ack->solved.step<=sample->step' in proof
assert 'native::verified_scope(' not in proof and 'ArmHostPrimaryPairCore' not in proof
assert 'if(auto* r=find(h);r&&r->managed)return frame_managed(h,lease,binding);' in registry
assert registry.index('if(auto* r=find(h);r&&r->managed)return frame_managed')<registry.index('const auto seed=pose_(lease);',registry.index('bool refresh_prepared('))
close=frame[frame.index('bool close_managed_participant('):]
ordered(close,'retire_native_guest_role(','retire_ruck(r)','managed_hooks_.retire(',
        'role_life.retire()','participant->close()','controller.retire_after_detach()','native::release(')
retire=pending[pending.index('bool retire_managed('):pending.index('static std::uint64_t preparation_time(')]
ordered(retire,'managed_.retire(lease,role)','preparation_.forget(lease)','observer_stop_control(lease)')
assert 'row_->retired=true;row_->actual.reset()' in handoff
assert runtime.index('registry->has_managed_role(l)')<runtime.index('peer.fresh.same_sample(')
assert 'OXRMP_HOST_NATIVE_MANAGED_ROLE_FIXTURE' in runtime
held=pending[pending.index('if(managed_.held(*lease)){\n                        // Arm'):]
assert held.index('observer_stop_control(*lease)')<held.index('Result::denied')<held.index('b.drive(')
print('actual managed native frame bootstrap: exclusive old-authority handoff, same-step native solve/rig/feedback/role, exact retirement, no generic gameplay grant')

# A slot with an exact live lease but no renderer mesh is retryable, not
# permanently blacklisted. The actual role fence must precede allocation.
assert 'Clock::time_point retry_at{}' in slots and 'Clock::time_point now=Clock::now()' in slots
ordered(slots,'if(!selected&&empty)','selected->lease=row.lease','if(!selected)continue','selected->role&&(!row.actual||!selected->role->same(row.role))','if(row.actual&&!selected->role)selected->role=row.role','!selected->mesh&&now>=selected->retry_at','selected->retry_at=now+std::chrono::seconds(2)','selected->mesh=create(chosen)','place(*selected->mesh,row)')
print('HOST_MANAGED_DISPLAY_RETRY_SOURCE_OK exact live role, bounded renderer retry, no foreign body fallback')

# Host hover labels use exact displayed managed participant geometry and
# current native role/step/lease, never an ordinary Ready roster ID.
ordered(display,'managed_label_bounds(','exact_step_!=step','exact_role_.same(role)','exact_lease_->same_lifetime(lease)','spatial.node_ptr','getVisData().box','world.xform','bounds.valid()')
ordered(pending,'visit_managed_labels(','current_frame()','render_.visit_label_meshes','current(lease)','managed_.held(lease)','managed_.solved(','mesh.managed_label_bounds(lease,body->role,body->solved.step)')
peer_label=(root/'adapters/openxray16/peer_label_native.hpp').read_text()
runtime_impl=(root/'adapters/openxray16/runtime_impl.hpp').read_text()
ordered(runtime_impl,'resident::pending_residents().visit_managed_labels','native::native_managed_player_name(lease)','peer_label::capture(*actor,managed_labels)')
assert 'row.lease->alive()&&row.native_role.alive()' in peer_label and 'if(live(row))active.push_back(row)' in peer_label and 'r.id==p->id&&live(r)' in peer_label
assert "std::shared_ptr<const Frame> source" in peer_label and "Pick{h.id,f->epoch,f}" in peer_label and "p->source!=f" in peer_label, "same-epoch frame-local pick index cannot be reused after capture"
print('HOST_MANAGED_PLAYER_NAME_SOURCE_OK current exact rendered body and received name, distinct local display ID, no stale role')
