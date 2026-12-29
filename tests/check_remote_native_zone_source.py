"""Authenticated native zone ownership and stock material condition checks.
Source only, no simulated receipt, compiler, game or network runtime.
"""
from pathlib import Path
root=Path(__file__).resolve().parents[1]
def read(p):return (root/p).read_text(encoding="utf-8-sig")
def ordered(s,*tokens):
    i=0
    for token in tokens:
        assert token in s[i:],token
        i=s.index(token,i)+len(token)
a="adapters/openxray16/"
cohort=read(a+"remote_inventory_registry.inc")
ordered(cohort,"remote_condition_members()","frame_active_","remote_pending_mode_","checkpoint_native_condition_party()","rows_.begin()",
        "remote_inventory_world(*r)","remote_inventory_receipt(*r)","acknowledged_motion","remote_condition_row(",
        "solved_body_observation","verified_managed_motion_scope","role_life.mark().same(role)","living_health",
        "sample->sample.body","member.acknowledged.scope.identity","solved.step!=r->managed->applied_step")
owner=read(a+"remote_native_registry_owner.hpp")
ordered(owner,"zone_condition_frame","condition_borrow_=true","condition_cohort_current()","owner_.frame","visit_zone_party",
        "visit_remote_zone_party","with_zone_member","with_remote_zone_member")
r=read(a+"remote_zone_registry.inc")
ordered(r,"visit_remote_zone","remote_inventory_context()","frame_active_=true","remote_condition_members",
        "const auto same_party","remote_live_scene::same_grant","for(const auto& member:*party)if(!remote_condition_row",
        "remote_condition_row(member.lease)","solved_body_observation","inspect(*this","after=solved_body_observation",
        "after->sample==sample->sample","role_life.mark().same(role)")
ordered(r,"remote_zone_state","remote_inventory_capture","remote_zone_condition::durable","wound_known","metabolism_known","psy_known","living_health",
        "remote_zone_owner","target.GetOutfit()&&field&&managed_zone_damage::stock_field_type(type)","remote_inventory_context","(target.GetOutfit()&&!worn_field)","remote_condition_members()","remote_condition_row",
        "damage_armed","zones.ready()","applied_step!=step","native_guest_actor::same_identity","inventory_medkit",
        "remote_zone_state(*r,step)","prepare_zone_damage(type)")
ordered(r,"remote_worn_field_state","remote_inventory_capture","managed_worn_checkpoint_state(*state)","!managed_survival::valid","state->survival->anabiotic",
        "committed_jacket()","remote_worn_field_ready","wound_medicine_.active()","field_hit_hook_absent()","active.host_credit",
        "current=remote_worn_field_state(r,step)","bag.exact_worn_jacket","jacket==p.committed_jacket()","remote_jacket_condition_source",
        "p.prepare_zone_damage(type,jacket,true)","bag.preview_stock_field(exact,owned,*power,type)")
ordered(r,"remote_worn_stock_dose","material&&type!=ALife::eHitTypeRadiation","remote_condition_health(r,step)",
        "before=remote_worn_field_state","remote_worn_field_ready(r,step,*before,type,power)","role_life.mark().same(role)","remote_inventory_receipt(r)",
        "prepare_stock_armor_wear(role,exact,owned,power,static_cast<s16>(BI_NONE),0.f,true,type,false,!material,material)",
        "armor_wear_current","mutate(armor,attempted)","if(!attempted)bag.cancel_stock_armor_wear",
        "finish_stock_armor_wear","if(!p.actor_->g_Alive())","remote_condition_health(r,step)","bag.capture(exact)","remote_jacket_condition_settle",
        "audited=remote_worn_field_state","*audited!=*after","remote_worn_field_dose","!dose.field","dose.count!=1","dose.bone!=BI_NONE","remote_worn_stock_dose","apply_zone_damage(dose,&armor,&attempted)")
ordered(r,"remote_zone_settle","hit.step!=r.managed->applied_step","GetOutfit()","!hit.field||!managed_zone_damage::field_kind(hit.type)",
        "auto dose=hit;dose.count=1","for(u8 i=0;i<hit.count;++i)","remote_worn_field_dose(r,dose,step)","if(!r.participant->actor_->g_Alive())",
        "apply_zone_motion(hit,step)","before=remote_zone_state")
ordered(r,"remote_condition_health","remote_inventory_receipt","r.actor->ID!=r.participant->actor_->ID()",
        "body_native_exact","native_hp=r.participant->actor_->GetfHealth()","living_health(native_hp)","set_health(native_hp)","r.actor->get_health()==native_hp","living_health(r.actor->get_health())==hp")
