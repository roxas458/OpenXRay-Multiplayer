#!/usr/bin/env python3
"""Original CHairsZone/CAmeba animated world meshes, never a local zone simulation."""
from pathlib import Path
import subprocess,sys
r=Path(__file__).resolve().parents[1]
engine=Path(sys.argv[1]).resolve() if len(sys.argv)>1 else r/'engines/openxray16'
assert subprocess.check_output(['git','-C',str(engine),'rev-parse','HEAD'],text=True).strip()=='e973013044fd9afcfa4eb214a811988d14b71a0d'
def read(path):return (r/path).read_text()
def stock(path):return (engine/'src'/path).read_text(encoding='utf-8-sig')
def ordered(s,*tokens):
    i=0
    for token in tokens:i=s.index(token,i)+len(token)
factory=stock('xrServerEntities/object_factory_register.cpp')
for cls in ('CLSID_Z_BFUZZ','CLSID_Z_RUSTYH','make_clsid("ZS_BFUZZ")'):
    assert f'ADD(CHairsZone, CSE_ALifeZoneVisual, {cls},' in factory
assert 'ADD(CAmebaZone, CSE_ALifeZoneVisual, CLSID_Z_AMEBA,' in factory
assert 'ADD(CAmebaZone, CSE_ALifeZoneVisual\t, make_clsid("ZS_AMEBA"),' in factory
assert 'class CHairsZone : public CVisualZone' in stock('xrGame/HairsZone.h')
assert 'public CVisualZone,' in stock('xrGame/AmebaZone.h')
visual=stock('xrGame/ZoneVisual.cpp')
ordered(visual,'CSE_ALifeZoneVisual* Z','IKinematicsAnimated* SA','ID_Cycle_Safe(Z->attack_animation)',
        'ID_Cycle_Safe(Z->startup_animation)','SA->PlayCycle(m_idle_animation)','setVisible(TRUE)')
ordered(visual,'void CVisualZone::UpdateBlowout()', 'm_dwAttackAnimaionStart','PlayCycle(m_attack_animation)',
        'm_dwAttackAnimaionEnd','PlayCycle(m_idle_animation)')
server=stock('xrServerEntities/xrServer_Objects_ALife_Monsters.cpp')
ordered(server,'void CSE_ALifeZoneVisual::STATE_Read','visual_read(tNetPacket, m_wVersion)',
        'tNetPacket.r_stringZ(startup_animation)','tNetPacket.r_stringZ(attack_animation)')
assert 'LPCSTR get_visual() const' in stock('xrServerEntities/xrServer_Objects_Abstract.h')
rig=stock('Include/xrRender/KinematicsAnimated.h')
assert 'virtual IRenderVisual* dcast_RenderVisual() = 0;' in rig and 'virtual IKinematics* dcast_PKinematics() = 0;' in rig
capture=read('adapters/openxray16/native_world_props_capture.hpp')
source=capture.split('inline bool world_visual_zone(')[1].split('inline std::optional<SourceKind> source_kind')[0]
ordered(source,'obj.cast_custom_zone()','static_cast<CGameObject*>(zone)!=&obj','!zone->GetCForm()','obj.H_Parent()',
        'case CLSID_Z_BFUZZ:case CLSID_Z_RUSTYH:case xray::make_clsid("ZS_BFUZZ")','dynamic_cast<CHairsZone*>(zone)',
        'case CLSID_Z_AMEBA:case xray::make_clsid("ZS_AMEBA")','dynamic_cast<CAmebaZone*>(zone)','default:return false;')
assert 'if(obj.cast_custom_zone())return world_visual_zone(obj)?std::optional<SourceKind>{SourceKind::visual_zone}:std::nullopt;' in capture
current=capture.split('inline bool visual_current')[1].split('inline std::optional<Birth> prove')[0]
ordered(current,'if(kind==SourceKind::visual_zone)','dcast_PKinematicsAnimated()','world_visual_zone(obj)&&obj.getVisible()',
        'animated->dcast_RenderVisual()==visual','animated->dcast_PKinematics()==visual->dcast_PKinematics()')
assert 'ZoneState()' not in current and 'IsEnabled()' not in current
prove=capture.split('inline std::optional<Birth> prove')[1].split('inline std::optional<corpse_pose::Position> root')[0]
ordered(prove,'obj.Local()','obj.is_spawned()','Level().Objects.net_Find(id)!=&obj','cse->m_tClassID!=obj.GetClassId()',
        'host_world_row(cse,&s.local,s.sim.objects().object(id,true)','story_objects().object(cse->m_story_id,true)!=cse',
        'dynamic_cast<const CSE_ALifeZoneVisual*>(cse)','kind==SourceKind::visual_zone)',
        '!cse->m_bALifeControl||!cse->m_bOnline','cse->ID_Phantom!=UINT16_MAX','s.sim.objects().object(id,true)!=cse',
        'const auto mesh=model(', 'if(visual_zone)','visual_zone->get_visual()','model(stock)!=mesh',
        'animated->dcast_RenderVisual()!=actual','animated->dcast_PKinematics()!=actual->dcast_PKinematics()',
        'visual_zone->startup_animation.size()','visual_zone->attack_animation.size()',
        'animated->ID_Cycle_Safe(visual_zone->startup_animation).valid()',
        'animated->ID_Cycle_Safe(visual_zone->attack_animation).valid()',
        'FS.exist(file,"$game_meshes$",(mesh+".ogf").c_str())','obj.spawn_time()')
assert 'PlayCycle(' not in capture and 'CalculateBones(' not in capture and 'SwitchZoneState(' not in capture
observe=capture.split('inline std::optional<Row> observe')[1].split('inline bool confirm_loose_jacket')[0]
ordered(observe,'visual_current(obj,slot.birth.kind)','k->dcast_RenderVisual()!=visual','native_rig::signature(*k)',
        'LL_GetTransform(i)','LL_GetTransform_R(i)','visual_current(obj,slot.birth.kind)','wire_kind(slot.birth.kind)')
assert 'return kind==SourceKind::container?Kind::container:Kind::physical;' in capture
codec=read('core/include/oxrmp/native_world_props.hpp')
assert 'enum class Kind:std::uint8_t {physical=1,container=2};' in codec
assert 'net_Register' not in read('adapters/openxray16/native_world_props_display.hpp')
print('NATIVE_VISUAL_ZONE_MODEL_SOURCE_OK actual stock visible Hairs/Ameba native animated palette, exact canonical CSE and local installed mesh, existing OV13 read-only render lane')
