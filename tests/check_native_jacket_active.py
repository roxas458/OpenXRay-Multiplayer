"""Exact live manual jacket mutation; original CForm inverse, per-owner V9 and op17."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
def read(n):return (r/n).read_text()
def ordered(s,*tokens):
    at=0
    for token in tokens:
        i=s.find(token,at);assert i>=0,token;at=i+len(token)
core=read('core/include/oxrmp/native_guest_action.hpp')
ordered(core,'subscribe_medusa,pickup_medusa,subscribe_jacket_active,activate_jacket,deactivate_jacket','jacket_active_verb','jacket_active{},jacket_activation_available{},native_jacket_activate{},native_jacket_deactivate{}','o.jacket_active&&','o.capabilities&~refresh_weapon_cap','o.native_jacket_activate&&o.native_jacket_deactivate','jacket_active_available','v==Verb::activate_jacket?!o.jacket_active:o.jacket_active','o.native_jacket_activate&&v!=Verb::activate_jacket','if(r.jacket_active&&!r.medusa)','jacket_active_candidate','!previous.jacket_active&&next.jacket_active','jacket_active_receipt_follows','request.ordinal==reply.ordinal','jacket_active?65:medusa?64','start(r.jacket_active?17:r.medusa?16','if(r.jacket_active)c::put','read(d,n,17)','jaflags>15','out.value.native_jacket_deactivate')
ep=read('net/src/native_guest_action_endpoint.inc');impl=read('net/src/native_guest_action_impl.inc')
ordered(ep,'set_native_guest_jacket_active_host','lease.same_lifetime','jacket_active_ready_at={}','native_guest_role_current(lease)','jacket_active_ready_at=Clock::now()','jacket_active_candidate','!na::jacket_active_verb(request->verb)')
ordered(impl,'independent_equipment_verb','na::jacket_active_verb(verb)','action_private_current','action_ground_current','action_jacket_active_current','a.jacket_active_protocol&&!a.recovery','now-a.jacket_active_ready_at<std::chrono::milliseconds(250)','if(na::jacket_active_verb(verb))return action_jacket_active_current','value.jacket_activation_available','if(value.jacket_active)','if(!a.jacket_active_protocol)','value=na::Outcome{na::Status::denied}','subscribe_jacket_active','a.jacket_active_protocol=true','action_verb_current(e.peer,p,now,req->verb)','jacket_active_receipt_follows')
h=read('adapters/openxray16/managed_supply_checkpoint.hpp')
ordered(h,'jacket_activation_source','owns(owner)','worn_expected_==before.native_worn','jacket_damage_source(owner,before)','closed_pm_continuity','note_jacket_activation','before.native_worn==worn_expected_','audit_worn_checkpoint(owner,before,after)','projected.outfit=0','projected.native_worn.reset()','projected==after','jacket_expected_=*row;worn_expected_=after.native_worn')
runtime=read('adapters/openxray16/pending_inventory_native.inc')
ordered(runtime,'jacket_activation_source','medicine_custody_current(exact,owner,bag)','custody_.jacket_activation_source(owner,before,equip)','HandOutcome activate_jacket','rl::journal().begin(owner)','outcome=apply()','rl::journal().owns(owner)','bag_life_.same(bag)','custody_.note_jacket_activation','outcome.state==before','rl::journal().finish(owner)')
stock=read('adapters/openxray16/managed_stock_ruck.hpp')
ordered(stock,'visit_passive_jacket','reload::journal().owns(transaction)','change_native_outfit(at,equip,*row,actual)','if(retain)','exact_worn_jacket(actual,owned)','exact_jacket_condition','jacket->row_=precise','visit_worn_jacket','reload::journal().owns(transaction)','exact_worn_jacket','unit.ticket->same(ticket)','change_native_outfit(at,equip,*row,actual)','if(equip)reentered=true','projected.outfit=0','*after==projected')
native=read('adapters/openxray16/native_host_resources.inc')
ordered(native,'return_original_jacket_skin(const','candidate_name=a.NameVisual','a.SetCForm(old.form)','old.returned=true','accepted=inspect()','if(!accepted)','a.NameVisual=candidate_name','old.returned=false','xr_delete(old.form)','model_Delete(old.model)','jacket_skin_remove','worn_jacket_identity','slot(false)','return_original_jacket_skin([&]','OXRMP_PrepareHostOwned(&a)','inspect()','slot(true)','worn_jacket_identity','inverse_fault=true')
reg=read('adapters/openxray16/managed_medkit_registry.inc')
ordered(reg,'jacket_activation_state','wound_clock_current(step)','damage_wound_owner(armor)','ruck->capture','managed_jacket_activation_source','stamp_independent_actions','jacket_active=jacket_activation_ready(h)','ground_enabled=jacket_active','set_native_guest_jacket_active_host','independent_equipment_peers','capture_inventory(exact)','capture_worn_identity(exact)','actor_->Visual()','actor_->GetCForm()','same_independent_equipment_peers','a[n].visual!=b[n].visual')
ordered(reg,'apply_jacket_activation','jacket_party','independent_equipment_peers','jacket_activation_state','activate_managed_jacket','gear::journal().owns(owner)','stock.visit_passive_jacket','p.jacket_skin_preflight','stock.exact_worn_jacket','capture_wounds(step,&jacket)','capture_metabolism(step,&jacket)','capture_psy(step,&jacket)','*actual==projected','},true,owner)','stock.visit_worn_jacket','p.jacket_skin_remove','*actual==projected','inverse_fault','*after==before','*after==projected','same_jacket_party','same_independent_equipment_peers','stamp_jacket_only','reply.native_jacket_activate=equip','managed_worn_jacket_frame','stamp_jacket_only','verb==na::Verb::deactivate_jacket')
panel=read('adapters/openxray16/managed_action_panel.hpp')
ordered(panel,'jacket_active_held_','jacket_active_key','if(!down)','if(jacket_active_held_)return','view_->jacket_active?Verb::deactivate_jacket:Verb::activate_jacket','allowed(verb)&&!queued_')
assert 'SDL_SCANCODE_APOSTROPHE' in read('adapters/openxray16/static_surface_native.inc')
assert 'Novice outfit: worn on host' in read('adapters/openxray16/managed_action_display.hpp')
assert 'armor17_jacket_bytes[3]==17' in read('tests/native_guest_action.cpp')
assert 'jacket_slot.note_jacket_activation' in read('tests/personal_pm_condition.cpp')
print('NATIVE_JACKET_ACTIVE_SOURCE_OK exact owned manual equip and inverse, native V9 and per-owner slot/readback; negotiated op17 plus edge-only action')
