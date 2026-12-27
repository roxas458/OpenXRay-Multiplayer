"""Source-only audit of owner-scoped treatment in a physically complete managed cohort."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
q=r/'adapters/openxray16'
def read(n):return (q/n).read_text()
def ordered(s,*tokens):
    start=0
    for token in tokens:
        at=s.find(token,start)
        assert at>=0,token
        start=at+len(token)
state=read('native_guest_registry.hpp')
assert 'std::vector<Endpoint::NativePartyMember> medkit_party' in state,'cohort witness absent from staged private medicine'
reg=read('managed_medkit_registry.inc')
cohort=reg.split('private_medicine_party(',1)[1].split('private_medicine_ready(',1)[0]
ordered(cohort,'managed_action_context()','prepared_clients_exact()','native_guest_party_members()','party->size()<2','bootstrap::max_managed_guests','rows_.begin(),rows_.end()','observer_action::same','managed_body_current','body_native_exact(native_step)','native_step!=step','complete_supply_scene','coexist_managed','native_solved_body_published','acknowledged.solved.step','sent->solved.step','m.solved->step','managed_medicine_custody_current','same_private_medicine_party')
assert 'wound_medicine_.active()' not in cohort and 'm.medkit_request' not in cohort # another owner's concurrent medicine may not block proof
ready=reg.split('private_medicine_ready(',1)[1].split('static std::uint8_t managed_extended_supply_mask',1)[0]
ordered(ready,'managed_medicine_custody_current','wound_bound','wound_known','metabolism_known','damage_wound_owner','managed_medkit_inventory','state->wounds','state->metabolism','managed_medicine_custody_current')
lane=reg.split('void managed_independent_medicine_frame(',1)[1].split('void managed_action_frame(',1)[0]
stamp=reg.split('stamp_independent_actions(',1)[1].split('void managed_independent_ground_poll',1)[0]
ordered(stamp,'managed_medkit::installed_recipe(personal::Kind::medkit,true)','use_medkit_cap','set_native_guest_action_host(lease','true,ground_enabled)','set_native_guest_treatment_host','set_native_guest_consumption_host')
ordered(lane,'private_medicine_party','private_medicine_ready','stamp_independent_actions','handle_native_guest_action','private_medicine_party','private_medicine_ready','na::subscription','na::Verb::refresh_weapon','na::treatment_verb','na::consume_verb','medkit_party=std::move','medkit_request.emplace(accepted)')
# Shared ordinary transfers use their separately audited retained world lane.
medicine=lane.split('if(na::treatment_verb(verb))',1)[1]
for forbidden in ('begin_managed_world_drop','begin_managed_box_pickup','begin_managed_world_pickup','managed_echo_scan','apply_independent_equipment'):
    assert forbidden not in medicine,forbidden
for forbidden in ('consume_managed_discharge','reload_carried_pm','fire_pm_cap'):
    assert forbidden not in lane,forbidden
current=reg.split('Row* medkit_current(',1)[1].split('native_guest_action::Outcome consume_managed_medkit',1)[0]
ordered(current,'accepted->lease().same_lifetime(lease)','req.sequence>ack->sequence','private_medicine_party','same_private_medicine_party','private_medicine_ready')
assert 'native_guest_only_party_member(lease)' in current
step=reg.split('bool managed_medkit_step(',1)[1]
ordered(step,'const auto accepted=*r->managed->medkit_request','std::move(r->managed->medkit_party)','medkit_request.reset()','medkit_current(h,lease,binding,step,&accepted,&party)','consume_managed_medkit','consume_managed_metabolism_supply','private_medicine_ready(*r,step)','medkit_fault=true','r->managed->action_receipt=outcome')
frame=read('native_guest_managed_frame.inc')
ordered(frame,'sample_managed_life','managed_medkit_step(h,lease,binding,current_step)','controller.observe','publish_solved_body_observation','managed_independent_medicine_frame(h,lease,binding)','else managed_action_frame(h,lease,binding)')
assert 'set_native_guest_action_readonly_host(lease' in frame
print('INDEPENDENT_GUEST_MEDICINE_SOURCE_OK complete physical cohort, per-owner clock/custody, deferred retained cohort revalidation; other shared mutations closed')
