#pragma once
#include "oxrmp/party_gadget.hpp"
#include "oxrmp/npc_scene.hpp"
#include "native_mount_pose.hpp"
#include "host_agent_source.hpp"
#include "Torch.h"
#include "CustomDetector.h"
#include "SimpleDetector.h"
#include "AdvancedDetector.h"
#include "EliteDetector.h"
#include <typeinfo>
#include "xrServerEntities/xrServer_Objects_ALife_Items.h"
#include "Inventory.h"

namespace oxrmp::stock_gadget_native {
inline bool stock_detector_type(const CCustomDetector& detector){
    const auto* section=detector.cNameSect().c_str();if(!section)return false;
    // Exact local native class at the original section, not any modded
    // detector wearing that name or the private managed Echo subclass.
    if(!std::strcmp(section,"detector_simple"))return typeid(detector)==typeid(CSimpleDetector);
    if(!std::strcmp(section,"detector_advanced"))return typeid(detector)==typeid(CAdvancedDetector);
    if(!std::strcmp(section,"detector_elite"))return typeid(detector)==typeid(CEliteDetector);
    if(!std::strcmp(section,"detector_scientific"))return typeid(detector)==typeid(CScientificDetector);
    return false;
}
// Real installed local stock object + exact configured mount on its actual
// owner rig. The protected Echo has no stock public attachment; its visible
// offhand is the original authored attachment of an independently proved
// actual active detector, never a generic guessed bone/identity offset.
inline party_gadget::Mount stock_mount(const CActor& actor,const CGameObject& item,bool torch){
    const auto* section=item.cNameSect().c_str();
    if(!section||(torch?std::strcmp(section,"device_torch")!=0:!party_gadget::host_detector_section(section_id(section)))||!item.Visual()||item.getDestroy()||
       item.H_Parent()!=&actor||!actor.Visual()||!pSettings||!pSettings->section_exist(section)||
       FS.m_Flags.test(CLocatorAPI::flNeedRescan)||!FS.path_exist("$game_meshes$"))return {};
    if(!torch){
        if(!pSettings->line_exist(section,"class"))return {};
        const auto* cls=pSettings->r_string(section,"class");
        if(!cls||!party_gadget::host_detector_class(section_id(section),cls))return {};
    }
    const auto actual=item.cNameVisual();const auto name=normalize_model(actual.c_str()?actual.c_str():"");
    if(!pSettings->line_exist(section,"visual")||name.empty())return {};
    const auto* installed=pSettings->r_string(section,"visual");if(!installed||normalize_model(installed)!=name)return {};
    string_path file;if(!FS.exist(file,"$game_meshes$",(name+".ogf").c_str()))return {};
    for(const auto* field:{"attach_bone_name","attach_angle_offset","attach_position_offset"})if(!pSettings->line_exist(section,field))return {};
    const auto* anchor=pSettings->r_string(section,"attach_bone_name");
    if(!anchor||std::strcmp(anchor,torch?"bip01_head":"bip01_l_hand"))return {};
    const auto rot=pSettings->r_fvector3(section,"attach_angle_offset"),pos=pSettings->r_fvector3(section,"attach_position_offset");
    if(!_valid(rot)||!_valid(pos)||pos.square_magnitude()>1.f)return {};
    Fmatrix offset;offset.identity();offset.setHPB(rot.x,rot.y,rot.z);offset.c=pos;
    auto* rig=actor.Visual()->dcast_PKinematics();if(!rig||rig->LL_BoneCount()>64)return {};
    const auto bone=rig->LL_BoneID(anchor);if(bone>=rig->LL_BoneCount()||bone==rig->LL_GetBoneRoot())return {};
    party_gadget::Mount m{section_id(section),model_id(name),corpse_pose::native_rig::signature(*rig),
        held::native_mount_offset_id(offset),std::uint8_t(bone)};
    return party_gadget::valid(m)?m:party_gadget::Mount{};
}
// Read actual original stock singleton's native item and canonical child.
inline party_gadget::Host observe(CActor& actor,const npc_scene::HostActor& shot){
    party_gadget::Host out;
    if(g_actor!=&actor||!actor.g_Alive()||!actor.getReady()||actor.getDestroy()||!actor.Visual())return out;
    const auto name=actor.cNameVisual();
    if(model_id(npc_scene::host_model(name.c_str()?name.c_str():""))!=shot.model)return out;
    const auto source=campaign_native::HostAgentSource::bind(actor);if(!source)return out;
    const auto* parent=dynamic_cast<const CSE_ALifeCreatureActor*>(source->host.ID_to_entity(actor.ID()));
    if(!parent||parent->owner!=&source->local||parent!=source->sim.objects().object(actor.ID(),true)||parent->owner->owner!=parent)return out;
    const auto& inv=actor.inventory();if(inv.GetOwner()!=static_cast<const CInventoryOwner*>(&actor))return out;
    const auto child=[&](u16 slot)->CSE_ALifeItem*{
        if(slot>inv.LastSlot())return nullptr;
        const auto* item=inv.ItemFromSlot(slot);if(!item)return nullptr;
        const auto& obj=item->object();const auto id=obj.ID();
        if(id==UINT16_MAX||!id||!obj.getReady()||obj.getDestroy()||!obj.is_spawned()||obj.H_Parent()!=&actor||
           item->m_pInventory!=&inv||item->CurrSlot()!=slot||item->CurrPlace()!=eItemPlaceSlot||
           std::count(inv.m_all.begin(),inv.m_all.end(),item)!=1||Level().Objects.net_Find(id)!=&obj)return nullptr;
        auto* e=dynamic_cast<CSE_ALifeItem*>(source->host.ID_to_entity(id));
        if(!e||e!=source->sim.objects().object(id,true)||e->ID!=id||e->ID_Parent!=actor.ID()||e->owner!=parent->owner||
           std::count(parent->children.begin(),parent->children.end(),id)!=1||!e->s_name.c_str()||!obj.cNameSect().c_str()||
           std::strcmp(e->s_name.c_str(),obj.cNameSect().c_str()))return nullptr;
        return e;
    };
    if(dynamic_cast<CSE_ALifeItemTorch*>(child(TORCH_SLOT)))
        if(auto* torch=smart_cast<CTorch*>(inv.ItemFromSlot(TORCH_SLOT));torch&&actor.attached(torch)&&torch->enabled()){
            const auto m=stock_mount(actor,*torch,true);
            if(m.present()&&torch->bone_id()==m.bone&&torch->bone_name()=="bip01_head"&&held::native_mount_offset_id(torch->offset())==m.offset){
                out.torch.item=m;out.torch.on=torch->torch_active();
                Fvector direction;if(out.torch.on&&torch->OXRMP_ObserveEmitterDirection(direction))
                    if(const auto beam=party_gadget::capture_beam({direction.x,direction.y,direction.z}))out.torch.beam=*beam;
            }
        }
    if(dynamic_cast<CSE_ALifeItemDetector*>(child(DETECTOR_SLOT)))
        if(auto* detector=smart_cast<CCustomDetector*>(inv.ItemFromSlot(DETECTOR_SLOT));detector&&stock_detector_type(*detector)&&
           detector->IsWorking()&&!detector->IsHidden()&&!detector->IsHiding())
            out.detector=stock_mount(actor,*detector,false);
    return party_gadget::valid(out)?out:party_gadget::Host{};
}
}
