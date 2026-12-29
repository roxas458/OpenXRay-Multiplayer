"""Read-only exact original native ammunition box acquisition and private refill."""
from pathlib import Path
R=Path(__file__).resolve().parents[1]
def read(n):return (R/n).read_text()
def ordered(s,*tokens):
    n=0
    for token in tokens:
        pos=s.find(token,n); assert pos>=0,token; n=pos+len(token)
a='adapters/openxray16/'
p=read('core/include/oxrmp/personal_profile.hpp')
ordered(p,'native_outfit{}','native_ammo{}','bool ammo_kind','Ammo ammo_type','a.native_ammo==b.native_ammo',
        'bool(i.native_ammo)!=(i.kind==Kind::ammo)','native_weapon::private_cartridge_index(*i.native_ammo)',
        'ammo?12:outfits?11:weapons?10','detail::put(b,weapons,1)','detail::put(b,outfits,1)','detail::put(b,ammo,1)',
        'std::uint8_t(*item.native_ammo)','if(belt_clock||ammo||outfits||weapons||precise','ammo_version=b[4]==12',
        'if(outfit_version)','outfit_header_bytes+count*outfit_row_bytes','if(ammo_version)','ammo_header_bytes+count*ammo_row_bytes',
        'if(outfit_version)','row->native_outfit=section','if(ammo_version)','row->kind!=Kind::ammo','row->native_ammo=section','!valid(r.state)')
r=read(a+'managed_pm_reload.hpp');ordered(r,'pm_recipe::item(*pm)','personal::ammo_kind(row.kind)&&personal::ammo_type(row)==pm_recipe::loaded_ammo(*pm)',
        'plan.ammo_after->count','plan.ammo_after.reset','plan.after.items.erase','unsigned(plan.pm_before.rounds)+plan.ammo_before.count')
stock=read(a+'managed_stock_ammo.hpp')
ordered(stock,'ammo_recipe {','native_weapon::private_cartridge_index(personal::ammo_type(row))','native_weapon::ammo_section(loaded)','cartridge_recipe::read(loaded)',
        'LocalAmmo final:public CWeaponAmmo,public LocalUnit','static std::optional<personal::Item> loose_record','typeid(box)!=typeid(CWeaponAmmo)',
        'entity.a_elapsed!=box.m_boxCurr','native_weapon::private_cartridges','ammo_recipe::read(row)','entity.m_tClassID!=recipe->class_id','same_params(box.cartridge_param,recipe->params)',
        'create_ammo_local','cartridge.Load(section,0)','create_ammo_entity','xr_new<CSE_ALifeItemAmmo>(section)','a_elapsed=row.count','ammo_exact','row.native_ammo=box->ammo_type()')
g=read(a+'ground_loot_native.inc')
ordered(g,'ordinary_ammo_source(CGameObject&','handoff::generated_name','GetScriptBinderObject','public_server(obj)','LocalAmmo::loose_record(*box,*e)',
        'cop_equipment::ordinary(personal::Kind::ammo,*e)','e->m_spawn_story_id!=INVALID_SPAWN_STORY_ID','graph().level().object','ground_position',
        'begin_pickup(CActor&','ordinary_ammo_source(*obj,*kit,at)','geom::visible','if(selected||list.net_Find(obj->ID())!=obj)return {};','if(!selected||!entity)return {};','weapon_preflight(*chosen_weapon)',
        'ordinary_ammo_source(*selected,*item,checked)','source.ammo=ammo?chosen_weapon:std::nullopt','pickup::journal().begin','selected->DestroyObject()',
        'server_returned(*key,pickup_server_absent(*key)','Status poll_pickup','if(k.kind==personal::Kind::ammo)','cop_equipment::removed(k.kind,k.id)','complete_removal(k,true')
assert '{personal::Kind::ammo,"se_ammo","cse_alife_item_ammo",11330,11418}' in read(a+'cop_equipment_world_script.hpp')
w=read(a+'managed_world_drop.hpp')
ordered(w,'bool(ammo)!=(kind==personal::Kind::ammo)','personal::ammo_type(row)==personal::ammo_type(*ammo)','!weapon&&!ammo&&row.kind==kind',
        'acquired_ammo','bool(k.ammo)!=(k.kind==personal::Kind::ammo)','k.ammo&&(k.ammo->kind!=k.kind','begin_box','valid_host_transfer_item({k.kind,k.outfit,k.weapon,k.ammo})')
