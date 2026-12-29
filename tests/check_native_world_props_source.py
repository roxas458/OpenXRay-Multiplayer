#!/usr/bin/env python3
"""Source-only oracle: real host stock physical objects to detached guest render rows."""
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]
engine=Path(sys.argv[1]) if len(sys.argv)>1 else root/'engines/openxray16'
stock=(engine/'src/xrServerEntities/xrServer_Objects_ALife.h').read_text()
assert 'class CSE_ALifeObjectPhysic' in stock and 'class CSE_ALifeInventoryBox' in stock
assert (root/'core/include/oxrmp/native_world_props.hpp').exists(), 'no independent actual world prop presentation lane'
codec=(root/'core/include/oxrmp/native_world_props.hpp').read_text()
assert "'O','V',13" in codec and 'source_age_ms' in codec and 'received_=started_' in codec
assert 'corpse_pose::wire::encode' in codec and 'corpse_pose::wire::decode' in codec
assert 'recipient_rows(' in codec and 'max_source_rows=128' in codec and 'max_rows=12' in codec
assert 'std::partial_sort' in codec and 'keep_nearest(ranked,max_rows,' in codec
assert 'keep_nearest(ranked,per_guest,' in (root/'adapters/openxray16/native_world_props_capture.hpp').read_text()
assert 'class Track final' in codec and 'blend_pose(' in codec and 'same_layout(' in codec, 'moving props still snap on every received palette'
capture=(root/'adapters/openxray16/native_world_props_capture.hpp').read_text()
assert 'CSE_ALifeObjectPhysic' in capture and 'CSE_ALifeInventoryBox' in capture and 'host_world_row(' in capture
assert 'HostAgentSource::bind' in capture and 'native_rig::signature(' in capture and 'LL_GetTransform(' in capture
assert 'net_Find(' in capture and 'story_objects().object(' in capture and 'spawn_time()' in capture
rig=(engine/'src/Include/xrRender/Kinematics.h').read_text()
assert 'virtual IRenderVisual* dcast_RenderVisual() = 0;' in rig
assert 'virtual IGameObject* Owner()' not in rig
assert 'k->dcast_RenderVisual()!=visual' in capture and 'k->Owner()' not in capture
assert 'CalculateBones(' not in capture and 'net_Spawn(' not in capture
render=(root/'adapters/openxray16/native_world_props_display.hpp').read_text()
assert 'native_rig::Override' in render and 'model_id(' in render and 'FS.file_list_open(' in render
assert 'spatial_unregister()' in render and 'place_bounds(' in render and 'net_Register' not in render
assert 'e.track.accept(' in render and 'e.track.sample(' in render and 'same_layout(' in render
scene=(root/'adapters/openxray16/remote_npc_display.hpp').read_text()
assert 'world_props_.update(' in scene and 'world_props_.registered(' in scene and 'world_props_.clear()' in scene
assert 'Kind::prop' in scene and 'max_rows==127' in (root/'adapters/openxray16/prepared_guest_scene_rows.hpp').read_text()
assert 'native_world_props_capture.hpp' in (root/'adapters/openxray16/campaign_native.hpp').read_text()
print('NATIVE_WORLD_PROPS_SOURCE_OK actual stock physical pose, same-owner explicit visual-only stream, no guest stock object')
# Loose original weapons must be observed from the actual registered CWeapon
# and its CSE, not a local fake or inferred inventory icon. The observation
# never broadens the closed public item pickup/gear promotion API.
assert 'loose_weapon' in capture and 'obj.cast_weapon()' in capture
assert 'dynamic_cast<const CSE_ALifeItemWeapon*>(cse)' in capture
assert 'loose_weapon_source(obj)' in capture and 'if(kind==SourceKind::loose_weapon)' in capture
assert 'weapon->get_visual()' in capture and 'model(installed)!=mesh' in capture
# Original jacket/Echo script aliases are independent read-only sources,
# never the strict public direct-class pickup or promotion source.
assert 'retail_jacket' in capture and 'retail_echo' in capture
assert 'OXRMP_MatchesScriptPair' in capture and 'OXRMP_SCRIPT_PAIR_WITNESS_PRESENT' in capture
assert 'dynamic_cast<const CSE_ALifeItemCustomOutfit*>(cse)' in capture and 'dynamic_cast<const CSE_ALifeItemDetector*>(cse)' in capture
confirm=capture[capture.index('inline bool confirm_loose_gear'):capture.index('inline bool confirm_loose_jacket')]
assert 'SourceKind::retail_jacket' in confirm and 'SourceKind::retail_echo' in confirm
assert 'prove(*source,obj,kind)' in confirm and 'row->kind!=Kind::physical' in confirm

