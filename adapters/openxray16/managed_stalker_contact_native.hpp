#pragma once
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
#include "native_guest_host_runtime.hpp"
#include "host_agent_source.hpp"
#include "campaign_native.hpp"
#include "native_host_contact_classes.hpp"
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
#include "ai/monsters/tushkano/tushkano.h"
#include "ai/monsters/control_animation_base.h"
#include "xrPhysics/PHCharacter.h"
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
        const auto& scan=campaign_native::state();
        if(!source||Level().Objects.o_count()>8192||!scan.local_scan_complete||
           scan.epoch!=native::connection_epoch()||scan.level!=native::campaign_level())return;
        auto* level=&Level();auto* story=g_actor;auto* server=level->Server;
        const auto frame=Device.dwFrame;const auto epoch=scan.epoch;const auto campaign_level=scan.level;
        // Synchronous owner-thread collection, no raw guest/NPC pointers
        // retained outside their exact current native callbacks. Physics
        // stages its own checked rows; they remain invisible to NearCallback
        // until the complete actual held-body census has committed.
        const auto world_current=[&]{return g_pGameLevel==level&&g_actor==story&&level->Server==server&&level->bReady&&
            level->CurrentControlEntity()==story&&story->g_Alive()&&story->getReady()&&!story->getDestroy()&&
            Device.dwFrame==frame&&!Device.Paused()&&!g_bRendering&&scan.local_scan_complete&&
            scan.epoch==epoch&&scan.level==campaign_level&&native::connection_epoch()==epoch&&native::campaign_level()==campaign_level&&
            !runtime::campaign_actions_blocked()&&!checkpoints::travel_active()&&!native::ordinary_host_pending();};
        u32 staged=0;bool gathered=true;
        const auto begin=[&]{staged=0;gathered=true;return world_current()&&oxrmp_begin_host_stalker_census(&level->ObjectSpace,&level->Objects);};
        if(!begin())return;
        const auto collect=[&](const CActor& guest,const CSE_ALifeCreatureActor& entity,
            const observer_control::Lease&,const native_guest_actor::Observation& pose,const guest_motion::SolvedBody& solved){
            if(!gathered)return;
            if(!world_current()||staged>=bootstrap::max_managed_guests||&guest==g_actor||guest.ID()!=pose.id||entity.ID!=pose.id||!guest.g_Alive()||!pose.body.health||
               !solved.step||!(pose.body==solved.body)||pose.pitch!=solved.pitch||guest.spatial.node_ptr){gathered=false;return;}
            auto& mutable_guest=const_cast<CActor&>(guest);
            auto* support=mutable_guest.character_physics_support();
            if(!support||!support->movement()){gathered=false;return;}
            auto* body=support->movement()->PHCharacter();
            u64 step{};
            if(!body||!oxrmp_host_participant_body_exact(&Level().ObjectSpace,&Level().Objects,body,&mutable_guest,step)||step!=solved.step){gathered=false;return;}
            struct Candidate {OXRMPHostStalkerContact row{};float distance{};u16 id{};};
            std::array<Candidate,8> nearest{};u32 count=0;
            for(u32 n=0;n<Level().Objects.o_count();++n){
                auto* npc=smart_cast<CCustomMonster*>(Level().Objects.o_get_by_iterator(n));
                if(!npc||!npc->g_Alive()||!npc->getReady()||npc->getDestroy()||npc->H_Parent()||!npc->Visual()||!npc->GetCForm())continue;
                // The class ID and actual C++ type must agree. No broad
                // CBaseMonster/unknown modifier, flyer, physic corpse,
                // phantom or third-party creature is admitted.
                OXRMPHostContactKind kind;
                const auto cls=npc->GetClassId();
                if(typeid(*npc)==typeid(CAI_Stalker))kind=OXRMPHostContactKind::stalker;
                else if(typeid(*npc)==typeid(CAI_Boar))kind=OXRMPHostContactKind::boar;
                else if(typeid(*npc)==typeid(CAI_Flesh))kind=OXRMPHostContactKind::flesh;
                else if(typeid(*npc)==typeid(CAI_Dog))kind=OXRMPHostContactKind::blind_dog;
                else if(typeid(*npc)==typeid(CZombie)){
                    auto* zombie=static_cast<CZombie*>(npc);
                    if(zombie->time_dead_start||zombie->com_man().ta_is_active())continue;
                    kind=OXRMPHostContactKind::zombie;
                }
                else if(typeid(*npc)==typeid(CSnork)||typeid(*npc)==typeid(CAI_PseudoDog)||typeid(*npc)==typeid(CFracture)||
                        typeid(*npc)==typeid(CTushkano)){
                    auto* mutant=static_cast<CBaseMonster*>(npc);
                    if(mutant->com_man().is_jumping()||mutant->com_man().ta_is_active()||mutant->control().is_captured_pure())continue;
                    if(typeid(*npc)==typeid(CSnork))kind=OXRMPHostContactKind::snork;
                    else if(typeid(*npc)==typeid(CAI_PseudoDog))kind=OXRMPHostContactKind::pseudodog;
                    else if(typeid(*npc)==typeid(CFracture))kind=OXRMPHostContactKind::fracture;
                    else{
                        // This existing native melee species also has the
                        // stock ordinary walking/standing AI character body.
                        // No controlled, scripted or override animation state.
                        auto* tushkano=static_cast<CTushkano*>(npc);
                        if(tushkano->is_under_control()||tushkano->GetScriptControl()||tushkano->anim().has_override_animation()||
                           !tushkano->getVisible())continue;
                        kind=OXRMPHostContactKind::tushkano;
                    }
                }
                else continue;
                const auto expected=host_contact_class(kind);
                if(!expected.matches(cls))continue;
                const float distance=npc->Position().distance_to_sqr(guest.Position());
                if(!std::isfinite(distance)||distance>64.f)continue;
                auto better=[&](const Candidate& other){return distance<other.distance||(distance==other.distance&&npc->ID()<other.id);};
                if(count==nearest.size()&&!better(nearest.back()))continue;
                const bool stalker=kind==OXRMPHostContactKind::stalker;
                const auto agent_kind=stalker?AgentKind::stalker:AgentKind::mutant;
                // Contact geometry is not a general gameplay mutation
                // permit. A stock script-factory alias must match the exact
                // actual native C++ species above AND the committed canonical
                // host census birth, not merely a section or raw local ID.
                const auto birth=source->birth(*npc,stalker);
                const auto known=scan.agents.slots.find(npc->ID());
                if(!birth||!scan.agents.same_birth(npc->ID(),birth)||known==scan.agents.slots.end()||
                   !known->second.id||known->second.life!=AgentLife::alive||known->second.kind!=agent_kind||known->second.level!=scan.level||
                   known->second.story!=npc->story_id()||!npc->cNameSect().c_str()||known->second.section!=section_id(npc->cNameSect().c_str()))continue;
                const auto* stock=dynamic_cast<const CSE_ALifeMonsterAbstract*>(source->host.ID_to_entity(npc->ID()));
                if(!stock||stock->m_tClassID!=cls||!stock->m_bALifeControl||!stock->m_bOnline||!stock->g_Alive())continue;
                if(cls==expected.stock?!campaign_native::HostAgentSource::stock_entity(*stock,agent_kind):
                    !campaign_native::HostAgentSource::census_entity(*stock,agent_kind))continue;
                auto* native_support=npc->character_physics_support();
                if(!native_support||!native_support->movement()||npc->PPhysicsShell())continue;
                auto* native_body=native_support->movement()->PHCharacter();
                // Do not let a known unusable closer body consume one of
                // the eight actual solver candidates. Physics independently
                // proves the complete native membership before every joint.
                if(!native_body||!native_body->CastAICharacter()||native_body->PhysicsRefObject()!=npc||
                   !native_body->b_exist||!native_body->get_body()||!native_body->dSpace()||native_body->IsFreezed()||
                   !native_body->GetSpatialData().node_ptr)continue;
                if(std::any_of(nearest.begin(),nearest.begin()+count,[&](const Candidate& prior){
                    return prior.id==npc->ID()||prior.row.body==native_body;}))continue;
                const Candidate c{{native_body,npc,kind,cls},distance,npc->ID()};
                const auto pos=std::find_if(nearest.begin(),nearest.begin()+count,better);
                if(count<nearest.size())++count;
                std::move_backward(pos,nearest.begin()+count-1,nearest.begin()+count);*pos=c;
            }
            std::array<OXRMPHostStalkerContact,8> rows{};
            for(u32 i=0;i<count;++i)rows[i]=nearest[i].row;
            // Physics revalidates the actual model, exact ordinary ID, body,
            // ODE space/birth and stock spatial index before each joint.
            if(!world_current()||!oxrmp_set_host_stalker_contacts(&Level().ObjectSpace,&Level().Objects,body,&mutable_guest,rows.data(),count)){
                gathered=false;return;
            }
            ++staged; // also witness an actual empty nearby-NPC set
        };
        const bool current=native_guest_host_runtime::visit_managed_sensory_party_ai([&](const CActor& guest,const CSE_ALifeCreatureActor& entity,
            const observer_control::Lease& lease,const native_guest_actor::Observation& pose,const guest_motion::SolvedBody& solved,bool){collect(guest,entity,lease,pose,solved);});
        if(current&&gathered&&staged&&world_current()&&oxrmp_commit_host_stalker_census(&level->ObjectSpace,&level->Objects,staged))return;
        // A pending/unacknowledged additional invite must not break the
        // existing one actually held guest's collision experience. Discard
        // every staged prefix and retry the old independently acknowledged
        // motion observation. The native commit requires EXACTLY one held
        // physical body now; a first-row result can never mask a real cohort.
        clear();if(native_guest_host_runtime::remote_ai_owner()||!begin())return;
        const bool single_fallback=native_guest_host_runtime::visit_managed_attention(collect);
        if(!single_fallback||!gathered||staged!=1||!world_current()||!oxrmp_commit_host_stalker_census(&level->ObjectSpace,&level->Objects,staged))clear();
    } catch(...) {clear();}
#endif
}
}
