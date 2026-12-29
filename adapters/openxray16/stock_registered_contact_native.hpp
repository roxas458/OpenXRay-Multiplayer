#pragma once
#include "stock_registered_contact.hpp"
#include "ai/stalker/ai_stalker.h"
#include "stock_story_life_native.hpp"
#include "managed_relation_native.hpp"
#include "original_surge_task_adapter_native.hpp"
namespace oxrmp::stock_registered_contact {
namespace native_detail {
namespace cop=original_surge_task::cop;
inline constexpr cop::NamedPin spawn_pins[]{
    {"creatures\\spawn_sections.ltx",{232,{{0xfa,0x89,0x36,0x8f,0xd7,0x31,0xcc,0x52,0x98,0x64,0x03,0xb2,0x88,0x16,0x81,0x85,0xe8,0x78,0x2a,0xdd}},UINT64_C(0x510e4ae3a29959db)}},
    {"creatures\\spawn_sections_general.ltx",{9974,{{0xcd,0xf2,0x2a,0xcc,0x04,0x2e,0xc4,0xc8,0xb4,0x51,0x27,0xbe,0x28,0x99,0xd1,0x29,0x34,0x0d,0x71,0xd0}},UINT64_C(0x27e5a82c31b2fa41)}},
    {"creatures\\spawn_sections_jupiter.ltx",{28787,{{0x23,0x3a,0xde,0xd6,0x4c,0x7d,0x6f,0x0a,0x45,0x6f,0x3e,0x2f,0x9d,0x26,0x0f,0xa5,0x99,0x07,0xcb,0x0c}},UINT64_C(0x08d89e1e4c882414)}},
    {"creatures\\spawn_sections_labx8.ltx",{3863,{{0xca,0x57,0xd8,0x89,0x7d,0x63,0xc2,0x58,0xf6,0xad,0x2a,0x16,0xe7,0x26,0xb7,0x36,0x4d,0x16,0x36,0xba}},UINT64_C(0xe92d3ef28ed847c1)}},
    {"creatures\\spawn_sections_pripyat.ltx",{24385,{{0x82,0xa4,0xa3,0xd0,0x20,0x80,0x06,0x41,0x0e,0x2c,0x7e,0x1a,0x05,0x25,0xcc,0x2c,0xc9,0x60,0x31,0x3c}},UINT64_C(0x3f339ad5a87648e4)}},
    {"creatures\\spawn_sections_underpass.ltx",{2524,{{0x3f,0xf0,0x9a,0xfe,0x74,0x01,0x5b,0x67,0x07,0xeb,0x47,0x3c,0x57,0x3c,0x0e,0x9e,0x27,0x8c,0x2f,0xfe}},UINT64_C(0x014a520299c41fc5)}},
    {"creatures\\spawn_sections_zaton.ltx",{25774,{{0x56,0x0e,0xec,0xea,0x9c,0x84,0xc4,0x95,0x3e,0xf9,0x61,0xc4,0xa1,0xe0,0x90,0xfd,0x7c,0x9d,0x36,0xf6}},UINT64_C(0xe923e3dbed5cb3dc)}}
};
inline constexpr cop::NamedPin profile_pin={"gameplay\\npc_profile.xml",{32096,{{0x57,0x73,0x2d,0x87,0x26,0x32,0x84,0x13,0x00,0x80,0xd2,0x3f,0x25,0x31,0xc6,0x28,0x62,0xaa,0xc8,0x65}},UINT64_C(0x0c0e444f3b3a3be1)}};
inline constexpr cop::NamedPin specific_pins[]{
    {"gameplay\\character_desc_general.xml",{212828,{{0xe6,0xdd,0xe1,0xe3,0xfe,0x4f,0xb2,0x5c,0x67,0x51,0x50,0xd5,0xd9,0x72,0xdc,0x0f,0x7a,0xee,0xc0,0x44}},UINT64_C(0xe05b0791df2d19bc)}},
    {"gameplay\\character_desc_zaton.xml",{75971,{{0x1a,0x9a,0xfc,0x6c,0xa4,0x6a,0x63,0x6b,0xf1,0xe6,0xef,0xa6,0x1e,0xd3,0x24,0x79,0xcb,0x45,0x3a,0x76}},UINT64_C(0xdd4eee1321f3edf5)}},
    {"gameplay\\character_desc_pripyat.xml",{44144,{{0x69,0xf8,0x89,0x14,0x05,0x66,0x8f,0xf2,0xae,0x6e,0xdf,0x48,0x6c,0xd3,0xfb,0x42,0x6b,0xae,0xe4,0xf0}},UINT64_C(0x2c1d5888daeb6aee)}},
    {"gameplay\\character_desc_jupiter.xml",{133461,{{0x73,0xfc,0x4a,0x83,0x49,0xe3,0xc2,0xf4,0x81,0xef,0x1d,0x82,0xd7,0x3e,0xee,0x18,0xa6,0x53,0xc8,0x34}},UINT64_C(0x8e8edcb5c5a63e40)}},
    {"gameplay\\character_desc_underpass.xml",{5841,{{0x4b,0x68,0xa8,0xfa,0xf9,0x81,0xc0,0x5e,0xea,0x4b,0xcf,0xbd,0x26,0x87,0x46,0x38,0x7e,0xec,0xac,0x12}},UINT64_C(0xac0b0b8d8c301dda)}}
};
inline std::optional<Scan> mounted(const cop::NamedPin& pin,std::string_view section){
    string_path file{};if(!FS.update_path(file,"$game_config$",pin.name,false))return {};
    const auto* desc=FS.GetFileDesc(file);
    if(!desc||desc->size_real!=pin.pin.size||!desc->size_compressed)return {};
    struct Reader{IReader* p;~Reader(){if(p)FS.r_close(p);}} in{FS.r_open(file)};
    if(!in.p||in.p->length()!=pin.pin.size||!in.p->pointer())return {};
    const auto* data=static_cast<const char*>(in.p->pointer());
    const std::string_view bytes(data,pin.pin.size);
    if(!cop::matches(pin.pin,bytes,crypto::xr_sha1::calculate(reinterpret_cast<const u8*>(data),static_cast<u32>(pin.pin.size))))return {};
    return scan(bytes,section);
}
}
// Validate the actual stock script-registered CSE and live character
// profile. No stock profile selector (may randomize or change registry),
// Lua getter execution, guest identifiers, or guessed section==story alias.
inline std::optional<std::uint64_t> review(CGameObject& npc,CInventoryOwner& owner,const CSE_ALifeHumanStalker& stock){
    using namespace native_detail;
    if(typeid(npc)!=typeid(CAI_Stalker)||!g_pGameLevel||!pSettings||!g_ai_space||!ai().get_alife()||
       !GEnv.ScriptEngine||GEnv.ScriptEngine->current_thread()||!Level().Server||!xr_FS||
       !FS.path_exist("$game_config$")||FS.m_Flags.test(CLocatorAPI::flNeedRescan)||
       npc.story_id()!=INVALID_STORY_ID||stock.m_story_id!=INVALID_STORY_ID||!npc.ID()||npc.ID()==UINT16_MAX||
       stock.ID!=npc.ID()||!stock.m_bALifeControl||!stock.m_bOnline||!stock.g_Alive()||
       Level().Objects.net_Find(npc.ID())!=&npc||Level().Server->ID_to_entity(npc.ID())!=&stock||
       ai().alife().objects().object(stock.ID,true)!=&stock||smart_cast<CInventoryOwner*>(&npc)!=&owner)return {};
    const auto section=npc.cNameSect();
    if(!section.c_str()||!key(section.c_str())||section!=stock.s_name)return {};
    std::optional<Authored> authored;unsigned matched=0;
    for(const auto& file:spawn_pins){
        const auto source=mounted(file,section.c_str());if(!source)return {};
        if(source->section){
            if(++matched!=1||!source->authored)return {};
            authored=source->authored;
        }
    }
    if(matched!=1||!authored||!original_surge_task::cop_resource("$game_config$",profile_pin.name,profile_pin.pin))return {};
    if(!pSettings->line_exist("profiles","files")||!pSettings->line_exist("profiles","specific_characters_files"))return {};
    const auto* profiles=pSettings->r_string("profiles","files");
    const auto* catalogues=pSettings->r_string("profiles","specific_characters_files");
    // Match the exact stock loader file list, allowing whitespace only.
    if(!profiles||trim(profiles)!="npc_profile"||!catalogues)return {};
    const auto compact=[](std::string_view s){std::string out;for(const char c:s)if(c!=' '&&c!='\t')out.push_back(c);return out;};
    if(compact(catalogues)!="character_desc_general,character_desc_zaton,character_desc_pripyat,character_desc_jupiter,character_desc_underpass")return {};
    for(const auto& file:specific_pins)if(!original_surge_task::cop_resource("$game_config$",file.name,file.pin))return {};
    if(!pSettings->line_exist(section,"story_id")||!pSettings->line_exist(section,"character_profile"))return {};
    const auto* alias=pSettings->r_string(section,"story_id");
    const auto* configured=pSettings->r_string(section,"character_profile");
    const auto profile=owner.CharacterInfo().Profile(),specific=owner.CharacterInfo().OXRMP_SpecificCharacterId();
    if(!alias||!configured||authored->alias!=alias||authored->profile!=configured||
       !profile.c_str()||!specific.c_str()||!key(specific.c_str())||authored->profile!=profile.c_str()||
       stock.m_sCharacterProfile!=profile||stock.m_SpecificCharacter!=specific)return {};
    // The original named profiles usually select by class rather than a
    // fixed ID. Observe the actual existing CSE choice; never call
    // specific_character(), which can populate random/registry state.
    const auto* row=managed_relation::row<CCharacterInfo>(profile);
    const auto* chosen=managed_relation::row<CSpecificCharacter>(specific);
    if(!row||!chosen)return {};
    const auto n=row->_xml->NavigateToNode(row->_xml->GetRoot(),"character",row->pos_in_file);
    const auto c=chosen->_xml->NavigateToNode(chosen->_xml->GetRoot(),"specific_character",chosen->pos_in_file);
    if(!n||!c||std::string_view(row->_xml->ReadAttrib(n,"id",""))!=profile.c_str()||
       std::string_view(chosen->_xml->ReadAttrib(c,"id",""))!=specific.c_str())return {};
    const auto fixed_count=row->_xml->GetNodesNum(n,"specific_character");if(fixed_count>1)return {};
    if(fixed_count){
        const auto* fixed=managed_relation::fixed(*row->_xml,n,profile.c_str());if(!fixed||specific!=fixed)return {};
    }else{
        // Pinned stock loader lowercases the profile class and repeatedly
        // reads the first specific_character class. Require that exact
        // actual class match; no guessed specific==profile or faction.
        if(row->_xml->GetNodesNum(n,"class")!=1||!chosen->_xml->GetNodesNum(c,"class")||
           chosen->_xml->ReadAttribInt(c,"no_random",0)==1)return {};
        const auto* pclass=row->_xml->Read(n,"class",0,nullptr);
        const auto* cclass=chosen->_xml->Read(c,"class",0,nullptr);
        if(!pclass||!cclass||!key(pclass)||!key(cclass)||xr_stricmp(pclass,cclass)!=0)return {};
    }
    namespace registry=stock_story_life_condition::contact_trace;
    if(registry::observe_registered_pair(GEnv.ScriptEngine->lua(),authored->alias.c_str(),npc.ID(),true)!=registry::Pair::matched)return {};
    const auto identity=stamp(section.c_str(),authored->alias,authored->profile,specific.c_str());
    return identity?std::optional<std::uint64_t>(identity):std::nullopt;
}
}