assert 'native_world_props::weapon_object(obj)' in (root/'adapters/openxray16/ground_loot_native.inc').read_text()


# Actual stock artefact read-only extension. Neither detector rank/guess nor
# HUD hidden state creates a world object; only the real stock visibility.
artefact=(engine/'src/xrGame/Artefact.cpp').read_text(encoding='utf-8-sig')
artefact_h=(engine/'src/xrGame/Artefact.h').read_text(encoding='utf-8-sig')
hud=(engine/'src/xrGame/HudItem.cpp').read_text(encoding='utf-8-sig')
detector=(engine/'src/xrGame/CustomDetector.cpp').read_text(encoding='utf-8-sig')
factory=(engine/'src/xrServerEntities/object_factory_register.cpp').read_text(encoding='utf-8-sig')
for cls in ('CLSID_AF_MERCURY_BALL','CLSID_AF_BLACKDROPS','CLSID_AF_NEEDLES','CLSID_AF_BAST','CLSID_AF_BLACK_GRAVI','CLSID_AF_DUMMY',
            'CLSID_AF_ZUDA','CLSID_AF_THORN','CLSID_AF_FADED_BALL','CLSID_AF_ELECTRIC_BALL','CLSID_AF_RUSTY_HAIR','CLSID_AF_GALANTINE','CLSID_AF_GRAVI','CLSID_ARTEFACT'):
    assert 'case '+cls+':' in capture and 'CSE_ALifeItemArtefact, '+cls+',' in factory
assert 'case xray::make_clsid("SCRPTART")' in capture and 'CSE_ALifeItemArtefact, make_clsid("SCRPTART")' in factory
assert 'case CLSID_AF_CTA' not in capture
assert 'm_parent->setVisible(b)' in artefact and 'm_switchVisTime + 5000 < Device.dwTimeGlobal' in artefact and 'SetVisible(false)' in artefact
assert 'pAf->CanBeInvisible() && d < visibility_radius' in detector and 'pAf->SwitchVisibility(true)' in detector
assert 'virtual bool IsHidden() const { return GetState() == eHidden; }' in artefact_h
assert 'if (!object().H_Parent() || (!_hud_render && !IsHidden()))' in hud
custody=capture.split('inline bool world_artefact(')[1].split('inline bool visual_current(')[0]
for fact in ('obj.cast_artefact()','obj.cast_inventory_item()','static_cast<CInventoryItem*>(artifact)','&item->object()==&obj',
             '!obj.H_Parent()','!item->m_pInventory','artefact_class(obj.GetClassId())'):
    assert fact in custody, fact
assert 'obj.getVisible()&&obj.Visual()&&(kind!=SourceKind::artefact||world_artefact(obj))' in capture
prove=capture.split('inline std::optional<Birth> prove(')[1].split('inline std::optional<corpse_pose::Position> root(')[0]
for fact in ('obj.Local()','obj.is_spawned()','Level().Objects.net_Find(id)!=&obj','cse->m_tClassID!=obj.GetClassId()',
             'host_world_row(cse,&s.local,s.sim.objects().object(id,true)','story_objects().object(cse->m_story_id,true)!=cse',
             'dynamic_cast<const CSE_ALifeItemArtefact*>(cse)','artifact->get_visual()','model(stock)!=mesh','pSettings->r_string(name,"visual")',
             'model(installed)!=mesh','FS.exist(file,"$game_meshes$"','obj.spawn_time()'):
    assert fact in prove, fact
