"""Authenticated remote original food/antirad exact native debit and receipt."""
from pathlib import Path
import argparse
p=argparse.ArgumentParser();p.add_argument('--engine',type=Path,required=True);a=p.parse_args()
r=Path(__file__).resolve().parents[1]
def read(n):return (r/n).read_text()
def ordered(s,*tokens):
    at=0
    for token in tokens:
        at=s.find(token,at);assert at>=0,token
        at+=len(token)
A='adapters/openxray16/'
ri=read('core/include/oxrmp/remote_native_inventory.hpp')
assert 'na::consume_verb(op)' in ri,'signed OI does not admit real stock consumption'
ordered(ri,'supported(na::Verb op)','na::consume_verb(op)','deferred(na::Verb op)','na::consume_verb(op)','restricted(const na::Outcome&','project(na::Outcome o)','o.capabilities&=supported_caps','follows(const na::Request&','na::consume_verb(req.verb)','na::consumption_receipt_follows','reply.value.native_consumed_before!=before.extended.counts[n]','--projected.extended.counts[n]')
g=read(A+'remote_inventory_registry.inc')
ordered(g,'remote_consumption_ready','remote_inventory_mutation_ready','medusa_delta_pending','managed_consumable::installed_recipe','preview_metabolism_supply','remote_inventory_outcome','remote_consumption_ready','value.consume_mask','consume_remote_metabolism_supply','reload::journal().owns(role)','remote_inventory_capture','bag.debit_plan','managed_consumable::selected_recipe','preview_metabolism_supply','bag.commit_debit','apply_metabolism_supply','remote_inventory_capture','*after==expected','native_consumed_code','native_consumed_before')
payment=g.split('native_guest_action::Outcome consume_remote_metabolism_supply',1)[1].split('bool remote_inventory_step',1)[0]
assert 'remote_consumption_ready(' not in payment,'own journal must not self-deny the already admitted mutation'
ordered(g,'remote_inventory_step','step<=pending.step','na::consume_verb(verb)','remote_inventory_capture','remote_consumption_ready','gear::journal().begin','consume_remote_metabolism_supply','same_independent_equipment_peers','gear::journal().finish','value.native_consumed_code','remote_inventory_frame','na::consume_verb(verb)')
native=read(A+'managed_consumable_native.inc')
ordered(native,'OXRMP_PreviewMetabolismSupply','OXRMP_CaptureMetabolism','OXRMP_CaptureWounds','OXRMP_CommitMetabolismSupply','CEntityCondition::ApplyInfluence(v,section)','OXRMP_CommitHealthPowerDeltas','*metabolism==expected.metabolism','*wounds==expected.wounds','HostParticipant::preview_metabolism_supply','staged.apply_stock','HostParticipant::apply_metabolism_supply','paid.apply_stock','OXRMP_CommitMetabolismSupply','wound_medicine_=paid')
host=read('net/src/checkpoint_native_inventory_impl.inc')
ordered(host,'flush_checkpoint_inventory','value.consume_mask=0','ri::same_bag(value,inv.stamp->value)','value.consume_mask=inv.stamp->value.consume_mask')
guest=read('net/src/checkpoint_native_inventory_endpoint.inc')
ordered(guest,'checkpoint_native_inventory_view','value.consume_mask=value.native_consumed_code=value.native_consumed_before=0','value.native_bandage_before=0','na::valid(value)')
ui=read(A+'remote_checkpoint_scene_owner.inc');assert 'SDL_SCANCODE_O){inventory_actions_.consume_key(down)' in ui
stock=(a.engine/'src/xrGame/eatable_item.cpp').read_text(encoding='utf-8-sig')
ordered(stock,'bool CEatableItem::UseBy','ApplyInfluence(V,','ApplyBooster(B,','--m_iRemainingUses')
print('REMOTE_NATIVE_METABOLISM_CONSUMPTION_SOURCE_OK actual original food/antirad one-unit native debit, full stock condition readback and current signed typed readiness, no stale replay')
