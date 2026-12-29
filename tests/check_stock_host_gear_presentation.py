#!/usr/bin/env python3
"""Original host detector variants and stock body mount, not guest equipment claims."""
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1];engine=Path(sys.argv[1])
def read(p):return (root/p).read_text(encoding='utf-8-sig')
def stock(p):return (engine/'src'/p).read_text(encoding='utf-8-sig')
def ordered(s,*tokens):
    n=0
    for token in tokens:
        q=s.find(token,n);assert q>=0,token;n=q+len(token)
core=read('core/include/oxrmp/party_gadget.hpp')
ordered(core,'host_detector_section','section_id("detector_simple")','section_id("detector_advanced")','section_id("detector_elite")','section_id("detector_scientific")','host_detector_class','DET_SIMP','DET_ADVA','DET_ELIT','DET_SCIE','inline bool detector(const Mount','section_id("detector_simple")','inline bool host_detector(const Mount','host_detector_section(m.section)','inline bool valid(const Host& h)','host_detector(h.detector)')
assert 'mount_width=33' in core
native=read('adapters/openxray16/stock_gadget_native.hpp')
ordered(native,'stock_detector_type','CSimpleDetector','CAdvancedDetector','CEliteDetector','CScientificDetector','stock_mount','host_detector_section','host_detector_class','actual=item.cNameVisual','attach_bone_name','native_mount_offset_id')
ordered(native,'HostAgentSource::bind','CSE_ALifeCreatureActor','Level().Objects.net_Find(id)','ID_Parent','CSE_ALifeItemDetector','CCustomDetector','stock_detector_type(*detector)','IsWorking()','IsHidden()','IsHiding()','stock_mount(actor,*detector,false)')
asset=read('adapters/openxray16/loadout_projection.hpp');assert 'strict&&type==Gadget::detector&&!party_gadget::host_detector_class(id,cls)' in asset
mesh=read('adapters/openxray16/remote_npc_display.hpp');assert 'detector_.update_exact(party_gadget::host_detector(detector)' in mesh
assert 'party_gadget::detector(stamp->second.detector)' in mesh
companion=read('core/include/oxrmp/remote_native_party.hpp');assert 'party_gadget::detector(s.detector)' in companion
assert 'party_gadget::detector(s.detector)' in companion and 'host_detector(s.detector)' not in companion
source=read('adapters/openxray16/visual_overlay_native.hpp')
ordered(source,'stock_host_weapon_owner','&actor==','g_actor','HostAgentSource::bind','CSE_ALifeCreatureActor','CSE_ALifeItemWeapon','Level().Objects.net_Find(weapon.ID())','child->ID_Parent','child->owner','parent->children','observe_weapon_mount','stock_host_weapon_owner(*actor,weapon)','CAI_Stalker','inv.GetActiveSlot()','OXRMP_ObserveWeaponMount','native_mount_offset_id','if(!actor||actor==g_actor)row.actual->weapon_mount=observe_weapon_mount')
combat=read('core/include/oxrmp/native_combat.hpp')
assert 'r.stock.weapon_mount&&(!visual_overlay::valid(*r.stock.weapon_mount)||r.domain==Domain::companion' in combat
assert 'mount_width=19' in combat and 'weapon_mount_snapshot(f.op)' in combat
assert 'R1 = m_r_hand;' in stock('xrGame/Actor_Weapon.cpp') and 'R2 = m_r_finger2;' in stock('xrGame/Actor_Weapon.cpp') and 'L = m_l_finger1;' in stock('xrGame/Actor_Weapon.cpp')
# Confirm actual device order: same dwFrame contains owner update and drawing.
device=stock('xrEngine/device.cpp');ordered(device,'FrameMove();','DoRender();');ordered(device,'void CRenderDevice::FrameMove()','dwFrame++','seqFrame.Process()')
assert 'seqRender.Process()' in device
render=read('adapters/openxray16/pending_resident_render.hpp');assert 'visible_frame_==Device.dwFrame' in render
patch=read('tools/patch_openxray.py');ordered(patch,'inherited::OnFrame();','oxrmp::runtime::frame(g_actor, name().c_str())')
print('STOCK_HOST_GEAR_PRESENTATION_SOURCE_OK exact four detector tiers and canonical stock host attachment, same existing bounded wire, private guest Echo-only, current-frame actual owner and rendering')
