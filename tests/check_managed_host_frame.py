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
rollback=(root/'adapters/openxray16/party_rollback_runtime.inc').read_text()
writer_guard=rollback[rollback.index('bool native_write_blocked()'):rollback.index('bool native_custody_clear()')]
ordered(writer_guard,'managed_world_drop_blocked()','transaction_active()','r.managed_frozen','checkpoints::travel_active()','native_guest_host_runtime::checkpoint_clear()')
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
