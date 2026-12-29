#!/usr/bin/env python3
"""Read-only actual passive Echo same-CSE promotion and durable roundtrip."""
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
# The exact stock detector CSE has no custom virtual world registration or
# unregister. Ordinary online spawning and detector Load are stock paths.
items=stock("xrServerEntities/xrServer_Objects_ALife_Items.h")
sub=items.split("class CSE_ALifeItemDetector : public CSE_ALifeItem")[1].split("class CSE_ALifeItemPDA")[0]
assert "on_register" not in sub and "on_before_register" not in sub and "on_unregister" not in sub
assert "void CSE_ALifeDynamicObject::on_before_register() {}" in stock("xrGame/alife_dynamic_object.cpp")
ordered(stock("xrGame/CustomDetector.cpp"),"bool CCustomDetector::net_Spawn", "TurnDetectorInternal(false)","inherited::net_Spawn(DC)","void CCustomDetector::Load","m_zones.load","m_artefacts.load","m_sounds.LoadSound")
# Pinned invalid class reference loops before ++i. Preflight exists to avoid
# entering that real stock loader with a malformed local list/sound config.
ordered(stock("xrGame/CustomDetector.h"),"void load(cpcstr sect", "while (true)","!pSettings->section_exist(item_sect)","continue;","m_TypesMap.insert","HUD_SOUND_ITEM::LoadSound","++i;")
ordered(stock("xrGame/HudSound.cpp"),"HUD_SOUND_ITEM::LoadSound(LPCSTR section","while (pSettings->line_exist(section, sound_line))",'xr_sprintf(sound_line, "%s%d", line, ++k)')
local=read("adapters/openxray16/managed_stock_echo.hpp")
ordered(local,'"auto_attach",false,false',"stock_sound_value(const char* raw)","xr_strlen(raw)>=192","_GetItemCount(raw)","count>3","_GetItem(raw,0,part)",'FS.exist(file,"$game_sounds$"',"world_loader_ready()", "!CallOfPripyatMode||ShadowOfChernobylMode||ClearSkyMode", 'FS.path_exist("$game_sounds$")', "n<32","snd_bore","attach_angle_offset","attach_position_offset","attach_bone_name",'prefix:{"af","zone"}',"n<=128","!r.ini->section_exist(sect)","_min_freq_","_radius_","_sound_","r_fvector2","_class_129","public_drop_ready(const CSE_ALifeItem& e,u16 logical,bool stock_load)","exact(e,logical)&&model_&&jacket_native::world_model_ready(*model_)","!stock_load||echo_native::world_loader_ready()")
for forbidden in (".LoadSound(",".snd.create(","ToggleDetector(","Scan(","g_player_hud", "net_Spawn("):
    assert forbidden not in local,forbidden
# No widening consuming/box/NPC policy; only two concrete pristine passive
# gear types may enter the exact stock-world promotion journal.
wd=read("adapters/openxray16/managed_world_drop.hpp")
ordered(wd,"promotion_supported(personal::Kind kind)","supported(kind)||kind==personal::Kind::jacket||kind==personal::Kind::echo","project_echo(const personal::State& before)","managed_state(before)","before.detector","count_kind(before,personal::Kind::echo)!=1","echo_recipe::item(*at)","after.items.erase(at)","box_supported(personal::Kind kind)","movement_receipt","!promotion_supported(kind)","before!=now+1u","valid(const Key& k){return promotion_supported(k.kind)")
ruck=read("adapters/openxray16/managed_stock_ruck.hpp")
ordered(ruck,"(pm&&in_escrow&&(!pending_||!pending_->host_gear||!remote_native_gift::public_carrier_row(*pending_->host_gear)))||(ammo&&in_escrow&&(!pending_||!pending_->host_ammo))","checkout_world(u16 logical","passive_world&&(kind==personal::Kind::jacket||kind==personal::Kind::echo)","layout->held==n","pending_.emplace","found->local->parent(nullptr)","found->entity->ID_Parent=UINT16_MAX","begin_withdrawal(u16 logical","!debit::supply(kind)","checkout_world(logical,kind,actual,false)")
ordered(ruck,"select_echo_drop(const personal::State& expected","capture(actual)","!(*before==expected)","project_echo(*before)","unit.logical==row->id","owned(*u->entity,*u->ticket,u->born.mark())","echo_exact","public_drop_ready(*u->entity,u->logical,stock_load)","debit::Unit{u->logical,u->entity->ID","can_drop_echo","select_echo_drop(expected,actual,owned,false)","drop_first(const personal::State& expected","project_echo(expected)","select_echo_drop(expected,actual,owned)","checkout_world(wanted.logical,kind,actual,true)","restore_withdrawal(*hold,actual)","wanted.entity==static_cast<const CSE_Abstract*>","shape(se_)&&actual(*u.entity)&&owned","promote(*u.entity","journal().owns_awaiting","u.entity.release()","u.local->object().setID(UINT16_MAX)","units_.erase")
promote=read("adapters/openxray16/managed_world_drop_registry.inc")
ordered(promote,"std::strcmp(section,managed_supply::echo_recipe::section)","wd::promotion_supported(kind)","echo?e.m_tClassID!=CLSID_DETECTOR_SIMPLE","owned_supply(r,e,ticket,birth)","e.ID_Parent!=UINT16_MAX","else if(echo)","echo_native::native_entity(e,*config)","echo_native::mesh_exists(*config)","echo_native::world_loader_ready()","e.can_save()||!e.match_configuration()","registry.object(id,true)","ready_promoted(id,kind)","wd::Key key","server_.entities.extract(id)","auto rollback=", "registry.remove(id)","server_.entities.insert(std::move(original))","e.m_bALifeControl=true","sim.register_object(&e,true)","registry.object(id,true)!=&e","gate_->untrack_child","journal().adopted(key)")
for forbidden in (".Process_spawn(",".net_Spawn(",".FreeID(",".entity_Destroy(",".unregister_object("):
    assert forbidden not in promote,forbidden
