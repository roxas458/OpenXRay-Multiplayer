"""Existing pristine passive actor0 Sunrise: never reinterpret wear or class."""
from pathlib import Path
R=Path(__file__).resolve().parents[1]
def read(n):return (R/n).read_text(encoding="utf-8-sig")
def ordered(s,*tokens):
    i=0
    for t in tokens:i=s.index(t,i)+len(t)
a="adapters/openxray16/"
host=read(a+"host_ruck_transfer_source.inc")
ordered(host,"CSE_ALifeItem* host_ruck_sunrise(","host_ruck_anchor()!=&actor","OXRMP_EmptyItemDropCallback","OXRMP_StockMayAttach","jacket_native::config(personal::OutfitSection::sunrise)","typeid(obj)!=typeid(CStalkerOutfit)","item.IsQuestItem()","item.GetCondition()!=1.f","item.CurrPlace()!=eItemPlaceRuck","inv.ItemFromSlot(OUTFIT_SLOT)==&item","g_actor->attached(&item)","g_actor->GetOutfit()==outfit","GetDefHitTypeProtection","server_custody(*e,*actor.owner","e->m_fCondition!=1.f","cop_equipment::ordinary(personal::Kind::jacket","e->can_save()","host_ruck_transfer_source(","host_ruck_sunrise(item,*anchor)","host_ruck_roster","return personal::Kind::jacket","begin_host_ruck_transfer","host_ruck_sunrise(item,*actor)","source.outfit=pickup::host_transfer_outfit(kind)","begin_host_ruck(source","obj.DestroyObject()","host_ruck_after_server(*key)")
ledger=read(a+"managed_world_drop.hpp")
ordered(ledger,"bool host_transfer_supported(personal::Kind kind)","world_drop::supported(kind)||kind==personal::Kind::echo||kind==personal::Kind::medusa||kind==personal::Kind::jacket","host_transfer_outfit(personal::Kind kind)","personal::OutfitSection::sunrise")
ordered(ledger,"begin_host_ruck(","!host_transfer_supported(k.kind)","k.outfit!=host_transfer_outfit(k.kind)","!k.host_ruck||k.host_ruck->parent","valid_host_ruck","return start(k,t)")
reg=read(a+"remote_inventory_registry.inc")
ordered(reg,"remote_host_transfer_target","world_pickup::host_transfer_supported(kind)","host_transfer_outfit(kind)","jacket_native::config(","sunrise_pickup_source","world_pickup::project(*state,kind,{},outfit)","remote_host_transfer_begin","host_transfer_outfit(intent.kind)","bag.can_pickup(*before","intent.kind,{},outfit","key->outfit!=outfit","remote_inventory_pickup_step","poll_pickup(key)","grant_removed_supply","if(key.outfit)","note_sunrise_host_ruck_pickup","remote_inventory_capture","active.inventory_pickup.reset()","remote_host_transfer_notice(ru,true)")
native=read(a+"native_guest_registry.hpp")
ordered(native,"stock_menu_transfer_targets","host_ruck_transfer_source(item)","can_pickup(*state","},*kind,{},managed_supply::world_pickup::host_transfer_outfit(*kind))")
handoff=read(a+"managed_supply_checkpoint.hpp")
ordered(handoff,"note_sunrise_host_ruck_pickup","sunrise_pickup_source(owner,before)","key.kind!=personal::Kind::jacket","key.outfit!=personal::OutfitSection::sunrise","!key.host_ruck||key.host_ruck->parent","valid_host_ruck(*key.host_ruck)","snapshot_live(*base_,owner,before)","world_pickup::project(before,key)","*expected==audited","row->native_outfit!=key.outfit","jacket_recipe::owned_item(*row)","jacket_expected_=*row;captured_=audited")
assert "host_sunrise_key" in read("tests/managed_world_pickup.cpp")
print("HOST_NATIVE_SUNRISE_TRANSFER_SOURCE_OK pristine original passive Sunrise source, explicit outfit descriptor, confirmed real recipient and original menu")