ordered(r,"remote_zone_settle","remote_fault_load_","remote_inventory_world","remote_inventory_receipt","hit.step!=r.managed->applied_step",
        "pickup_bag()","remote_condition_health(r,step)","before=remote_zone_state","apply_zone_damage(hit)","!p.actor_->g_Alive()","complete_supply_scene(r)",
        "hp=remote_condition_health(r,step)","after=remote_zone_state","remote_zone_condition::settled","apply_zone_motion(hit,step)","catch(...){return fault();}",
        "remote_material_radiation","apply_material_radiation(after_step,step","remote_condition_health(r,step)","before=remote_zone_state","if(!before)return true",
        "remote_zone_condition::settled(*before,*actual,managed_zone_damage::Kind::radiation)")
ruck=read(a+"managed_stock_ruck.hpp")
assert "alive!=guest_motion::living_health(se_.get_health())" in ruck
assert "visit_remote_visuals" not in r and "managed_medkit_inventory" not in r
h=read(a+"remote_zone_condition.hpp")
ordered(h,"bool durable","managed_wound::valid","managed_metabolism::valid","valid_psy","!state.survival->anabiotic","!state.outfit",
        "bool settled","Kind::radiation","radiation_bits<before","expected.metabolism->radiation_bits",
        "after.health>before.health","expected.health=after.health","Kind::telepatic","expected.psy_health_bits",
        "after==expected")
stock=read(a+"managed_zone_registry.inc")
ordered(stock,"remote_zone_owner(target,pose,step,type,field)","managed_damage_owner","queue_managed_zone(","stock_revision_current",
        "managed_zone_stock::geometry","queue_zone_pull","remote_fault_load_","managed_condition_fault",
        "managed_zone_stock::worn_cop_field(*zone,type)","remote_worn_field_ready(*r,step,*before,type,power)","zones.push(hit,step)","consume_managed_damage","unsupported_worn_field=hit.field&&p.actor_->GetOutfit()","r.managed->remote_active&&managed_zone_damage::field_kind(hit.type))unsupported_worn_field=false","remote_zone_settle(r,hit,step)",
        "if(r.managed->remote_active){last=hit.order;continue;}","p.apply_zone_motion(hit,step)")
frame=read(a+"native_guest_managed_frame.inc")
ordered(frame,"auto fault=[&]","m.remote_active","remote_fault_load_","managed_condition_fault","consume_managed_damage",
        "p.apply_static_impact","remote_material_radiation","m.native_life.observe")
source=read(a+"managed_zone_native.hpp")
ordered(source,"with_managed_zone_member(p.lease","proof(*current_zone","OXRMP_ManagedTouch","registry.managed_zone_ready",
        "remember_radio","record_managed_zone","record_managed_zone_pull","refresh_owner_frame",
        "remote_manual_load_required()","visit_zone_party","visit_managed_sensory_party(inspect)")
runtime=read(a+"runtime_impl.hpp")
ordered(runtime,"if(!native_guest_host_runtime::remote_manual_load_required())managed_zone_native::refresh_owner_frame()",
        "remote_pending::native_owner().update","if(owned)managed_zone_native::refresh_owner_frame()","publish_remote_party")
assert "with_zone_member(lease" in read(a+"native_guest_host_runtime.hpp")
fixture=read("tests/managed_zone_queue.cpp")
# Keep the independent queue result and durable bag mutation distinct in
# the same C++ main scope; a duplicate auto declaration poisons downstream
# member/type resolution (MSVC C2371/C2039 and subsequent errors).
assert "const auto dose=q.take(42,43);" in fixture
assert "auto radiation_bag=initial;radiation_bag.metabolism->radiation_bits" in fixture
assert "auto dose=initial" not in fixture
assert "rz::settled(initial,radiation_bag,Kind::radiation)" in fixture and "!rz::settled(initial,bad_bag,Kind::radiation)" in fixture
native_stock=read(a+"managed_zone_stock_native.hpp")
ordered(native_stock,"field_hit_hook_absent",'lua_pushliteral(vm,"_G")',"lua_rawget(vm,globals)","lua_rawequal(vm,globals,-1)",
        "CActor__BeforeHitCallback","lua_rawget(vm,globals)","lua_isnil(vm,-1)")
print("REMOTE_WORN_ORIGINAL_FIELD_SOURCE_OK actual complete attached BI_NONE field dose group, one exact native outfit receipt per stock dose, actual per-owner HP/power/psy and unchanged V13 bag")
print("REMOTE_NATIVE_ZONE_SOURCE_OK exact active authenticated physical cohort and real stock zone sources, original per-owner ordered condition+movement and terrain radiation Handoff, no visual or peer damage authority")
