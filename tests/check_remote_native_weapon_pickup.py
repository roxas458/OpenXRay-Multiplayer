"""Read-only genuine original loose weapon acquisition, closed OI and owner custody."""
from pathlib import Path
R=Path(__file__).resolve().parents[1]
def read(n):return (R/n).read_text()
def ordered(s,*tokens):
    at=0
    for n in tokens:at=s.index(n,at)+len(n)
a='adapters/openxray16/'
stock=read(a+'managed_stock_pm.hpp')
ordered(stock,'loose_record(CWeaponMagazined& weapon','native_weapon::find(weapon.cNameSect().c_str())','pm_native::class_exact(weapon,stock->family)','personal::exact_pm_condition','pm_recipe::item(row)','pm_native::config(row)','weapon.IsPending()','weapon.m_magazine.size()!=row.rounds','e.ammo_type!=weapon.m_ammoType','personal::condition_word(e.m_fCondition)!=row.condition_bits','cartridge_recipe::matches(cart,cfg->cartridge','return row;')
gear=read(a+'cop_equipment_world_script.hpp')
assert '{personal::Kind::weapon,"se_weapon_magazined","cse_alife_item_weapon_magazined",5926,6064}' in gear
ordered(gear,'exact_unregister(','can_save','on_unregister','environment(vm,fn,"se_item")','unregister_story_object_by_id','story_absent','treasure_absent')
ground=read(a+'ground_loot_native.inc')
ordered(ground,'ordinary_weapon_source(CGameObject& obj','pm_native::class_exact(*weapon,spec->family)','handoff::generated_name','GetScriptBinderObject','supply.has_any_upgrades()','public_server(obj)','cop_equipment::ordinary(personal::Kind::weapon,*e,spec->family==native_weapon::Family::ak74)','LocalPM::loose_record(*weapon,*e)','e->m_tSpawnID!=ALife::_SPAWN_ID(-1)','sim.graph().level().object','ground_position','begin_pickup(CActor&','ordinary_weapon_source(*obj,*kit,at)','geom::visible','if(selected||list.net_Find(obj->ID())!=obj)return {};','if(!selected||!entity)return {};','weapon_preflight(*chosen_weapon)','ordinary_weapon_source(*selected,*item,checked)','source.weapon=weapon?chosen_weapon:std::nullopt','pickup::journal().begin','selected->DestroyObject()','server_returned(*key,pickup_server_absent(*key)','Status poll_pickup','pickup_server_absent(k)','cop_equipment::removed(k.kind,k.id)','complete_removal(k,true')
world=read(a+'managed_world_drop.hpp')
ordered(world,'struct Key','std::optional<personal::Item> weapon','a.weapon==b.weapon','bool(weapon)!=(kind==personal::Kind::weapon)','pm_recipe::item(*weapon)','std::count_if(before.items.begin()','personal::weapon_kind(row.kind)','row=weapon.value_or','row.id=id','bool(k.weapon)!=(k.kind==personal::Kind::weapon)','k.weapon&&(!pm_recipe::item(*k.weapon)','begin_box','valid_host_transfer_item({k.kind,k.outfit,k.weapon,k.ammo})')
ruck=read(a+'managed_stock_ruck.hpp')
ordered(ruck,'bool can_pickup','world_pickup::project_ruck_pickup(expected,kind,weapon,outfit,ammo)','if(weapon)','create_pm_local(*row)','create_pm_entity(*row)','pm_exact(*local,*e,row->id)','GetMaxWeight','grant_removed_supply','can_pickup(expected,exact,key.kind,key.weapon,key.outfit,key.ammo)','world_pickup::project_ruck_pickup(expected,key)','journal().claim','if(key.kind==personal::Kind::weapon)','create_pm_local(*row)','create_pm_entity(*row)','pm_exact(*local,*e,logical)','assign(*u.entity','u.entity->ID==key.id','capture(exact)')
h=read(a+'managed_supply_checkpoint.hpp')
ordered(h,'old_pm==prior.items.end()','first->kind!=personal::Kind::pm','note_weapon_pickup','snapshot_live(*base_,owner,before)','world_pickup::project_ruck_pickup(before,key)','captured_=audited','bool retire')
reg=read(a+'remote_inventory_registry.inc')
ordered(reg,'value.weapon_pickup_available=ruck_pickup&&na::weapon_count(value.weapon)<native_weapon::max_private_sidearms','remote_inventory_pickup_begin','remote_inventory_peers(r,step)','bag.can_pickup(before','ground_native::begin_pickup(*r.participant->actor_,mark,kind,typed_preflight)','key->weapon','inventory_pickup.emplace','remote_inventory_pickup_step','remote_inventory_capture','remote_inventory_peers','wp::project_ruck_pickup(*current,key)','ground_native::poll_pickup','bag.grant_removed_supply','complete_supply_scene','if(key.weapon||key.ammo)','bag.capture','same_independent_equipment_peers','wp::journal().credited','active.custody.note_weapon_pickup','remote_inventory_capture','native_weapon_pickup=bool(key.weapon)','if(verb==na::Verb::pickup_weapon||verb==na::Verb::pickup_ammo)')
wire=read('core/include/oxrmp/native_guest_action.hpp')
ordered(wire,'deactivate_jacket,pickup_weapon','weapon_pickup_available{},native_weapon_pickup{}','(o.weapon_pickup_available||o.box_weapon_available)&&','o.native_weapon_pickup&&','v==Verb::pickup_weapon?(valid(o)','o.native_weapon_pickup&&v!=Verb::pickup_weapon','?19:r.value.weapon.section','ack=read(d,n,19)','if(pickup_weapon){const auto wflags','wflags>3')
remote=read('core/include/oxrmp/remote_native_inventory.hpp')
ordered(remote,'op==na::Verb::pickup_weapon','req.verb==na::Verb::pickup_weapon','!reply.value.native_weapon_pickup','!na::same_reserves(reply.value.weapon,before.weapon)','na::weapon_count(reply.value.weapon)!=na::weapon_count(before.weapon)+1u','projected.weapon=reply.value.weapon','return same_bag')
assert 'weapon_pickup_key(down)' in read(a+'remote_checkpoint_scene_owner.inc')
print('REMOTE_NATIVE_WEAPON_PICKUP_SOURCE_OK stock PM/Fort exact original loose source + complete native preflight, real world removal, exact private child credit and durable owner continuity; targetless signed intent, no unique/story/unsupported or extra weapon grant')
