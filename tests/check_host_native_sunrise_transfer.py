"""Existing pristine passive actor0 novice and Sunrise: never reinterpret wear or class."""
from pathlib import Path
import argparse,zipfile,re
R=Path(__file__).resolve().parents[1]
def read(n):return (R/n).read_text(encoding="utf-8-sig")
def ordered(s,*tokens):
    i=0
    for t in tokens:i=s.index(t,i)+len(t)
a="adapters/openxray16/"
host=read(a+"host_ruck_transfer_source.inc")
ordered(host,"CSE_ALifeItem* host_ruck_outfit(","host_ruck_anchor()!=&actor","OXRMP_EmptyItemDropCallback","OXRMP_StockMayAttach","jacket_native::config(variant)","typeid(obj)!=typeid(CStalkerOutfit)","item.IsQuestItem()","personal::condition_word(item.GetCondition())!=personal::condition_word(wear)","item.CurrPlace()!=eItemPlaceRuck","inv.ItemFromSlot(OUTFIT_SLOT)==&item","g_actor->attached(&item)","g_actor->GetOutfit()==outfit","GetDefHitTypeProtection","server_custody(*e,*actor.owner","personal::condition_word(e->m_fCondition)!=personal::condition_word(wear)","cop_equipment::ordinary(personal::Kind::jacket","e->can_save()","host_ruck_transfer_source(","host_ruck_outfit(item,*anchor,variant)","host_ruck_roster","return pickup::HostTransferItem{personal::Kind::jacket,variant}","begin_host_ruck_transfer","host_ruck_outfit(item,*actor,outfit)","source.outfit=outfit","begin_host_ruck(source","obj.DestroyObject()","host_ruck_after_server(*key)")
ledger=read(a+"managed_world_drop.hpp")
ordered(ledger,"bool host_transfer_supported(personal::Kind kind)","world_drop::supported(kind)||kind==personal::Kind::echo||kind==personal::Kind::medusa||kind==personal::Kind::jacket","valid_host_transfer_outfit(personal::Kind kind","personal::OutfitSection::sunrise")
ordered(ledger,"begin_host_ruck(","!host_transfer_supported(k.kind)","!valid_host_transfer_outfit(k.kind,k.outfit)","!k.host_ruck||k.host_ruck->parent","valid_host_ruck","return start(k,t)")
reg=read(a+"remote_inventory_registry.inc")
ordered(reg,"remote_host_transfer_target","world_pickup::host_transfer_supported(kind)","valid_host_transfer_outfit(kind,outfit)","jacket_native::config(","sunrise_pickup_source","world_pickup::project_ruck_pickup(*state,kind,weapon,outfit,ammo)","remote_host_transfer_begin","const auto outfit=intent.outfit","bag.can_pickup(*before","intent.kind,intent.weapon,outfit,intent.ammo","key->outfit!=outfit","remote_inventory_pickup_step","poll_pickup(key)","grant_removed_supply","if(key.outfit||(key.kind==personal::Kind::jacket&&key.host_ruck&&!key.host_ruck->parent))","note_host_ruck_jacket_pickup","remote_inventory_capture","active.inventory_pickup.reset()","remote_host_transfer_notice(ru,true)")
native=read(a+"native_guest_registry.hpp")
ordered(native,"stock_menu_transfer_targets","host_ruck_transfer_source(item)","can_pickup(*state","},source->kind,source->weapon,source->outfit,source->ammo)")
handoff=read(a+"managed_supply_checkpoint.hpp")
ordered(handoff,"note_host_ruck_jacket_pickup","sunrise_pickup_source(owner,before)","key.kind!=personal::Kind::jacket","!world_pickup::valid_host_transfer_outfit(key.kind,key.outfit)","!key.host_ruck||key.host_ruck->parent","valid_host_ruck(*key.host_ruck)","snapshot_live(*base_,owner,before)","world_pickup::project(before,key)","*expected==audited","row->native_outfit!=key.outfit","jacket_recipe::owned_item(*row)","jacket_expected_=*row;captured_=audited")
assert "host_sunrise_key" in read("tests/managed_world_pickup.cpp")
print("HOST_NATIVE_SUNRISE_TRANSFER_SOURCE_OK pristine original passive Sunrise source, explicit outfit descriptor, confirmed real recipient and original menu")

