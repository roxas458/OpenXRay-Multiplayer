#pragma once
#include <optional>
#include <string>
#include <string_view>

namespace oxrmp::stock_script_shape {
// Exact bounded stock community names from the installed character table and
// the same loaded callback's string literal. Never invent a default faction.
inline bool valid_community_id(std::string_view value)noexcept{
    if(value.empty()||value.size()>48)return false;
    for(char c:value)if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_'||c=='-'))return false;
    return true;
}
struct CommunityTest{std::string id;bool equals{};};
struct CommunityRead{std::string identity;bool passed{};};
inline std::optional<CommunityRead> community_read(const CommunityTest& test,const std::optional<std::string>& actual){
    if(!actual||!valid_community_id(*actual)||!valid_community_id(test.id))return {};
    // Both names are part of the immutable reviewed read, even when the
    // same comparison result is true before and after a faction change.
    return CommunityRead{std::string(test.equals?"community_eq=":"community_ne=")+test.id+";actual="+*actual,
        ((*actual==test.id)==test.equals)};
}
}
