#!/usr/bin/env python3
"""Read-only source proof: actual loose jacket on existing canonical OV13."""
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]
engine=Path(sys.argv[1])
def read(n):return (root/n).read_text()
def stock(n):return (engine/"src/xrGame"/n).read_text(encoding="utf-8-sig")
def ordered(s,*tokens):
    start=0
    for token in tokens:
        idx=s.find(token,start);assert idx>=0,token
        start=idx+len(token)
# Actual ordinary loose stock outfits derive from the inventory item physics
# path, whose net_Spawn requires a genuine kinematic model. No fabricated
# one-bone rigid palette or substitute visual when a local model is missing.
assert "public CCustomOutfit" in stock("StalkerOutfit.h")
assert "public CInventoryItemObject" in stock("CustomOutfit.h")
assert "public CInventoryItem, public CPhysicItem" in stock("inventory_item_object.h")
ordered(stock("inventory_item_object.cpp"),"bool CInventoryItemObject::net_Spawn", "CPhysicItem::net_Spawn(DC)")
ordered(stock("physic_item.cpp"),"bool CPhysicItem::net_Spawn", "smart_cast<IKinematics*>(Visual())", "pK->CalculateBones(TRUE)", "0xffff == abstract->ID_Parent", "setup_physic_shell()", "setVisible(TRUE)")
cap=read("adapters/openxray16/native_world_props_capture.hpp")
ordered(cap,"enum class SourceKind {physical,container,artefact,jacket","return kind==SourceKind::container?Kind::container:Kind::physical;", "inline bool jacket_section", "CLSID_EQUIPMENT_STALKER","managed_supply::jacket_recipe::section","if(jacket_section(obj))return SourceKind::jacket;")
current=cap.split("inline bool visual_current")[1].split("inline std::optional<Birth> prove")[0]
ordered(current,"if(kind==SourceKind::jacket)","obj.cast_inventory_item()","&item->object()==&obj","!obj.H_Parent()","!item->m_pInventory","!obj.object_removed()","obj.getReady()","!obj.getDestroy()","obj.getEnabled()","obj.getVisible()","obj.Visual()")
prove=cap.split("inline std::optional<Birth> prove")[1].split("inline std::optional<corpse_pose::Position> root")[0]
ordered(prove,"obj.Local()","obj.is_spawned()","Level().Objects.net_Find(id)!=&obj","s.host.ID_to_entity(id)","host_world_row(cse,&s.local,s.sim.objects().object(id,true)","kind==SourceKind::jacket","visual_current(obj,kind)","ground_native::visible_jacket(obj,*cse)","obj.cNameVisual()","model_id(mesh)","obj.spawn_time(),kind")
source=read("adapters/openxray16/ground_loot_native.inc")
helper=source.split("bool visible_jacket(CGameObject& obj")[1].split("std::optional<pickup::Key> begin_pickup")[0]
ordered(helper,"#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)","!native::is_host()","!native::shared_campaign()","!ai().alife().initialized()","state().stock_edges.pending(obj.ID())","smart_cast<CInventoryItem*>(&obj)","static_cast<const CSE_Abstract*>(ordinary_jacket_source(obj,*item,at,value))==&expected","#else","return false;")
# Use the exact same genuine loose/pristine source as pickup, never the
# protected ruck, an installed recipe by itself, or a duplicate visual.
ordinary=source.split("CSE_ALifeItem* ordinary_jacket_source")[1].split("bool visible_jacket")[0]
ordered(ordinary,"jacket_native::config(value)","typeid(obj)!=typeid(CStalkerOutfit)","obj.H_Parent()","supply.m_pInventory","!obj.getVisible()","supply.GetCondition()!=1.f","jacket_native::mesh_exists(*config)","GetDefHitTypeProtection","GetHitImmunity","public_server(obj)","jacket_native::native_entity(*e,*config)","e->m_bALifeControl","e->m_bOnline","e->m_tSpawnID!=ALife::_SPAWN_ID(-1)","e->ID_Parent!=UINT16_MAX","sim.graph().level().object(obj.ID(),true)!=e","ground_position(obj,at)","e->match_configuration()")
for forbidden in ("DestroyObject(","H_SetParent(","CreatePhysicsShell(","setVisible(","network", "managed_drop("):
    assert forbidden not in helper, forbidden
collect=cap.split("inline std::optional<Rows> collect")[1]
ordered(collect,"const auto k=source_kind(*obj)","const auto birth=prove(*source,*obj,*k)","prior->second.birth==*birth","id=++issued","visual_current(*obj,*k)","obj->Visual()->dcast_PKinematics()","const auto cm=root(*obj)","const auto actual=prove(*source,*obj,candidate.slot.birth.kind)","if(!actual||!(*actual==candidate.slot.birth))continue;","observe(*obj,candidate.slot,candidate.cm)","owner.slots=std::move(next)")
ordered(cap,"inline std::optional<Row> observe", "k->dcast_RenderVisual()!=visual", "native_rig::signature(*k)", "LL_GetBonesVisible()", "native_rig::orientation(obj.XFORM())", "native_rig::capture(bone)", "LL_GetTransform_R(i)", "Row result{wire_kind(slot.birth.kind),std::move(row)}")
# Real ownership/destroy edge retires prior placement even if the native ID
# and pointer survive a host pickup/drop between two canonical scans.
parent=source.split("void stock_parent_changing")[1].split("void stock_destroying")[0]
ordered(parent,"if(native_world_props::jacket_section(obj)||native_world_props::echo_section(obj))native_world_props::forget(obj.ID());","pickup::journal().parent_changing","ordinary_metadata")
ordered(source.split("void stock_destroying")[1],"native_world_props::forget(obj.ID())")
pick=source.split("std::optional<pickup::Key> begin_pickup")[1].split("namespace {")[0]
ordered(pick,"selected->DestroyObject()","server_returned(*key,pickup_server_absent(*key)","if(jacket||echo||medusa||weapon||ammo)native_world_props::forget(key->id);")
assert "native_world_props::forget(local);" in read("adapters/openxray16/campaign_native.hpp")
# Old wire peers: only existing OV13 physical kind, exact model/rig, no new
# section value in legacy six-item ground catalog, no collision or GO spawn.
wire=read("core/include/oxrmp/native_world_props.hpp")
assert "enum class Kind:std::uint8_t {physical=1,container=2};" in wire and "'O','V',13" in wire
assert "novice_outfit" not in read("core/include/oxrmp/ground_loot.hpp")
render=read("adapters/openxray16/native_world_props_display.hpp")
assert "pose_.bind(*k,row)" in render and "model_id(path)==p.model" in render and "spatial_unregister()" in render
assert "net_Register" not in render and "net_Spawn" not in render
assert "withdrew_visible_source(source,native_world_props_visible,*stage.last)" in read("net/src/native_world_props_impl.inc")
print("NATIVE_JACKET_WORLD_VIEW_SOURCE_OK actual stock loose/pristine jacket, same pickup witness, real installed skeletal palette, placement retirement, unchanged OV13/OV5")
