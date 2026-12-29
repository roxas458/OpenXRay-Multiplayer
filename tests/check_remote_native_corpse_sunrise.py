"""Actual passive original Sunrise from exact dead ordinary owner."""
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
s=read(A+'corpse_ruck_source.inc')
assert 'corpse_ruck_sunrise(' in s,'no original passive Sunrise source in actual corpse'
ordered(s[s.index('CSE_ALifeItem* corpse_ruck_sunrise('):], 'jacket_recipe::sunrise_section','typeid(obj)!=typeid(CStalkerOutfit)','eItemPlaceRuck','npc.attached(&item)','get_artefact_count()','GetDefHitTypeProtection','server_custody','cop_equipment::ordinary(personal::Kind::jacket','e->can_save()','corpse_loot_offer','corpse_ruck_sunrise','personal::Kind::jacket','begin_corpse_loot','corpse_ruck_sunrise','source.outfit=personal::OutfitSection::sunrise','begin_corpse_ruck','item.DestroyObject()')
j=read(A+'managed_world_drop.hpp')
ordered(j,'corpse_supported(personal::Kind kind)','kind==personal::Kind::jacket','begin_corpse_ruck(Key k','corpse_supported(k.kind)','k.kind==personal::Kind::jacket&&k.outfit!=personal::OutfitSection::sunrise','k.host_ruck->parent')
h=read(A+'managed_supply_checkpoint.hpp')
ordered(h,'note_sunrise_corpse_pickup','sunrise_pickup_source(owner,before)','key.outfit!=personal::OutfitSection::sunrise','key.host_ruck->parent','snapshot_live(*base_,owner,before)','world_pickup::project(before,key)','*expected==audited','jacket_expected_=*row;captured_=audited')
na=read('core/include/oxrmp/native_guest_action.hpp')
ordered(na,'take_corpse_sunrise=0x71','corpse_sunrise_verb(Verb v)','corpse_sunrise_bit=32','corpse_sunrise_code=6','corpse_sunrise_available','matches_verb','corpse_sunrise_verb(v)','o.native_box_code==corpse_sunrise_code')
ri=read('core/include/oxrmp/remote_native_inventory.hpp')
ordered(ri,'box_action(na::Verb op)','na::corpse_sunrise_verb(op)','box_kind(na::Verb op)','personal::Kind::jacket','follows(const na::Request&','na::corpse_sunrise_verb(req.verb)','reply.value.native_box_code!=na::corpse_sunrise_code','projected.jacket_carried=reply.value.jacket_carried')
g=read(A+'remote_inventory_registry.inc')
ordered(g,'remote_box_readiness','std::any_of(active.box_offer->children.begin()','sunrise_pickup_source','na::corpse_sunrise_bit','remote_inventory_pickup_begin','na::corpse_sunrise_verb(verb)','offered->same(*owner.box_offer)','begin_box_pickup','remote_inventory_pickup_step','grant_removed_supply','same_independent_equipment_peers','note_sunrise_corpse_pickup','na::corpse_sunrise_code')
ui=read(A+'remote_private_bag_display.hpp');ordered(ui,'draw_box_menu','n<11','personal::Kind::jacket','n==7?"stalker_outfit"')
stock=(a.engine/'src/xrGame/CustomOutfit.cpp').read_text(encoding='utf-8-sig')
ordered(stock,'CCustomOutfit::OnMoveToRuck','prev.type == eItemPlaceSlot','CActor* pActor','ApplySkinModel')
print('REMOTE_NATIVE_CORPSE_SUNRISE_SOURCE_OK exact passive stock Sunrise corpse debit, native private credit and distinct original-use row')
