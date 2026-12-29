#pragma once
#include "oxrmp/native_npc_identity.hpp"
#include "GameObject.h"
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
inline std::uint64_t capture(CGameObject& obj,const ni::CommunityCatalogue& catalogue){
    if(!obj.getReady()||obj.getDestroy()||!obj.cast_stalker())return 0;
    const auto* owner=smart_cast<CInventoryOwner*>(&obj);if(!owner)return 0;
    const auto index=owner->CharacterInfo().Community().index();
    if(index<0||std::size_t(index)>=catalogue.size())return 0;
    const auto* native=CHARACTER_COMMUNITY::GetByIndex(index,true);
    if(!native||native->index!=index||!native->id.c_str())return 0;
    const auto& local=catalogue[std::size_t(index)];
    if(local.id!=native->id.c_str()||section_id(native->id.c_str())!=local.token)return 0;
    return local.token;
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
