#!/usr/bin/env python3
"""Read-only actual passive Echo custody, detached callback inverse and world acquisition."""
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]
engine=Path(sys.argv[1])
def read(n):return (root/n).read_text()
def stock(n):return (engine/"src"/n).read_text(encoding="utf-8-sig")
def ordered(s,*tokens):
    start=0
    for token in tokens:
        idx=s.find(token,start);assert idx>=0,token
        start=idx+len(token)
assert "ADD(CSimpleDetector, CSE_ALifeItemDetector, CLSID_DETECTOR_SIMPLE" in stock("xrServerEntities/object_factory_register.cpp")
assert "CSimpleDetector::CSimpleDetector() { m_artefacts.m_af_rank = 1; }" in stock("xrGame/SimpleDetector.cpp")
assert 'm_ef_detector_type = pSettings->r_u32(caSection, "ef_detector_type")' in stock("xrServerEntities/xrServer_Objects_ALife_Items.cpp")
# Actual stock detector lists register two Feel::Touch callbacks by default;
# protected preparation uses existing detached pure_relcase sentinel instead.
assert "public Feel::Touch" in stock("xrGame/CustomDetector.h")
assert "pure_relcase(&Touch::feel_touch_relcase)" in stock("xrEngine/Feel_Touch.cpp")
assert "relcase_register" in stock("xrEngine/pure_relcase.h") and "relcase_unregister" in stock("xrEngine/pure_relcase.cpp")
prepared=read("tools/patch_prepared_guest_actor.py");assert "register_callback = true) : m_ID(-1)" in prepared and "if (g_pGameLevel && m_ID >= 0)" in prepared
patch=read("tools/patch_host_resources.py")
ordered(patch,"OXRMP_UnregisteredRelcase() const noexcept { return m_ID < 0; }","OXRMP_UnregisteredTouch()","CDetectList() = default","CDetectList(bool detached) : Feel::Touch(detached)","OXRMP_DetachedEmpty()","m_TypesMap.empty()","m_ItemInfos.empty()","feel_touch_disable.empty()","CZoneList(bool detached)","CAfList(bool detached)","CCustomDetector(bool detached) : m_artefacts(detached), m_zones(detached)","CCustomDetector() = default","OXRMP_StockLooseDetectorOff","OXRMP_LoadDetectorParameters(section)","CSimpleDetector(bool detached) : CCustomDetector(detached)")
# Stock Load extracts the same four original numeric fields, but protected
# detector takes no stock active maps, sound, UI or reveal effects.
stock_det=stock("xrGame/CustomDetector.cpp")
ordered(stock_det,"void CCustomDetector::Load","m_animation_slot = 7","inherited::Load(section)","m_fAfDetectRadius","m_fRadius","m_fAfVisRadius","m_fDecayRate","m_zones.load","m_artefacts.load","m_sounds.LoadSound")
ordered(stock_det,"void CCustomDetector::TurnDetectorInternal(bool on)","m_bWorking = on","if (on && !m_ui)","CreateUI()","if (on)","UpdateNightVisionMode(on)")
recipe=read("adapters/openxray16/managed_echo_recipe.hpp");assert 'section[]="detector_simple"' in recipe and 'row.kind==personal::Kind::echo&&row.count==1&&row.condition==1000&&!row.rounds&&!row.condition_bits' in recipe
h=read("adapters/openxray16/managed_stock_echo.hpp")
ordered(h,"echo_recipe::section","cartridge_recipe::echo_class(r)",'"ef_detector_type",1,1','"visual"','"hud"','"immunities_sect"',"DETECTOR_SLOT-1",'"af_radius"','"radius"','"af_vis_radius"','"decay_rate"',"native_entity","CSE_ALifeItemDetector","typeid(*e)==typeid(CSE_ALifeItemDetector)","e->m_fCondition==1.f","e->m_ef_detector_type==1","e->get_visual()","mesh_exists","class LocalEcho final:public CSimpleDetector,public LocalUnit","CSimpleDetector(true)","OXRMP_DetachedEmpty()","slot_exact()","CurrSlot()==NO_ACTIVE_SLOT","resources_exact()","!slot_exact()","OXRMP_StockLooseDetectorOff","CHudItemObject::_construct()","m_ready_to_destroy=false","m_ItemCurrPlace.base_slot_id=DETECTOR_SLOT","RenderHud(FALSE)","SetState(eHidden)","SetNextState(eHidden)","CHitImmunity::LoadImmunities","OXRMP_LoadDetectorParameters(echo_recipe::section)","renderer->model_Create","renderable.visual=model_","renderable.invisible=true","~LocalEcho","!detached_lists()||equipped_||m_bWorking||m_ui","model_Delete","bool ActivateItem()override{return false;}","!slot_exact()","personal::Kind::echo,1,1000,0","create_echo_entity","xr_new<CSE_ALifeItemDetector>","e->init()","echo_exact")
native_code="\n".join(line.split("//",1)[0] for line in h.splitlines())
for forbidden in ("ToggleDetector(","Scan(","SwitchVisibility(","g_player_hud", "net_Spawn(","m_zones.load(","m_sounds.LoadSound("):
    assert forbidden not in native_code,forbidden
assert 'm_artefacts.load(echo_recipe::section,"af"' in h and "},false);" in h
# Pinned CPhysicItem only initialized m_ready_to_destroy in reinit(), which
# these protected constructors intentionally skip. Explicit native default.
phys=stock("xrGame/physic_item.cpp");ordered(phys,"CPhysicItem::CPhysicItem() { init(); }","void CPhysicItem::init() { m_pPhysicsShell = 0; }","void CPhysicItem::reinit()","m_ready_to_destroy = false;")
for n in ("managed_stock_ruck.hpp","managed_stock_ammo.hpp","managed_stock_pm.hpp","managed_stock_jacket.hpp","managed_stock_echo.hpp"):
    assert "m_ready_to_destroy=false;" in read("adapters/openxray16/"+n),n
