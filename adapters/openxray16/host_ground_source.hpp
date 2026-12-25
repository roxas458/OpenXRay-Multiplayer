#pragma once
#include "host_agent_source.hpp"
#include "xrServerEntities/xrServer_Objects_ALife_Items.h"
#include <algorithm>

namespace oxrmp::ground_native {
inline bool server_custody(const CSE_ALifeItem& item,const IClient& owner,const CSE_ALifeDynamicObject* registered,
    const CSE_Abstract* parent,u16 id,const char* section,u16 parent_id){
    if(id==UINT16_MAX||item.ID!=id||item.owner!=&owner||item.ID_Parent!=parent_id||item.m_story_id!=INVALID_STORY_ID||
       !section||!item.s_name.c_str()||std::strcmp(item.s_name.c_str(),section)||
       item.s_flags.test(M_SPAWN_OBJECT_ASPLAYER|M_SPAWN_OBJECT_PHANTOM))return false;
    if(item.m_bALifeControl?(registered!=&item||!item.m_bOnline):!!registered)return false;
    if(parent_id==UINT16_MAX)return !parent;
    return parent&&parent->ID==parent_id&&parent->owner==&owner&&std::count(parent->children.begin(),parent->children.end(),id)==1;
}
}