reg=read("adapters/openxray16/managed_ruck_registry.inc")
ordered(reg,"bind_managed_world_drop","promotion_supported(kind)","managed_drop_site(*row)","drop_first(state,kind","promotion_supported(key.kind)","registry.object(key.id,true)","e->m_bOnline","if(key.kind==personal::Kind::echo)return ground_native::confirm_promoted_echo","return ground_native::confirm_promoted(")
ground=read("adapters/openxray16/ground_loot_native.inc")
confirm=ground.split("bool confirm_promoted_echo(")[1].split("#include \"host_ruck_transfer_source.inc\"")[0]
ordered(confirm,"birth.alive()","actual_registry.object(id,true)","Level().Server->ID_to_entity(id)!=exact_cse","Level().Objects.net_Find(id)","ordinary_echo_source(*obj,*item,at)","static_cast<const CSE_Abstract*>(entity)!=exact_cse","within_cm(origin,at,300)","native_world_props::confirm_loose_echo")
assert "stock_admit(" not in confirm and "make_projection_room(" not in confirm and "actual_visual(" not in confirm
props=read("adapters/openxray16/native_world_props_capture.hpp")
ordered(props,"confirm_loose_gear(CActor& actor","kind!=SourceKind::jacket&&kind!=SourceKind::echo","source->host.ID_to_entity(obj.ID())!=&expected","prove(*source,obj,kind)","root(obj)","prior->second.birth==*birth","Slot slot", "observe(obj,slot,*cm)","row->kind!=Kind::physical","owner.slots.insert_or_assign(obj.ID(),slot)","confirm_loose_echo(CActor& actor","confirm_loose_gear(actor,obj,expected,epoch,world,SourceKind::echo)")
runtime=read("adapters/openxray16/pending_inventory_native.inc")
ordered(runtime,"echo_drop_available(const guest_story::Scope& exact)","return drop_begin_&&drop_poll_&&actual&&actual->class_id==CLSID_DETECTOR_SIMPLE&&echo_available(exact)","wd::Outcome begin_drop", "promotion_supported(kind)","!echo_drop_available(exact)","custody_.echo_drop_source(view_life_,*before)","echo_before=*row", "begin(exact,*before,kind)","drop_echo_before_=echo_before","wd::Outcome poll_drop","poll(exact,drop_->key)","stage!=wd::Status::applied","after=view(exact)","after->items!=expected.items","movement_receipt(*after,drop_->key.kind,*drop_count_before_,true)","journal().visible(drop_->key", "custody_.note_echo_drop(view_life_,drop_echo_before_,*after,receipt)","drop_echo_before_.reset()")
handoff=read("adapters/openxray16/managed_supply_checkpoint.hpp")
ordered(handoff,"echo_drop_source(lifetime::Mark owner","!echo_expected_","*echo==*echo_expected_","note_echo_drop(lifetime::Mark owner","!(prior==echo_expected_)","receipt.moved_kind!=personal::Kind::echo","!receipt.moved_drop","receipt.moved_before!=1","!receipt.echo_known","receipt.echo_carried","world_drop::count_kind(audited,personal::Kind::echo)","echo_expected_.reset()","closed_pm_continuity(captured_?*captured_:base_->member.state,audited,&jacket_expected_,&echo_expected_)")
assert "detector_simple" not in read("core/include/oxrmp/ground_loot.hpp")
print("MANAGED_ECHO_DROP_SOURCE_OK actual same-CSE native Echo promotion, bounded original loader preflight, actual OV13 public pose, exact durable row transition; no active detector or legacy supply token")