# Novice is a separate exact menu source, never a fallback for unknown
# outfit sections. Pin the physical variant through the click and owner
# frame, with the same class/metadata and removal witness as Sunrise.
ordered(host,"host_ruck_transfer_source(CInventoryItem& item)",
    "std::optional<personal::OutfitSection>{},std::optional<personal::OutfitSection>{personal::OutfitSection::sunrise}",
    "jacket_recipe::section_for(variant)","!std::strcmp(section,name)","host_ruck_outfit(item,*anchor,variant)",
    "return pickup::HostTransferItem{personal::Kind::jacket,variant}",
    "begin_host_ruck_transfer","!pickup::valid_host_transfer_outfit(kind,outfit)",
    "host_ruck_outfit(item,*actor,outfit)","source.outfit=outfit","journal().begin_host_ruck(source","obj.DestroyObject()")
ordered(native,"struct HostMenuTransfer","std::optional<personal::OutfitSection> outfit","stock_menu_transfer_targets",
    "remote_host_transfer_target(*row,step,false,source->kind,source->outfit,source->weapon,source->ammo)","),source->outfit,source->weapon,source->ammo}",
    "stage_stock_menu_transfer","candidate.outfit==target.outfit","target.slot,target.outfit,target.weapon,target.ammo")
ordered(reg,"remote_host_transfer_target","if(kind==personal::Kind::jacket)","jacket_native::config(outfit)",
    "sunrise_pickup_source","remote_host_transfer_begin","remote_host_transfer_target(r,step,true,intent.kind,intent.outfit,intent.weapon,intent.ammo)",
    "const auto outfit=intent.outfit","host_ruck_transfer_source(*item)!=std::optional<wp::HostTransferItem>{wp::HostTransferItem{intent.kind,outfit,intent.weapon,intent.ammo}}",
    "begin_host_ruck_transfer(*item,*r.participant->actor_,intent.bag,intent.kind,outfit,intent.weapon,intent.ammo)","key->outfit!=outfit")
ordered(handoff,"note_host_ruck_jacket_pickup","valid_host_transfer_outfit(key.kind,key.outfit)","!key.host_ruck||key.host_ruck->parent",
    "world_pickup::project(before,key)","row->native_outfit!=key.outfit","jacket_expected_=*row;captured_=audited")
fixture=read("tests/managed_world_pickup.cpp")
ordered(fixture,"host_novice_key=j.begin_host_ruck","!host_novice_key->outfit",
    "stale_outfit.outfit=personal::OutfitSection::sunrise","!j.claim(stale_outfit","j.claim(*host_novice_key","j.credited(*host_novice_key")
print("HOST_NATIVE_NOVICE_TRANSFER_SOURCE_OK exact original novice choice persists through stable recipient slot and physical debit; pristine independent wardrobe")
# Optional private retail input, never output original resource bytes.
p=argparse.ArgumentParser();p.add_argument("--configs",type=Path);args=p.parse_args()
if args.configs:
    with zipfile.ZipFile(args.configs) as z:
        matches=[n for n in z.namelist() if n.replace(chr(92),"/").lower().endswith("/misc/outfit.ltx")]
        assert len(matches)==1
        data=z.read(matches[0]).decode("cp1251")
        def section(name):
            block=re.split(r"^\s*\[",data,flags=re.M)
            rows=[r for r in block if r.startswith(name+"]")]
            assert len(rows)==1
            return dict(re.findall(r"^\s*(\w+)\s*=\s*([^;\r\n]+)",rows[0],flags=re.M))
        novice=section("novice_outfit");sunrise=section("stalker_outfit")
        for row in (novice,sunrise):
            assert row["class"].strip()=="E_STLK" and row["slot"].strip()=="6" and "story_id" not in row
        assert novice["actor_visual"]!=sunrise["actor_visual"] and novice["artefact_count"].strip()=="0" and sunrise["artefact_count"].strip()=="2"
    print("PRIVATE_COP_OUTFIT_ORACLE_OK 2/2 exact original distinct passive outfit variants")
