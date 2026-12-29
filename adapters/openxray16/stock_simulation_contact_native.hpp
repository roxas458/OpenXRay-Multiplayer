#pragma once
#include "stock_registered_contact_native.hpp"
#include "typed_stock_metadata.hpp"
// A simulation NPC's actual ALife object registration is different from a
// Lua-authored story alias. Admit only original ordinary sections for which
// we can prove the live chosen profile, included dialogue list and neutral
// or friendly native contact. The caller still owns birth/reach checks and
// restricts these contacts to the original shared Skadovsk conversation.
namespace oxrmp::stock_simulation_contact {
namespace pin=stock_registered_contact::native_detail;
namespace original=original_surge_task::cop;
namespace md=typed_stock_quest::metadata;
inline constexpr original::NamedPin dialogues_pin{"gameplay\\character_dialogs.xml",{550,{{0x8a,0x94,0x64,0x9f,0xf3,0x25,0x41,0x52,0x44,0xd4,0x03,0xf6,0x21,0x2a,0x25,0x71,0x8c,0x44,0x25,0x8b}},UINT64_C(0x1f411116e4251f93)}};
inline std::optional<std::string> faction(std::string_view section){
    constexpr std::pair<const char*,const char*> groups[]={{"stalker","stalker"},{"bandit","bandit"},
                       {"duty","dolg"},{"freedom","freedom"},{"military","army"},{"killer","killer"}};
    for(const auto& row:groups){
        const auto prefix=std::string("sim_default_")+row.first+"_";
        if(section.size()==prefix.size()+1&&section.substr(0,prefix.size())==prefix&&section.back()>='0'&&section.back()<='4')return std::string(row.second);
    }
    return {};
}
inline std::optional<std::uint64_t> review(CGameObject& obj,CInventoryOwner& owner,const CSE_ALifeHumanStalker& stock){
    const auto* npc=dynamic_cast<const CAI_Stalker*>(&obj);
    if(!npc||typeid(*npc)!=typeid(CAI_Stalker)||!g_pGameLevel||!g_ai_space||!ai().get_alife()||!Level().Server||!pSettings||
       !GEnv.ScriptEngine||GEnv.ScriptEngine->current_thread()||!xr_FS||FS.m_Flags.test(CLocatorAPI::flNeedRescan)||
       npc->story_id()!=INVALID_STORY_ID||stock.m_story_id!=INVALID_STORY_ID||!stock.m_bALifeControl||!stock.m_bOnline||!stock.g_Alive()||
       npc->ID()!=stock.ID||!stock.ID||stock.ID==UINT16_MAX||Level().Objects.net_Find(stock.ID)!=npc||
       Level().Server->ID_to_entity(stock.ID)!=&stock||ai().alife().objects().object(stock.ID,true)!=&stock||
       smart_cast<const CInventoryOwner*>(npc)!=&owner)return {};
    const auto section=npc->cNameSect();if(!section.c_str()||section!=stock.s_name)return {};
    const auto group=faction(section.c_str());if(!group)return {};
    // Exactly one original section, with no authored story alias in this
    // source. Verify the whole spawn catalogue as for authored contacts.
    unsigned matched=0;
    for(const auto& file:pin::spawn_pins){
        const auto row=pin::mounted(file,section.c_str());if(!row)return {};
        if(row->section){if(++matched!=1||row->authored||file.pin.stamp!=pin::spawn_pins[1].pin.stamp)return {};}
    }
    if(matched!=1||pSettings->line_exist(section,"story_id")||!pSettings->line_exist(section,"character_profile")||
       !pSettings->line_exist(section,"community"))return {};
    const auto* profile_name=pSettings->r_string(section,"character_profile");
    const auto* faction_name=pSettings->r_string(section,"community");
    const auto profile=owner.CharacterInfo().Profile(),specific=owner.CharacterInfo().OXRMP_SpecificCharacterId();
    const auto community=owner.CharacterInfo().Community().id();
    if(!profile_name||!faction_name||!profile.c_str()||!specific.c_str()||!community.c_str()||
       section!=profile||profile!=profile_name||stock.m_sCharacterProfile!=profile||stock.m_SpecificCharacter!=specific||
       (*group=="army"?std::string_view(faction_name)!="military":std::string_view(faction_name)!=*group)||*group!=community.c_str()||owner.Community()!=stock.m_community_index)return {};
    if(!original_surge_task::cop_resource("$game_config$",pin::profile_pin.name,pin::profile_pin.pin)||
       !original_surge_task::cop_resource("$game_config$",dialogues_pin.name,dialogues_pin.pin))return {};
    for(const auto& file:pin::specific_pins)if(!original_surge_task::cop_resource("$game_config$",file.name,file.pin))return {};
    if(!pSettings->line_exist("profiles","files")||!pSettings->line_exist("profiles","specific_characters_files"))return {};
    const auto* profiles=pSettings->r_string("profiles","files"),*catalogue=pSettings->r_string("profiles","specific_characters_files");
    if(!profiles||stock_registered_contact::trim(profiles)!="npc_profile"||!catalogue)return {};
    std::string compact;for(char c:std::string_view(catalogue))if(c!=' '&&c!='\t')compact.push_back(c);
    if(compact!="character_desc_general,character_desc_zaton,character_desc_pripyat,character_desc_jupiter,character_desc_underpass")return {};
    const auto* p=managed_relation::row<CCharacterInfo>(profile);
    const auto* c=managed_relation::row<CSpecificCharacter>(specific);
    if(!p||!c)return {};
    const auto pn=p->_xml->NavigateToNode(p->_xml->GetRoot(),"character",p->pos_in_file);
    const auto cn=c->_xml->NavigateToNode(c->_xml->GetRoot(),"specific_character",c->pos_in_file);
    if(!pn||!cn||!md::same_text(p->_xml->ReadAttrib(pn,"id",nullptr),profile.c_str())||
       !md::same_text(c->_xml->ReadAttrib(cn,"id",nullptr),specific.c_str())||
       p->_xml->GetNodesNum(pn,"specific_character")||p->_xml->GetNodesNum(pn,"class")!=1||
       !md::same_text(p->_xml->Read(pn,"class",0,nullptr),profile.c_str())||
       !c->_xml->GetNodesNum(cn,"class")||!md::same_text(c->_xml->Read(cn,"class",0,nullptr),profile.c_str())||
       c->_xml->ReadAttribInt(cn,"no_random",0)==1||
       c->_xml->GetNodesNum(cn,"start_dialog")!=1||!md::same_text(c->_xml->Read(cn,"start_dialog",0,nullptr),"hello_dialog"))return {};
    auto current=md::strings(owner.CharacterInfo().ActorDialogs());
    const auto original_list=md::sequence(*c->_xml,cn,"actor_dialog");
    // Match the exact, pinned include's nine original dialogue IDs. The
    // native catalogue may carry no extra or custom topic.
    const std::vector<std::string> expected{"about_skadovsk_dialog_stalkers","about_skadovsk_dialog_bandit",
        "about_quests_dialog_stalkers","about_quests_dialog_bandit","about_quests_dialog_freedom","about_quests_dialog_dolg",
        "dm_universal_dialog","dm_traveler_dialog","actor_break_dialog"};
    if(!current||!original_list||*current!=expected||*original_list!=expected)return {};
    // Tagged provenance identity, scoped by actual native entity birth and
    // peer/agent lease outside this evaluator. No invented story ID or alias.
    const auto identity=stock_registered_contact::stamp(section.c_str(),"simulation",profile.c_str(),specific.c_str());
    return identity?std::optional<std::uint64_t>(identity):std::nullopt;
}
}
