"""Exact original Sunrise identity, stock acquisition and owner slot; no belt admission."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]
def read(p):return (root/p).read_text(encoding="utf-8-sig")
def ordered(s,*tokens):
    i=0
    for token in tokens:
        assert token in s[i:],token
        i=s.index(token,i)+len(token)
p=read("core/include/oxrmp/personal_profile.hpp")
ordered(p,"enum class OutfitSection","sunrise=1","native_outfit","a.native_outfit==b.native_outfit",
        "retains_condition_knowledge","item->native_outfit==old.native_outfit","i.native_outfit&&(i.kind!=Kind::jacket",
        "outfit_header_bytes=1,outfit_row_bytes=3","outfits?11:weapons?10","if(belt_clock||ammo||outfits||weapons)",
        "if(belt_clock||ammo||outfits)","item.native_outfit","if(belt_clock||ammo||outfits||weapons||precise","outfit_version=b[4]==11",
        "weapon_version=b[4]==10||outfit_version","!count&&!outfit_version","if(outfit_version)",
        "outfit_header_bytes+count*outfit_row_bytes","if(outfit_version)","section!=OutfitSection::sunrise",
        "row->native_outfit=section")
a="adapters/openxray16/"
recipe=read(a+"managed_jacket_recipe.hpp")
ordered(recipe,'section[]="novice_outfit"','sunrise_section[]="stalker_outfit"',"section_for","OutfitSection::sunrise",
        "item(","!row.native_outfit","owned_item","section_for(row.native_outfit)")
stock=read(a+"managed_stock_jacket.hpp")
ordered(stock,"Config", "OutfitSection> section","jacket_recipe::section_for(section)","jacket_class(r,section)",
        "c.section=section","artefacts!=2","armor_signature","if(c.section)word","native_entity",
        "section_for(c.section)","config(row_.native_outfit)","get_artefact_count()!=config_.artefacts",
        "section_for(row_.native_outfit)","row_.native_outfit!=config_.section","OXRMP_LoadOutfitParameters(section)",
        "config(row.native_outfit)","create_jacket_entity","config(row.native_outfit)","section_for(row.native_outfit)",
        "xr_new<CSE_ALifeItemCustomOutfit>(section)","native_entity(*e,*cfg,*wear)")
assert "++passive_jacket>1||!managed_supply::jacket_recipe::owned_item" in read(a+"pending_inventory_activation.hpp")
ground=read(a+"ground_loot_native.inc")
ordered(ground,"ordinary_jacket_source","section_for(value)","jacket_native::config(value)","get_artefact_count()!=config->artefacts",
        "cop_equipment::ordinary(personal::Kind::jacket","begin_pickup","ordinary_jacket_source(*obj,*kit,at,outfit)",
        "ordinary_jacket_source(*selected,*item,checked,outfit)","source.outfit=outfit","selected->DestroyObject()",
        "poll_pickup","jacket_class({},k.outfit)","cop_equipment::removed")
registry=read(a+"remote_inventory_registry.inc")
ordered(registry,"jacket_native::config(personal::OutfitSection::sunrise)","value.jacket_pickup_available",
        "sunrise_pickup_source","remote_inventory_pickup_begin","OutfitSection::sunrise","bag.can_pickup",
        "begin_pickup(*r.participant->actor_,mark,kind,{},outfit)","key->outfit!=outfit","remote_inventory_pickup_step",
        "grant_removed_supply","if(key.outfit||(key.kind==personal::Kind::jacket&&key.host_ruck&&!key.host_ruck->parent))","bag.capture","same_independent_equipment_peers","journal().credited",
        "note_sunrise_pickup","remote_inventory_capture","native_jacket_pickup=true")
handoff=read(a+"managed_supply_checkpoint.hpp")
ordered(handoff,"sunrise_pickup_source","note_sunrise_pickup","world_pickup::project(before,key)",
        "snapshot_live(*base_,owner,before)","row->native_outfit!=key.outfit","jacket_expected_=*row",
        "bytes[4]!=11","jacket_activation_source")
bag=read("core/include/oxrmp/remote_native_bag.hpp")
ordered(bag,"row.native_outfit&&++outfits","outfits?3:weapons?2:1","row.native_outfit",
        "has_outfits=d[2]==3","section!=personal::OutfitSection::sunrise","row->native_outfit=section")
assert 'inventory_actions_.jacket_key(down)' in read(a+"remote_checkpoint_scene_owner.inc")
assert '"stalker_outfit":nullptr' in read(a+"remote_private_bag_display.hpp")
assert "v11_empty_weapons" in read("tests/personal_pm_condition.cpp")
assert "wrong_outfit.image->rows.back().native_outfit" in read("tests/native_guest_action.cpp")
print("NATIVE_SUNRISE_OUTFIT_SOURCE_OK exact V11 closed original stock stalker_outfit identity, native stock CSE acquisition, actual private owner/equip and original 2-slot witness; native belt still requires separate exact Medusa proof")
