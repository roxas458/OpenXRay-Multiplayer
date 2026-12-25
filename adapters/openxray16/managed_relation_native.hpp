#pragma once
#include "character_info.h"
#include "entity_alive.h"
#include "monster_community.h"
#include "xrServer_Objects_ALife_Monsters.h"
#include "xrUICore/XML/xrUIXmlParser.h"
#include <charconv>
#include <optional>
#include <string_view>
// Read ONLY the explicitly fixed installed profile of the managed actor's own
// configured section. No random profile chooser, CSE setter (which changes
// global ALife, supplies and money), host actor, or default-faction shortcut.
namespace oxrmp::managed_relation {
inline bool key(std::string_view s){
    if(s.empty()||s.size()>128)return false;
    for(char c:s)if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_'||c=='-'))return false;
    return true;
}
inline std::optional<int> value(const CUIXml& xml,CONST_XML_NODE n,const char* tag,int missing){
    if(!n||xml.GetNodesNum(n,tag)!=1)return {};
    const auto* p=xml.Read(n,tag,0,nullptr);if(!p)return {};const std::string_view s(p);
    int out=0;const auto r=std::from_chars(s.data(),s.data()+s.size(),out);
    return r.ec==std::errc{}&&r.ptr==s.data()+s.size()&&out!=missing?std::optional<int>(out):std::nullopt;
}
template<class T> inline const ITEM_DATA* row(const shared_str& id){
    if(!id.c_str()||!key(id.c_str()))return nullptr;
    const auto count=T::OXRMP_IndexCount();if(!count||count>8192)return nullptr;
    const ITEM_DATA* one=nullptr;
    for(unsigned i=0;i<count;++i){const auto* r=T::GetByIndex(i,true);if(r&&r->id==id){if(one)return nullptr;one=r;}}
    return one&&one->_xml&&!one->_xml->IsErrored()&&one->_xml->GetRoot()?one:nullptr;
}
inline const char* fixed(const CUIXml& xml,CONST_XML_NODE n,const char* profile){
    if(!n||!profile||!key(profile)||std::string_view(xml.ReadAttrib(n,"id",""))!=profile||
       xml.GetNodesNum(n,"specific_character")!=1)return nullptr;
    const char* id=xml.Read(n,"specific_character",0,nullptr);return id&&key(id)?id:nullptr;
}
struct Seed{shared_str profile,specific;int community,rank,reputation;CUIXml* profile_xml;CUIXml* specific_xml;};
inline std::optional<Seed> source(const CSE_ALifeCreatureActor& e){
    if(!e.ID||e.ID==u16(-1)||e.m_bALifeControl||!pSettings||!e.s_name.c_str()||!e.m_sCharacterProfile.c_str()||
       !pSettings->line_exist(e.s_name,"character_profile")||e.m_sCharacterProfile!=pSettings->r_string(e.s_name,"character_profile"))return {};
    const auto* pr=row<CCharacterInfo>(e.m_sCharacterProfile);if(!pr)return {};
    auto pn=pr->_xml->NavigateToNode(pr->_xml->GetRoot(),"character",pr->pos_in_file);
    const auto* id=fixed(*pr->_xml,pn,e.m_sCharacterProfile.c_str());if(!id||(e.m_SpecificCharacter.size()&&e.m_SpecificCharacter!=id))return {};
    const auto* sr=row<CSpecificCharacter>(id);if(!sr)return {};
    auto& x=*sr->_xml;auto n=x.NavigateToNode(x.GetRoot(),"specific_character",sr->pos_in_file);
    if(!n||std::string_view(x.ReadAttrib(n,"id",""))!=id||x.GetNodesNum(n,"community")!=1||
       (x.ReadAttribInt(n,"team_default",0)==1&&x.ReadAttribInt(n,"no_random",0)==1))return {};
    const auto* name=x.Read(n,"community",0,nullptr);const auto rank=value(x,n,"rank",NO_RANK),rep=value(x,n,"reputation",NO_REPUTATION);
    if(!name||!key(name)||!rank||!rep||!CHARACTER_COMMUNITY::OXRMP_IndexCount()||
       !CHARACTER_RANK::OXRMP_IndexCount()||!CHARACTER_REPUTATION::OXRMP_IndexCount())return {};
    const int ci=CHARACTER_COMMUNITY::IdToIndex(name,NO_COMMUNITY_INDEX,true);
    if(ci==NO_COMMUNITY_INDEX||(e.m_community_index!=NO_COMMUNITY_INDEX&&e.m_community_index!=ci)||
       (e.m_rank!=NO_RANK&&e.m_rank!=*rank)||(e.m_reputation!=NO_REPUTATION&&e.m_reputation!=*rep))return {};
    return Seed{pr->id,sr->id,ci,*rank,*rep,pr->_xml,sr->_xml};
}
inline bool matches(const CInventoryOwner& a,const Seed& s){
    return a.CharacterInfo().Profile()==s.profile&&a.CharacterInfo().OXRMP_SpecificCharacterId()==s.specific&&
           a.Community()==s.community&&a.Rank()==s.rank&&a.Reputation()==s.reputation;
}
inline bool prepare(CInventoryOwner& a,const CSE_ALifeCreatureActor& e){
    const auto s=source(e);if(!s)return false;
    if(matches(a,*s))return true;
    if(a.CharacterInfo().Profile().size()||a.CharacterInfo().OXRMP_SpecificCharacterId().size()||
       a.Community()!=NO_COMMUNITY_INDEX||a.Rank()!=NO_RANK||a.Reputation()!=NO_REPUTATION)return false;
    struct Restore{CUIXml& x;XML_NODE old;~Restore(){x.SetLocalRoot(old);}};
    Restore rp{*s->profile_xml,s->profile_xml->GetLocalRoot()},rs{*s->specific_xml,s->specific_xml->GetLocalRoot()};
    a.CharacterInfo().Load(s->profile);a.CharacterInfo().InitSpecificCharacter(s->specific);
    return matches(a,*s);
}
// CEntityAlive's constructor leaves species at -1; the protected actor never
// enters ordinary CEntityAlive::Load or CEntity::net_Spawn. Seed the actual
// native local species/team fields from its own CSE and installed section,
// never by copying actor0 or registering in stock seniority/team/squad tables.
struct MonsterSeed {MONSTER_COMMUNITY_INDEX species;u8 team,squad,group;};
inline std::optional<MonsterSeed> monster_source(const CSE_ALifeCreatureActor& e){
    if(!pSettings||!e.ID||e.ID==u16(-1)||e.m_bALifeControl||!e.s_name.c_str()||
       !pSettings->line_exist(e.s_name,"species"))return {};
    const auto* name=pSettings->r_string(e.s_name,"species");
    const auto count=MONSTER_COMMUNITY::OXRMP_IndexCount();if(!name||!key(name)||!count||count>8192)return {};
    const auto species=MONSTER_COMMUNITY::IdToIndex(name,NO_MONSTER_COMMUNITY_INDEX,true);
    if(species<0||std::size_t(species)>=count)return {};
    return MonsterSeed{species,e.s_team,e.s_squad,e.s_group};
}
inline bool monster_matches(const CEntityAlive& a,const MonsterSeed& s){
    return a.monster_community&&a.monster_community->index()==s.species&&
        a.g_Team()==s.team&&a.g_Squad()==s.squad&&a.g_Group()==s.group;
}
inline bool prepare_monster(CEntityAlive& a,const CSE_ALifeCreatureActor& e){
    const auto seed=monster_source(e);if(!seed||!a.monster_community)return false;
    const auto old=a.monster_community->index();if(old!=NO_MONSTER_COMMUNITY_INDEX&&old!=seed->species)return false;
    // These are exactly the stock entity's local scalar fields (no callbacks,
    // no team registration). Do not read their uninitialized old values.
    a.id_Team=seed->team;a.id_Squad=seed->squad;a.id_Group=seed->group;
    a.monster_community->set(seed->species);
    return monster_matches(a,*seed);
}

}
