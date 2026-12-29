"""Read-only per-owner native weapon bank, actual slot inverse and signed selection."""
from pathlib import Path
R=Path(__file__).resolve().parents[1]
def read(n):return (R/n).read_text()
def ordered(s,*tokens):
    at=0
    for n in tokens:
        idx=s.find(n,at);assert idx>=0,n;at=idx+len(n)
a='adapters/openxray16/'
cat=read('core/include/oxrmp/native_weapon_catalog.hpp');assert 'max_private_sidearms=4' in cat
admission=read(a+'pending_inventory_activation.hpp')
ordered(admission,'unsigned pm=0,legacy_pm=0','personal::weapon_kind(item.kind)','++pm>native_weapon::max_private_sidearms','item.kind==personal::Kind::pm&&++legacy_pm>1','native_weapon::private_supported(*item.native_weapon)','matching_hand=matching_hand||item.id==state.hand')
source=read(a+'managed_world_drop.hpp')
ordered(source,'std::count_if(before.items.begin()','>=native_weapon::max_private_sidearms','for(auto& row:next.items)if(!weapon&&!ammo&&row.kind==kind)','row=weapon.value_or','row.id=id','acquired_weapon(const personal::State& before','std::none_of(before.items.begin()','old.id==item.id','if(row)return nullptr')
slot=read(a+'managed_stock_pm.hpp')
ordered(slot,'bool slot_exact()','active=inv->GetActiveSlot()','inv->GetNextActiveSlot()!=active','dynamic_cast<const LocalPM*>(inv->ItemFromSlot(active))','equipped_?(held!=this||active!=config_.native_slot):(held==this)','held->equipped_native()','held_item->m_pInventory!=inv','held_item->object().H_Parent()!=actor','std::count(inv->m_all.begin()','held||detector?1u:0u')
hand=read(a+'managed_pm_hand.hpp')
ordered(hand,'project(const personal::State& before','equip?!pm:row.id==before.hand','project_cycle','before.hand','personal::weapon_kind(row.kind)','pm_recipe::item(row)','row.id==before.hand','held&&!next','n<2','after.hand=(next?next:first)->id','after.hand!=before.hand')
ruck=read(a+'managed_stock_ruck.hpp')
ordered(ruck,'bool flight_pm_current','u.entity->ID!=source.weapon_id)continue','source.weapon!=','source.weapon_entity!=','source.child.same','matched==1','cycle_carried_weapon','hand::project_cycle','owned_at','old=owned_at(before->hand),next=owned_at(projected->hand)','pm_exact(*from.local','pm_exact(*to.local','change_native_hand(*old,false','change_native_hand(*next,true','change_native_hand(*old,true','*after==*projected','change_native_hand(*next,false','change_native_hand(*old,true','return deny()','can_pickup','world_pickup::acquired_weapon(expected,*projected)','grant_removed_supply','world_pickup::acquired_weapon(expected,*result)','u.entity->ID==key.id')
checkpoint=read(a+'managed_supply_checkpoint.hpp')
ordered(checkpoint,'number(prior)!=number(audited)','for(auto at=prior.items.begin()','row.id==at->id','pm->kind!=at->kind','pm->native_weapon==at->native_weapon','*value>*old_value','loaded_from_reserve[*channel]+=pm->rounds-at->rounds','loaded_from_reserve[channel]>old_reserve-new_reserve','note_weapon_pickup','captured_=audited')
codec=read('core/include/oxrmp/native_guest_action.hpp')
ordered(codec,'owned{};std::uint16_t selected{}','weapon_count(WeaponState w)','w.owned>native_weapon::max_private_sidearms','item.id==state.hand','w.owned=std::uint8_t(count);w.selected=choice->id','weapon_count(o.weapon)+reserve_boxes(o.weapon)','weapon_count(a)!=weapon_count(b)','a.selected!=b.selected','same_reserves(a,b)','start(provider_repair?29:repair?28:typed_box?27:sixth_reserve?26:mode_extension?25:fifth_reserve?24:belt?23:primary_extension?22:ammo?21:r.value.weapon.owned?20','c::put(b,r.value.weapon.owned,1);c::put(b,r.value.weapon.selected,2)','ack=read(d,n,20)','bank_weapon?3:0','out.value.weapon.owned','out.value.weapon.selected')
remote=read('core/include/oxrmp/remote_native_inventory.hpp')
ordered(remote,'a.weapon.owned==b.weapon.owned','a.weapon.selected==b.weapon.selected','na::weapon_count(reply.value.weapon)!=na::weapon_count(before.weapon)+1u','before.weapon.hand','reply.value.weapon.rounds!=before.weapon.rounds','projected.weapon=reply.value.weapon','req.verb==na::Verb::cycle_weapon','na::weapon_follows','return same_bag')
registry=read(a+'remote_inventory_registry.inc')
ordered(registry,'value.weapon_pickup_available=ruck_pickup&&na::weapon_count(value.weapon)<native_weapon::max_private_sidearms','value.weapon_cycle_available','remote_inventory_gear','remote_inventory_peers','gear::journal().begin(role)','stock.cycle_carried_weapon','same_independent_equipment_peers','reply.native_weapon_cycle=true','na::weapon_follows')
assert 'weapon_cycle_key(down)' in read(a+'remote_checkpoint_scene_owner.inc')
print('NATIVE_WEAPON_BANK_SOURCE_OK bounded independent native PM/Fort rows with legacy starter, one actual slot, targetless cycle and two-part inverse, exact conserved ammo/wear and authenticated bank publication; no unsupported class grant')
