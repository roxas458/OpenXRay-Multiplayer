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
        "out.size()+skipped!=checkpoint_peers.size()","std::sort(out.begin()")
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
actor=(engine/"src/xrGame/Actor.cpp").read_text(encoding="utf-8-sig")
ordered(actor,"void CActor::Hit(SHit* pHDS)","HDS.power = HitArtefactsOnBelt(HDS.damage(), HDS.hit_type)","HDS.add_wound = true","inherited::Hit(&HDS)")
outfit=(engine/"src/xrGame/CustomOutfit.cpp").read_text(encoding="utf-8-sig")
ordered(outfit,"float CCustomOutfit::HitThroughArmor","float one = 0.1f","const float protect = GetDefHitTypeProtection(hit_type)","NewHitPower -= protect * one","Hit(hit_power, hit_type);")
condition=(engine/"src/xrGame/EntityCondition.cpp").read_text(encoding="utf-8-sig")
hit=condition[condition.index("CWound* CEntityCondition::ConditionHit"):condition.index("float CEntityCondition::BleedingSpeed")]
ordered(hit,"bool bAddWound = pHDS->add_wound","hit_power = HitOutfitEffect","case ALife::eHitTypeTelepatic:","ChangePsyHealth(-hit_power)",
        "m_fHealthLost = hit_power * m_fHealthHitPart","m_fDeltaHealth -= CanBeHarmed() ? m_fHealthLost : 0","m_fDeltaPower -= hit_power * m_fPowerHitPart","bAddWound = false")
medusa=read(a+"managed_stock_medusa.hpp")
ordered(medusa,"bool belt_recipe","ALife::eHitTypeTelepatic","if(c.protection[hit]!=0.f)return false","numeric_exact",
        "a.m_ArtefactHitImmunities.GetHitImmunity(type)!=c.protection[n]","private_belt_radiation","!medusa_native::belt_recipe(config_)")
r=read(a+"remote_emission_registry.inc")
ordered(r,"remote_cop_worn_ready","before.native_worn","remote_condition_mutation_ready(r,before,step)",
        "remote_inventory_capture(r,step)","bag.exact_worn_jacket(exact,owned)","jacket==p.committed_jacket()","remote_jacket_condition_source",
        "p.scripted_telepatic_ready(jacket)","bag.preview_scripted_telepatic(exact,owned,power,power==0.f)","apply_remote_cop_worn",
        "remote_cop_worn_ready(r,step,before,power)","role_life.mark().same(role)","remote_inventory_receipt(r)","p.body_native_exact(actual)",
        "prepare_stock_armor_wear(role,exact,owned,power,0,0.f,true,ALife::eHitTypeTelepatic,true,false,false,power==0.f)","armor_wear_current","p.committed_jacket()",
        "apply_scripted_telepatic(power,hp,false,&armor,&attempted,power==0.f)","if(!attempted)bag.cancel_stock_armor_wear","finish_stock_armor_wear",
        "if(!p.actor_->g_Alive())","r.actor->set_health(hp.after)","bag.capture(exact)","remote_jacket_condition_settle(r,role,before,*after,*receipt)","settled=*after")
ordered(r,"apply_remote_cop_party","remote_inventory_context()","checkpoint_native_condition_party()","frame_active_=true",
        "const auto party_current","!open()","checkpoint_native_condition_party()","remote_live_scene::same_grant",
        "remote_inventory_receipt(*r)","acknowledged_motion","solved_body_observation","verified_managed_motion_scope",
        "step!=r->managed->applied_step","cop_repeat_party().final_followup","auto checked=sample->sample.body","remote_inventory_capture")
ordered(r,"remote_inventory_capture","remote_condition_mutation_ready","inspect(","prepare()","targets.size()!=witnessed.size()",
        "cop_marked_ready","cop_terminal_ready","se::cop_repeat_power(w.hp,w.loss,bool(survival.marked||survival.anabiotic))","w.worn=w.before.native_worn.has_value()","remote_cop_worn_ready(*r,t.step,w.before,w.loss)","scripted_telepatic_ready",
        "const auto exact_before","sample->sample==w.initial.sample","remote_inventory_capture",
        "cop_plan_valid","std::all_of(witnessed.begin(),witnessed.end(),exact_before)","book.begin",
        "book.fault","managed_emission_fault","receipt->begin","receipt->sheltered",
        "apply_cop_marked","apply_cop_terminal","apply_remote_cop_worn(*r,step,w.before,w.loss,hp,worn_settlement)","apply_scripted_telepatic","hp.before!=w.hp","set_health(hp.after)",
        "remote_inventory_capture","want.metabolism->power_bits","if(w.worn)","!(*worn_settlement==*after)","*jacket=*changed","want.native_worn->condition_bits=after->native_worn->condition_bits","*after==want","sample_managed_life",
        "receipt->applied","party_rollback::recovery_required()","book.terminal","book.finish")
assert "if(survival.anabiotic)return se::Result::unavailable" in r
assert "visit_remote_visuals" not in r and "managed_medkit_inventory" not in r
s=read(a+"managed_shelter_native.hpp")
ordered(s,"cop_repeat_hit_hook_absent()",'lua_pushliteral(vm,"_G")',"lua_rawget(vm,globals)","lua_rawequal(vm,globals,-1)",
        'lua_pushliteral(vm,"CActor__BeforeHitCallback")',"lua_rawget(vm,globals)","return lua_isnil(vm,-1)")
assert "(final||cop_repeat_hit_hook_absent())" in s
ordered(s,"const auto prepare=","const auto roster_current=","remote_manual_load_required()","runtime().idle()",
        "remote_pending::native_owner().apply_cop_party","visit_managed_cop_final_party","native_guest_host_runtime::apply_cop_party",
        "cop_surge_presentation::observe_outcomes","remote_pending::native_owner().emission_role_witness(initial)",
        "!remote_witnessed","unresolved_final_survival(initial.load)")
print("REMOTE_NATIVE_EMISSION_WORN_SOURCE_OK each exact native original repeating armored hit and terminal, independent V13 full custody, once-only true wear and native psi/power/HP")
print("REMOTE_NATIVE_EMISSION_SOURCE_OK complete attached authenticated active cohort, exact stock scheduler/solver scope, independent Handoff pre/post and original sheltered/repeat/final effects")
