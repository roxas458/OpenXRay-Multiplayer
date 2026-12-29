#pragma once
#include "oxrmp/native_npc_identity.hpp"
#include "GameObject.h"
#include "Actor.h"
#include "Level.h"
#include "oxrmp/observer_control.hpp"
#include "xrEngine/device.h"
#include "InventoryOwner.h"
#include "character_community.h"
#include "xrServerEntities/character_info.h"
#include "xrEngine/StringTable/StringTable.h"
#include "dialogue_view.hpp"

namespace oxrmp::npc_community_native {
namespace ni=native_npc_identity;
// Effective installed original runtime ordering, not a local story ID,
// mesh name, outfit, squad guess, or a peer-supplied localization string.
inline std::optional<ni::CommunityCatalogue> installed_catalogue(){
    if(!pSettings||!pSettings->section_exist("game_relations")||!pSettings->line_exist("game_relations","communities"))return {};
    const auto* raw=pSettings->r_string("game_relations","communities");
    return raw?ni::parse_communities(raw):std::nullopt;
}
// Caller is the current stock host's complete bidirectional ALife census.
// A real ready living native stalker owns its initialized CharacterInfo;
// use the same community registry that the original HUD consults, then
// check its actual index and ID against the effective installed catalogue.
inline std::uint64_t capture_owner(const CInventoryOwner& owner,const ni::CommunityCatalogue& catalogue){
    const auto index=owner.CharacterInfo().Community().index();
    if(index<0||std::size_t(index)>=catalogue.size())return 0;
    const auto* native=CHARACTER_COMMUNITY::GetByIndex(index,true);
    if(!native||native->index!=index||!native->id.c_str())return 0;
    const auto& local=catalogue[std::size_t(index)];
    if(local.id!=native->id.c_str()||section_id(native->id.c_str())!=local.token)return 0;
    return local.token;
}
inline std::uint64_t capture(CGameObject& obj,const ni::CommunityCatalogue& catalogue){
    if(!obj.getReady()||obj.getDestroy()||!obj.cast_stalker())return 0;
    const auto* owner=smart_cast<CInventoryOwner*>(&obj);if(!owner)return 0;
    return capture_owner(*owner,catalogue);
}
// Actual story actor, or the real private native CActor borrowed under the
// complete post-ACK visual owner visitor. The protected actor is deliberately
// not Ready and may not have an initialized CharacterInfo community. Never
// fabricate it from actor0, CSE defaults, inventory or monster-community.
inline std::uint64_t capture_actor(const CActor& actor,const ni::CommunityCatalogue& catalogue){
    if(!g_pGameLevel||!actor.g_Alive()||actor.getDestroy()||actor.ID()==UINT16_MAX)return 0;
    if(&actor==g_actor){
        if(actor.ID()!=0||!actor.getReady()||Level().Objects.net_Find(actor.ID())!=&actor)return 0;
    }else{
#if defined(OXRMP_NATIVE_GUEST_HOST_PARTICIPANT_FIXTURE)
        if(!actor.ID()||actor.getReady()||actor.is_spawned()||Level().Objects.net_Find(actor.ID())||
           !Level().Objects.OXRMP_ExactHostParticipant(&actor))return 0;
#else
        return 0;
#endif
    }
    return capture_owner(static_cast<const CInventoryOwner&>(actor),catalogue);
}
// Local host's optional hover labels use the very same native proof and
// exact own-frame lease/role/solved body step that the rendered label uses.
// Value-only storage; no native pointer or older body metadata retained.
struct PartyCommunity{
    observer_control::Lease lease;lifetime::Mark role;std::uint64_t step{},community{};
    PartyCommunity(const observer_control::Lease& l,const lifetime::Mark& r,std::uint64_t s,std::uint64_t c):lease(l),role(r),step(s),community(c){}
};
struct PartyCommunityFrame{u32 frame=u32(-1);std::vector<PartyCommunity> rows;};
inline PartyCommunityFrame& party_frame(){static PartyCommunityFrame frame;return frame;}
inline void clear_party()noexcept{auto& f=party_frame();f.frame=u32(-1);f.rows.clear();}
inline void publish_party(std::vector<PartyCommunity> rows){
    clear_party();if(rows.size()>bootstrap::max_managed_guests)return;
    for(std::size_t n=0;n<rows.size();++n){const auto& row=rows[n];
        if(!row.lease.alive()||!row.role.alive()||!row.step||!row.community)return;
        for(std::size_t i=0;i<n;++i)if(rows[i].lease.same_lifetime(row.lease)||rows[i].role.same(row.role))return;
    }
    auto& frame=party_frame();frame.rows=std::move(rows);frame.frame=Device.dwFrame;
}
inline std::uint64_t party_community(const observer_control::Lease& lease,const lifetime::Mark& role,std::uint64_t step){
    const auto& f=party_frame();if(!lease.alive()||!role.alive()||!step||f.frame!=Device.dwFrame)return 0;
    for(const auto& row:f.rows)if(row.lease.same_lifetime(lease)&&row.role.same(role)&&row.step==step&&row.lease.alive()&&row.role.alive())return row.community;
    return 0;
}
// Detached guest: no actor, CharacterInfo or static community registry
// needed. Local translation follows the original CHUDTarget convention.
inline std::string label(std::uint64_t token,bool russian){
    if(!token)return {};
    const auto catalogue=installed_catalogue();if(!catalogue)return {};
    for(const auto& row:*catalogue)if(row.token==token){
        const auto translated=StringTable().translate(row.id.c_str());
        if(!translated.c_str()||row.id==translated.c_str())return {};
        return dialogue_view::label(translated.c_str(),russian,96);
    }
    return {};
}
}