collection=capture.split('inline std::optional<Rows> collect(')[1]
# Prove hidden unseen omission before birth/coords/token allocation;
# previously known hidden slot remains local without any outgoing row.
first=collection.index('if(*k==SourceKind::artefact&&!visual_current(*obj,*k)&&prior==owner.slots.end())continue;')
assert first<collection.index('const auto birth=prove(*source,*obj,*k)')<collection.index('source_admission(')
assert collection.index('if(admission==SlotAdmission::withhold)continue;')<collection.index('id=++issued')<collection.index('if(!visual_current(*obj,*k)||!obj->Visual()->dcast_PKinematics())continue;')<collection.index('cm=root(*obj)')
assert 'if(admission==SlotAdmission::retain)id=prior->second.id' in collection
assert 'prior->second.birth==*birth' in collection and 'if(!actual||!(*actual==candidate.slot.birth))continue;' in collection
assert 'owner.slots=std::move(next)' in collection
assert 'if(!visual_current(obj,slot.birth.kind)||obj.Visual()!=visual||root(obj)!=std::optional<Position>(expected))return {};' in capture
assert 'if(artefact&&!actual_visible&&!same_birth)return SlotAdmission::withhold;' in codec
assert 'return same_birth?SlotAdmission::retain:SlotAdmission::issue;' in codec
assert 'return kind==SourceKind::container?Kind::container:Kind::physical;' in capture
assert 'Row result{wire_kind(slot.birth.kind),std::move(row)}' in capture
assert 'enum class Kind:std::uint8_t {physical=1,container=2};' in codec
assert '"artefacts\\\\"' in codec
assert 'SwitchVisibility(' not in capture and 'GetAfRank(' not in capture and 'CanBeInvisible(' not in capture and 'IsHidden()' not in capture
assert 'CreateArtefactActivation(' not in capture and 'ActivateArtefact(' not in capture and 'setVisible(' not in capture
assert 'contains_source_identity(source,image.rows)' in (root/'net/src/native_world_props_impl.inc').read_text()
print('NATIVE_WORLD_ARTEFACT_SOURCE_OK original actual visibility, current public stock CSE/rig, hidden omission and compatible physical render lane')

# Source-only check for the adaptive bounded distinct-palette interpolation.
track=codec.split('class Track final')[1].split('inline bool contains_exact_source')[0]
assert 'last_change_' in track and 'blend_duration_' in track and 'std::clamp(' in track, 'fixed-duration physical prop interpolation'
assert 'if(target_&&*target_==row)return true' in track
assert 'max_gap' in track and 'now-last_change_' in track
print('NATIVE_WORLD_PROP_CADENCE_SOURCE_OK')

# Stable callbacks are refreshed on the same detached rig only; do not
# rebuild the rig fingerprint and reset each native bone on every frame.
rig_override=(root/'adapters/openxray16/corpse_rig_native.hpp').read_text()
assert 'bool refresh(IKinematics& k,const Snapshot& row)' in rig_override, 'missing stable per-palette rig refresh'
refresh=rig_override.split('bool refresh(IKinematics& k,const Snapshot& row)')[1].split('bool verify(')[0]
for fact in ('owner_!=&k','row.rig!=rig_','row.id!=id_','row.model!=model_','callback_param()!=&bones_[i]','callback()!=copy','CalculateBones_Invalidate()'):
    assert fact in refresh,fact
assert 'reset_callback(' not in refresh and 'signature(' not in refresh and 'LL_SetBonesVisible(' not in refresh
assert 'pose_.refresh(*k,row)' in render and 'pose_.bind(*k,row)' in render
print('NATIVE_WORLD_PROP_RIG_REFRESH_SOURCE_OK')

# Physical props are not tiny ground loot: original large gates must fit
# their genuine bounded local mesh sphere. Preserve small item ceiling.
spatial=(root/'adapters/openxray16/ground_loot_spatial.hpp').read_text()
assert 'BoundsKind::physical_prop' in render, 'large physical props incorrectly limited to 5m ground-loot bounds'
assert 'BoundsKind kind=BoundsKind::small_item' in spatial and 'kind==BoundsKind::physical_prop?50.f:5.f' in spatial
print('NATIVE_WORLD_LARGE_PROP_BOUNDS_SOURCE_OK')
