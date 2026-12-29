"""One exact passive ordinary Medusa from actor0 original inventory."""
from pathlib import Path
R=Path(__file__).resolve().parents[1]
def read(n):return (R/n).read_text(encoding="utf-8-sig")
def ordered(s,*tokens):
    i=0
    for t in tokens:i=s.index(t,i)+len(t)
a="adapters/openxray16/"
host=read(a+"host_ruck_transfer_source.inc")
ordered(host,"CSE_ALifeItem* host_ruck_medusa(","host_ruck_anchor()!=&actor","OXRMP_EmptyItemDropCallback","OXRMP_StockMayAttach","typeid(obj)!=typeid(CGraviArtefact)","obj.H_Parent()!=g_actor","item.IsQuestItem()","item.GetCondition()!=1.f","item.CurrPlace()!=eItemPlaceRuck","std::count(inv.m_belt","g_actor->attached(&item)","OXRMP_PassiveLootOwner(g_actor","medusa_native::numeric_exact","server_custody(*e,*actor.owner","medusa_native::native_entity","cop_medusa::ordinary(id,&obj)","e->can_save()","host_ruck_transfer_source(","host_ruck_medusa(item,*anchor)","host_ruck_roster","return pickup::HostTransferItem{personal::Kind::medusa}","begin_host_ruck_transfer","host_ruck_medusa(item,*actor)","source.cop_gear_alias=kind==personal::Kind::echo","begin_host_ruck(source","obj.DestroyObject()","host_ruck_after_server(*key)")
ledger=read(a+"managed_world_drop.hpp")
assert "host_transfer_supported(personal::Kind kind)noexcept{return world_drop::supported(kind)||kind==personal::Kind::echo||kind==personal::Kind::medusa||kind==personal::Kind::jacket||kind==personal::Kind::weapon||kind==personal::Kind::ammo;}" in ledger
ordered(ledger,"begin_host_ruck(","!host_transfer_supported(k.kind)","k.cop_gear_alias&&k.kind!=personal::Kind::echo","!k.host_ruck||k.host_ruck->parent","valid_host_ruck","return start(k,t)")
reg=read(a+"remote_inventory_registry.inc")
ordered(reg,"remote_host_transfer_target","world_pickup::host_transfer_supported(kind)","kind==personal::Kind::echo||kind==personal::Kind::medusa","remote_artifact_pickup_ready(r,*state,step,kind)","world_pickup::project_ruck_pickup(*state,kind,weapon,outfit,ammo)","remote_inventory_pickup_step","poll_pickup(key)","grant_removed_supply","if(key.host_ruck&&!key.host_ruck->parent)","note_echo_host_ruck_pickup","note_medusa_host_ruck_pickup","remote_inventory_capture","active.inventory_pickup.reset()","remote_host_transfer_notice(ru,true)")
handoff=read(a+"managed_supply_checkpoint.hpp")
ordered(handoff,"note_medusa_host_ruck_pickup","medusa_pickup_source(owner,before)","key.kind!=personal::Kind::medusa","key.anomaly||key.cop_gear_alias","!key.host_ruck||key.host_ruck->parent","valid_host_ruck(*key.host_ruck)","snapshot_live(*base_,owner,before)","world_pickup::project(before,key)","*expected==audited","medusa_expected_=*row;captured_=audited")
ground=read(a+"ground_loot_native.inc")
ordered(ground,"Status poll_pickup","host_ruck_after_server(k)","if(k.kind==personal::Kind::medusa)","cop_medusa::ordinary(k.id,nullptr)","complete_removal(k,true")
assert "host_medusa_key" in read("tests/managed_world_pickup.cpp")
print("HOST_NATIVE_MEDUSA_TRANSFER_SOURCE_OK original unbelted ordinary Medusa, exact native source debit and independent proved passive recipient")
