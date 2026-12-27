"""Read-only proof of original host condition provider wiring and scheduler order.
This is source evidence, not a compiled fixture or simulated game outcome.
"""
import sys
from pathlib import Path
root = Path(__file__).resolve().parents[1]
engine = Path(sys.argv[1])
def read(path):
    return (root/path).read_text(encoding="utf-8-sig")
def ordered(s,*tokens):
    i=0
    for token in tokens:
        i=s.index(token,i)+len(token)
a="adapters/openxray16/"
ep=read("net/src/checkpoint_native_load_vote_endpoint.inc")
impl=read("net/src/checkpoint_native_load_vote_impl.inc")
ordered(impl,"checkpoint_load_vote_cohort(","checkpoint_attached_current()","checkpoint_source_current()","host->peerCount",
        "checkpoint_listener->peerCount","checkpoint_dialogue_host_ack","CheckpointNativePhase::active","lane.body.role_lifetime_matches",
        "out.size()!=checkpoint_peers.size()","std::sort(out.begin()")
ordered(ep,"Endpoint::checkpoint_native_condition_party()","checkpoint_native_load_vote_active()","checkpoint_load_vote_controls_clear(now)",
        "checkpoint_load_vote_cohort(now)","native_guest_role_current(row.lease)","native_guest_motion::exact_scope",
        "ack->solved.role!=row.role","rows.push_back")
assert 'native_party_sleep_ticket' not in impl
owner=read(a+"remote_native_registry_owner.hpp")
pending=read(a+"remote_native_pending_body.hpp")
ordered(owner,"bool condition_cohort_current()","!condition_borrow_","!anchor()","frame_+1u!=Device.dwFrame",
        "authenticated_condition_bodies","rows.size()!=active_.size()","native::current_prepared_guest_transport",
        "row.lease.same_lifetime(held.lease)","row.role.same(held.role)","found!=1",
        "bool current()const","if(condition_borrow_)return condition_cohort_current()")
ordered(owner,"emission_role_witness","checkpoint_native_host_receipts()","receipt.live()",
        "row.role.same(receipt.owner_lifetime())","receipt.link_lifetime()","observer_action::same(row.member,receipt.member())")
ordered(owner,"Result apply_cop_party(","condition_borrow_","End{bool& flag;","condition_borrow_=true","condition_cohort_current()",
        "owner_.frame","registry.apply_remote_cop_party")
assert "visit_remote_visuals" not in owner.split("Result apply_cop_party(",1)[1].split("#endif",1)[0]
ordered(pending,"bool frame_current(","bool stock_condition=false","!stock_condition","frame_+1u!=Device.dwFrame",
        "endpoint.attached_checkpoint_transfer_listener(listener)","Level().Server!=scope_.server")
ordered(pending,"active_rows(","frame_current(endpoint,listener,writer,stock_condition)","row->role.alive()",
        "book_.lease","checkpoint_native_member_binding","active(", "active_rows(endpoint,listener,writer,false)",
        "active_for_stock_condition(","active_rows(endpoint,listener,writer,true)","row.solved","bootstrap::observed_grace_ms",
        "record_active(","frame_current(endpoint,listener,writer)")
# Stock binds the actor update through GamePersistent's scheduler before
# the ordinary CLevel owner frame. Exact preceding sample only, not a
# synthetic physics step or widened visual/motion admission.
persistent=(engine/"src/xrEngine/IGame_Persistent.cpp").read_text(encoding="utf-8-sig")
level=(engine/"src/xrEngine/IGame_Level.cpp").read_text(encoding="utf-8-sig")
game=(engine/"src/xrGame/GamePersistent.cpp").read_text(encoding="utf-8-sig")
assert "Device.seqFrame.Add(this, REG_PRIORITY_HIGH + 1)" in persistent and "Device.seqFrame.Add(this);" in level
ordered(game,"inherited::OnFrame();","Engine.Sheduler.Update();")
r=read(a+"remote_emission_registry.inc")
ordered(r,"apply_remote_cop_party","remote_inventory_context()","checkpoint_native_condition_party()","frame_active_=true",
        "const auto party_current","!open()","checkpoint_native_condition_party()","remote_live_scene::same_grant",
        "remote_inventory_receipt(*r)","acknowledged_motion","solved_body_observation","verified_managed_motion_scope",
        "step!=r->managed->applied_step","cop_repeat_party().final_followup","auto checked=sample->sample.body","remote_inventory_capture")
ordered(r,"remote_inventory_capture","remote_condition_mutation_ready","inspect(","prepare()","targets.size()!=witnessed.size()",
        "cop_marked_ready","cop_terminal_ready","scripted_telepatic_ready","double(w.hp)-.05",
        "const auto exact_before","sample->sample==w.initial.sample","remote_inventory_capture",
        "cop_plan_valid","std::all_of(witnessed.begin(),witnessed.end(),exact_before)","book.begin",
        "book.fault","managed_emission_fault","receipt->begin","receipt->sheltered",
        "apply_cop_marked","apply_cop_terminal","apply_scripted_telepatic","hp.before!=w.hp","set_health(hp.after)",
        "remote_inventory_capture","want.metabolism->power_bits","*after==want","sample_managed_life",
        "receipt->applied","party_rollback::recovery_required()","book.terminal","book.finish")
assert "if(survival.anabiotic)return se::Result::unavailable" in r
assert "visit_remote_visuals" not in r and "managed_medkit_inventory" not in r
s=read(a+"managed_shelter_native.hpp")
ordered(s,"const auto prepare=","const auto roster_current=","remote_manual_load_required()","runtime().idle()",
        "remote_pending::native_owner().apply_cop_party","visit_managed_cop_final_party","native_guest_host_runtime::apply_cop_party",
        "cop_surge_presentation::observe_outcomes","remote_pending::native_owner().emission_role_witness(initial)",
        "!remote_witnessed","unresolved_final_survival(initial.load)")
print("REMOTE_NATIVE_EMISSION_SOURCE_OK complete attached authenticated active cohort, exact stock scheduler/solver scope, independent Handoff pre/post and original sheltered/repeat/final effects")
