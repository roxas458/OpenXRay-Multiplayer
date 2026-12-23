#pragma once
#include "xrServerEntities/xrServer_Objects_ALife_Monsters.h"
#include <bitset>
namespace oxrmp::quest_actor_condition {
// Additional exclusion, never admission: if a child appears in the host story
// actor AND participant (or twice in either list), even an otherwise valid
// personal inventory read must not be used. No engine/script calls or writes.
inline bool distinct_children(const CSE_ALifeCreatureActor* story,const CSE_ALifeCreatureActor* member)noexcept{
    if(!story||!member||story==member||story->ID!=0||!member->ID||member->ID==u16(-1)||
       story->children.size()>4096||member->children.size()>256)return false;
    std::bitset<65536> seen;
    const auto unique=[&](const auto& children){
        for(const auto id:children){
            if(!id||id==u16(-1)||id==member->ID||seen[id])return false;
            seen[id]=true;
        }
        return true;
    };
    return unique(story->children)&&unique(member->children);
}
}