policy=read("adapters/openxray16/pending_inventory_activation.hpp")
ordered(policy,"state.outfit||(state.detector&&state.hand)","passive_echo=0","item.kind==personal::Kind::echo","++passive_echo>1","echo_recipe::item(item)","legacy_state","row.kind==personal::Kind::echo")
ruck=read("adapters/openxray16/managed_stock_ruck.hpp")
ordered(ruck,"echo=u.kind==personal::Kind::echo","(pm&&in_escrow&&(!pending_||!pending_->host_gear||!remote_native_gift::public_carrier_row(*pending_->host_gear)))||(ammo&&in_escrow&&(!pending_||!pending_->host_ammo))","else if(echo)","echo_exact(*u.local,e,u.logical)","echo=row.kind==personal::Kind::echo","create_echo_local(row)","create_echo_entity(row)","echo_exact(*next.back().local","u.kind==personal::Kind::echo","echo_exact(*u.local","can_pickup","world_pickup::project_ruck_pickup(expected,kind,weapon,outfit,ammo)","else if(echo)","create_echo_local(*row)","create_echo_entity(*row)","grant_removed_supply","journal().claim","else if(key.kind==personal::Kind::echo)","create_echo_local(*row)","create_echo_entity(*row)","echo_exact(*local,*e,logical)","assign(*u.entity","u.entity->ID==key.id","capture(exact)")
wd=read("adapters/openxray16/managed_world_drop.hpp")
ordered(wd,"echo_known{},echo_carried{}","echo=count_kind(s,personal::Kind::echo)","echo>1","echo!=0","promotion_supported(personal::Kind kind)","return supported(kind)||kind==personal::Kind::jacket||kind==personal::Kind::echo;","project_echo(const personal::State& before)","!promotion_supported(kind)","namespace oxrmp::managed_supply::world_pickup","world_drop::supported(kind)||kind==personal::Kind::jacket||kind==personal::Kind::echo","kind==personal::Kind::jacket||kind==personal::Kind::echo||kind==personal::Kind::medusa)return {}")
# Actual original stock loose source and one authoritative native removal.
ground=read("adapters/openxray16/ground_loot_native.inc")
ordered(ground,"ordinary_echo_source","echo_native::config","typeid(obj)!=typeid(CSimpleDetector)","obj.H_Parent()","supply.m_pInventory","generated_name","GetScriptBinderObject","supply.GetCondition()!=1.f","echo_native::mesh_exists","OXRMP_StockLooseDetectorOff","public_server(obj)","echo_native::native_entity","m_tSpawnID!=ALife::_SPAWN_ID(-1)","graph().level().object","visible_echo","ordinary_echo_source(obj,*item,at)","begin_pickup(CActor&","echo=kind==personal::Kind::echo","ordinary_echo_source(*obj,*kit,at)","geom::visible","if(selected||list.net_Find(obj->ID())!=obj)return {};","if(!selected||!entity)return {};","ordinary_echo_source(*selected,*item,checked)!=entity","private_placement.emplace()","pickup::journal().begin","selected->DestroyObject()","server_returned(*key,pickup_server_absent(*key)","if(jacket||echo||medusa||weapon||ammo)native_world_props::forget(key->id)")
props=read("adapters/openxray16/native_world_props_capture.hpp")
ordered(props,"SourceKind {physical,container,artefact,jacket,echo,visual_zone,loose_weapon,retail_jacket,retail_echo}","echo_section(CGameObject& obj)","CLSID_DETECTOR_SIMPLE","echo_recipe::section","SourceKind::echo","kind==SourceKind::echo","!obj.H_Parent()","ground_native::visible_echo(obj,*cse)","native_rig::signature(*k)","Row result{wire_kind(slot.birth.kind)")
assert "detector_simple" not in read("core/include/oxrmp/ground_loot.hpp")
assert "Kind:std::uint8_t {physical=1,container=2}" in read("core/include/oxrmp/native_world_props.hpp")
runtime=read("adapters/openxray16/pending_inventory_native.inc")
ordered(runtime,"echo_available","echo_native::config()","echo_native::mesh_exists","kind==personal::Kind::echo&&(box||!echo_available(exact))","custody_.echo_pickup_source(view_life_,*before)","poll_pickup","!(*after==*expected)","journal().credited(key","custody_.note_echo_pickup(owner,*after,receipt)")
handoff=read("adapters/openxray16/managed_supply_checkpoint.hpp")
ordered(handoff,"echo_expected=nullptr","bool(*echo_expected)!=(echo!=audited.items.end())","echo_expected_=echo==next.items.end()","echo_pickup_source","!echo_expected_","note_echo_pickup","receipt.moved_kind!=personal::Kind::echo","receipt.moved_drop||receipt.moved_box||receipt.moved_before","!receipt.echo_known","!receipt.echo_carried","echo_expected_=*echo","audited,&jacket_expected_,&echo_expected_")
assert "Kind::echo" not in read("core/include/oxrmp/personal_profile.hpp").split("inline State managed_starter()")[1].split("struct Record")[0]
print("MANAGED_STOCK_ECHO_SOURCE_OK actual detached CSimpleDetector/CSE custody, exact stock loose source and pickup, existing OV13 visible pose, no generic detector HUD or global callbacks")