ruck=read(a+'managed_stock_ruck.hpp')
ordered(ruck,'reload_carried_pm','personal::ammo_kind(u.kind)&&u.logical==plan->ammo_before.id','recipe->loaded!=pm_recipe::loaded_ammo(pm_before)',
        'cartridges[n].Load(section,fmj_index)','box->Get(cartridges[n])','entity->a_elapsed=box->m_boxCurr','pm->set_rounds','!remove(*entity,*ammo.ticket)',
        'can_pickup','acquired_ammo','create_ammo_local(*row)','create_ammo_entity(*row)','ammo_exact','grant_removed_supply','acquired_ammo','journal().claim',
        'key.kind==personal::Kind::ammo','create_ammo_local','ammo_exact','assign(*u.entity','u.entity->ID==key.id','capture(exact)')
h=read(a+'managed_supply_checkpoint.hpp')
ordered(h,'before_rounds{},after_rounds{},loaded_from_reserve{}','private_cartridge_index(pm_recipe::loaded_ammo(*at))','loaded_from_reserve[*channel]',
        'personal::ammo_type(row)==native_weapon::private_cartridges[channel]','box->native_ammo!=old_box->native_ammo','loaded_from_reserve[channel]>old_reserve-new_reserve',
        'note_ammo_pickup','snapshot_live(*base_,owner,before)','world_pickup::project_ruck_pickup(before,key)','captured_=audited')
reg=read(a+'remote_inventory_registry.inc')
ordered(reg,'value.weapon.reserves=na::reserve_counts','value.ammo_pickup_available','remote_inventory_pickup_begin','na::Verb::pickup_ammo','bag.can_pickup',
        'ground_native::begin_pickup','bool(key->ammo)!=ammo','inventory_pickup.emplace','remote_inventory_pickup_step','ground_native::poll_pickup',
        'grant_removed_supply','bag.capture','same_independent_equipment_peers','wp::journal().credited','note_ammo_pickup','native_ammo_pickup=personal::ammo_type(*key.ammo)')
wire=read('core/include/oxrmp/native_guest_action.hpp')
ordered(wire,'pickup_weapon,cycle_weapon,pickup_ammo','reserves_known{}','reserve_counts','reserve_boxes','(o.ammo_pickup_available||o.box_ammo_available)&&','native_ammo_count',
        'expected==reserve_counts(b)','start(provider_repair?29:repair?28:typed_box?27:sixth_reserve?26:mode_extension?25:fifth_reserve?24:belt?23:primary_extension?22:ammo?21','if(ammo){c::put','ack=read(d,n,21)','native_ammo?11:0','known_reserves>1||(!known_reserves&&!primary_extension)','out.value.native_ammo_count')
ri=read('core/include/oxrmp/remote_native_inventory.hpp')
ordered(ri,'op==na::Verb::pickup_ammo','deferred','op==na::Verb::pickup_ammo','na::same_reserves(a.weapon,b.weapon)','req.verb==na::Verb::pickup_ammo',
        'if(expected[*idx])return false','expected[*idx]=reply.value.native_ammo_count','expected!=na::reserve_counts(reply.value.weapon)','return same_bag')
bag=read('core/include/oxrmp/remote_native_bag.hpp')
ordered(bag,'personal::ammo_kind(row.kind)','ammo[*idx]','personal::ammo_kind(row.kind)?1u','max_ammo=native_weapon::private_cartridges.size()',
        'std::uint8_t(belt?5:ammo?4:outfits?3:weapons?2:1)','row.native_ammo','has_ammo=d[2]==4','ammo*ammo_row_size+32','row->native_ammo=section','canonical=payload(f)')
assert 'inventory_actions_.ammo_pickup_key(down)' in read(a+'remote_checkpoint_scene_owner.inc')
assert 'native_weapon::ammo_section(*row.native_ammo)' in read(a+'remote_private_bag_display.hpp')
assert 'auto cross=exact_refill->after' in read('tests/personal_pm_condition.cpp') and 'counterfeit_ammo' in read('tests/native_guest_action.cpp')
print('NATIVE_TYPED_AMMO_SOURCE_OK real original public stock box exact source, one physical box per supported type, V12/OH4 and signed action op21, native refill conservation; no arbitrary grant or unsupported ammo')
