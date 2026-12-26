#pragma once
#include <algorithm>
#include <cstdint>
#include <optional>
#include <string_view>
#include <vector>

namespace oxrmp::managed_sleep_story {
// Observed original flags, not a sleep authorization. tutorial_sleep is a
// persistent story fact and must never alone lock the campaign.
struct Flags{
    bool active{},sleeping{},tutorial{};
    bool idle()const noexcept{return !active&&!sleeping;}
    bool operator==(const Flags& b)const noexcept{return active==b.active&&sleeping==b.sleeping&&tutorial==b.tutorial;}
};
// These belong to the actual stock sleep script's start/cancel/wake
// sequence. The typed guest dialogue gate must not manufacture them.
inline bool reserved(std::string_view flag)noexcept{
    return flag=="sleep_active"||flag=="actor_is_sleeping"||flag=="tutorial_sleep";
}
inline bool valid_id(std::string_view id)noexcept{
    if(id.empty()||id.size()>128)return false;
    for(const char c:id)if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_'||c=='-'||c=='.'||c==':'))return false;
    return true;
}
// The caller must independently verify the live native owner. Read exactly
// the canonical installed vector; do not lazily create a row, query private
// guest knowledge, or guess an absent flag on an unknown registry.
template<class Rows>std::optional<Flags> read(const Rows* canonical,const Rows* installed)noexcept{
    try{
        if(canonical!=installed||(canonical&&canonical->size()>8192))return {};
        Flags out;
        if(!canonical)return out; // exact absent/absent owner row
        std::vector<std::string_view> ids;ids.reserve(canonical->size());
        std::optional<std::uint64_t> activated,started;
        for(const auto& row:*canonical){
            const auto* raw=row.info_id.c_str();if(!raw||!valid_id(raw))return {};
            const std::string_view id(raw);ids.push_back(id);
            if(id=="sleep_active"){out.active=true;activated=row.receive_time;}
            else if(id=="actor_is_sleeping"){out.sleeping=true;started=row.receive_time;}
            else if(id=="tutorial_sleep")out.tutorial=true;
        }
        std::sort(ids.begin(),ids.end());
        if(std::adjacent_find(ids.begin(),ids.end())!=ids.end()||(activated&&started&&*started<*activated))return {};
        // Sleeping without active is an actual orphan, not a fabricated idle
        // or successful wake. The coordinator decides recovery.
        return out;
    }catch(...){return {};}
}
}
