#pragma once
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
#include "native_guest_host_runtime.hpp"
#include "host_agent_source.hpp"
#include "checkpoint_hooks.hpp"
#include "runtime_api.hpp"
#include "ai/stalker/ai_stalker.h"
#include "ai/monsters/boar/boar.h"
#include "ai/monsters/flesh/flesh.h"
#include "ai/monsters/dog/dog.h"
#include "ai/monsters/zombie/zombie.h"
#include "ai/monsters/snork/snork.h"
#include "ai/monsters/pseudodog/pseudodog.h"
#include "ai/monsters/fracture/fracture.h"
#include "xrServerEntities/clsid_game.h"
#include <typeinfo>
#include "CharacterPhysicsSupport.h"
#include "PHMovementControl.h"
#include "xrPhysics/IPHWorld.h"
#include <array>
#include <algorithm>
#include <cmath>
#endif

namespace oxrmp::managed_stalker_contact_native {
inline void clear() noexcept {
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    oxrmp_clear_host_stalker_contacts();
#endif
}
inline void refresh_owner_frame() noexcept {
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    clear();
    try {
        if(!native::is_host()||!native::shared_campaign()||!g_pGameLevel||!Level().Server||!Level().bReady||!g_actor||
           !g_actor->g_Alive()||!g_actor->getReady()||g_actor->getDestroy()||Level().CurrentControlEntity()!=g_actor||
           Device.Paused()||g_bRendering||runtime::campaign_actions_blocked()||checkpoints::travel_active()||native::ordinary_host_pending())return;
        const auto source=campaign_native::HostAgentSource::bind(*g_actor);
        if(!source||Level().Objects.o_count()>8192)return;
        const bool current=native_guest_host_runtime::visit_managed_attention([&](const CActor& guest,const CSE_ALifeCreatureActor& entity,
            const observer_control::Lease&,const native_guest_actor::Observation& pose,const guest_motion::SolvedBody& solved){
            if(&guest==g_actor||guest.ID()!=pose.id||entity.ID!=pose.id||!guest.g_Alive()||!pose.body.health||
               !solved.step||!(pose.body==solved.body)||pose.pitch!=solved.pitch||guest.spatial.node_ptr)return;
            auto& mutable_guest=const_cast<CActor&>(guest);
            auto* support=mutable_guest.character_physics_support();
            if(!support||!support->movement())return;
            auto* body=support->movement()->PHCharacter();
            u64 step{};
            if(!body||!oxrmp_host_participant_body_exact(&Level().ObjectSpace,&Level().Objects,body,&mutable_guest,step)||step!=solved.step)return;
            struct Candidate {OXRMPHostStalkerContact row{};float distance{};u16 id{};};
            std::array<Candidate,8> nearest{};u32 count=0;
            for(u32 n=0;n<Level().Objects.o_count();++n){
                auto* npc=smart_cast<CCustomMonster*>(Level().Objects.o_get_by_iterator(n));
                if(!npc||!npc->g_Alive()||!npc->getReady()||npc->getDestroy()||npc->H_Parent()||!npc->Visual()||!npc->GetCForm())continue;
                // The class ID and actual C++ type must agree. No broad
                // CBaseMonster/unknown modifier, flyer, physic corpse,
                // phantom or third-party creature is admitted.
                OXRMPHostContactKind kind;CLASS_ID cls{};
                if(smart_cast<CAI_Stalker*>(npc)){kind=OXRMPHostContactKind::stalker;cls=npc->GetClassId();}
                else if(typeid(*npc)==typeid(CAI_Boar)){kind=OXRMPHostContactKind::boar;cls=CLSID_AI_BOAR;}
                else if(typeid(*npc)==typeid(CAI_Flesh)){kind=OXRMPHostContactKind::flesh;cls=CLSID_AI_FLESH;}
                else if(typeid(*npc)==typeid(CAI_Dog)){kind=OXRMPHostContactKind::blind_dog;cls=CLSID_AI_DOG_RED;}
                else if(typeid(*npc)==typeid(CZombie)){
                    auto* zombie=static_cast<CZombie*>(npc);
                    if(zombie->time_dead_start||zombie->com_man().ta_is_active())continue;
                    kind=OXRMPHostContactKind::zombie;cls=CLSID_AI_ZOMBIE;
                }
                else if(typeid(*npc)==typeid(CSnork)||typeid(*npc)==typeid(CAI_PseudoDog)||typeid(*npc)==typeid(CFracture)){
                    auto* mutant=static_cast<CBaseMonster*>(npc);
                    if(mutant->com_man().is_jumping()||mutant->com_man().ta_is_active()||mutant->control().is_captured_pure())continue;
                    if(typeid(*npc)==typeid(CSnork)){kind=OXRMPHostContactKind::snork;cls=CLSID_AI_SNORK;}
                    else if(typeid(*npc)==typeid(CAI_PseudoDog)){kind=OXRMPHostContactKind::pseudodog;cls=CLSID_AI_DOG_BLACK;}
                    else {kind=OXRMPHostContactKind::fracture;cls=CLSID_AI_FRACTURE;}
                }
                else continue;
                if(npc->GetClassId()!=cls)continue;
                const float distance=npc->Position().distance_to_sqr(guest.Position());
                if(!std::isfinite(distance)||distance>64.f)continue;
                auto better=[&](const Candidate& other){return distance<other.distance||(distance==other.distance&&npc->ID()<other.id);};
                if(count==nearest.size()&&!better(nearest.back()))continue;
                const bool stalker=kind==OXRMPHostContactKind::stalker;
                if(!source->owns(*npc,stalker))continue;
                const auto* stock=dynamic_cast<const CSE_ALifeMonsterAbstract*>(source->host.ID_to_entity(npc->ID()));
                if(!stock||stock->m_tClassID!=cls||!stock->m_bALifeControl||!stock->m_bOnline||!stock->g_Alive())continue;
                if(stalker?!dynamic_cast<const CSE_ALifeHumanStalker*>(stock):typeid(*stock)!=typeid(CSE_ALifeMonsterBase))continue;
                auto* native_support=npc->character_physics_support();
                if(!native_support||!native_support->movement()||npc->PPhysicsShell())continue;
                auto* native_body=native_support->movement()->PHCharacter();if(!native_body)continue;
                const Candidate c{{native_body,npc,kind},distance,npc->ID()};
                const auto pos=std::find_if(nearest.begin(),nearest.begin()+count,better);
                if(count<nearest.size())++count;
                std::move_backward(pos,nearest.begin()+count-1,nearest.begin()+count);*pos=c;
            }
            std::array<OXRMPHostStalkerContact,8> rows{};
            for(u32 i=0;i<count;++i)rows[i]=nearest[i].row;
            // Physics revalidates the actual model, exact ordinary ID, body,
            // ODE space/birth and stock spatial index before each joint.
            (void)oxrmp_set_host_stalker_contacts(&Level().ObjectSpace,&Level().Objects,body,&mutable_guest,rows.data(),count);
        });
        if(!current)clear();
    } catch(...) {clear();}
#endif
}
}
