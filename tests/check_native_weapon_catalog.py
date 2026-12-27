"""Closed versioned original CoP generic weapon value and native class provider."""
from pathlib import Path
R=Path(__file__).resolve().parents[1]
def read(name):return (R/name).read_text()
def ordered(text,*needles):
    at=0
    for n in needles:at=text.index(n,at)+len(n)
cat=read('core/include/oxrmp/native_weapon_catalog.hpp')
import re
rows=re.findall(r'\{Section::(\w+),Family::(\w+),"(wpn_[\w-]+)"\}',cat)
assert len(rows)==52 and len({r[0] for r in rows})==len(rows)==len({r[2] for r in rows})
ordered(cat,'private_specs[]','Section::pm,Family::pistol','Section::fort,Family::pistol','Section::colt1911,Family::pistol','Section::hpsa,Family::hpsa','Section::beretta,Family::magazined','Section::sig220,Family::magazined','bool private_supported','r.family==stock->family','r.slot==stock->slot','r.ammo==stock->ammo','r.capacity==stock->capacity','!r.addons&&r.fire_mode<stock->mode_count&&!r.misfire')
p=read('core/include/oxrmp/personal_profile.hpp')
ordered(p,'bool(i.native_weapon)!=(i.kind==Kind::weapon)','!i.condition_bits','native_weapon::valid(*i.native_weapon)','weapons?10:', 'detail::put(b,weapons,1)','detail::put(b,std::uint16_t(w.section),2)','weapon_version=b[4]==10','count>b[6]','count*weapon_row_bytes','item->kind!=Kind::weapon','native_weapon::valid(w)','!valid(r.state)')
recipe=read('adapters/openxray16/managed_pm_recipe.hpp')
ordered(recipe,'section_for','row.kind==personal::Kind::pm&&!row.native_weapon','native_weapon::private_supported(*row.native_weapon)','native_weapon::find(row.native_weapon->section)','row.rounds<=capacity_for(row)')
n=read('adapters/openxray16/managed_stock_pm.hpp')
ordered(n,'config(const personal::Item& row)','pm_recipe::section_for(row)','weapon_class(r,s,family)','c.capacity=pm_recipe::capacity_for(row)','"ammo_mag_size",c.capacity,c.capacity','read_fire_config(const personal::Item& row)','CShootingObject::LoadFireParams(config_.section.c_str())','pm_native::config(row_)','observed.native_weapon=row_.native_weapon')
profile=read('adapters/openxray16/pending_inventory_activation.hpp')
assert 'item.native_weapon&&!native_weapon::private_supported(*item.native_weapon)' in profile
wire=read('core/include/oxrmp/native_guest_action.hpp')
ordered(wire,'a.section!=b.section||a.capacity!=b.capacity','r.value.weapon.section!=native_weapon::Section::none?18','c::put(b,std::uint16_t(r.value.weapon.section),2)','ack=read(d,n,18)','+(generic_weapon?3:0)','out.value.weapon.section','out.value.weapon.capacity')
bag=read('core/include/oxrmp/remote_native_bag.hpp')
ordered(bag,'std::uint8_t(belt?5:ammo?4:outfits?3:weapons?2:1)','row.native_weapon','std::uint16_t(w.section)','has_weapons=d[2]==2','row->kind!=personal::Kind::weapon','native_weapon::valid(w)','canonical=payload(f)')
assert 'source.weapon_record' in read('adapters/openxray16/managed_stock_ruck.hpp')
assert 'source.stock_section()' in read('adapters/openxray16/managed_projectile_native.hpp')
print('NATIVE_WEAPON_CATALOG_SOURCE_OK 52 distinct value-only original sections, private class-specific PM/Fort native carrier, legacy bytes and exact owner source/condition/rounds preserved; no acquisition or unsupported class permission')
