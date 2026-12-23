#pragma once
#include "oxrmp/session.hpp"
#include <array>
#include <string_view>
namespace oxrmp::party_profile {
// Stored values, not hashes: each identity is the two 64-bit words from the
// loaded OpenXRay xrGUID. Level name is also compared in Profile::adapter.
using Guid=std::array<std::uint64_t,2>;
struct World { Guid spawn{},graph{}; bool valid() const noexcept {return (spawn[0]||spawn[1])&&(graph[0]||graph[1]);} };
inline bool operator==(const World& a,const World& b) noexcept {return a.spawn==b.spawn&&a.graph==b.graph;}
inline constexpr std::string_view prefix="party16:";
inline bool reserved(std::string_view s) noexcept {return s.substr(0,prefix.size())==prefix;}
inline bool label_ok(std::string_view label) noexcept {
    if(label.empty()||label.size()>54)return false;
    for(char c:label)if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='-'||c=='_'||c=='.'))return false;
    return true;
}
inline std::string manifest(const World& world,std::string_view label){
    if(!world.valid()||!label_ok(label))return {};
    std::string out(prefix);constexpr char digits[]="0123456789abcdef";
    for(const auto& guid:{world.spawn,world.graph}){
        for(auto word:guid)for(int n=60;n>=0;n-=4)out+=digits[(word>>n)&15];
        out+=':';
    }
    out.append(label);return out;
}
inline bool is_campaign(const Profile& p) noexcept {
    std::string_view m=p.manifest,adapter=p.adapter;
    if(p.game!=Game::call_of_pripyat || p.protocol!=16 || adapter.size()<=10 || adapter.substr(0,10)!="openxray16" || adapter[10]!=':' || adapter.size()==11 || !reserved(m))return false;
    m.remove_prefix(prefix.size());
    for(unsigned i=0;i<2;++i){
        if(m.size()<33||m[32]!=':')return false;
        bool nonzero=false;for(char c:m.substr(0,32)){if(!((c>='0'&&c<='9')||(c>='a'&&c<='f')))return false;nonzero|=c!='0';}
        if(!nonzero)return false;
        m.remove_prefix(33);
    }
    return label_ok(m);
}
}
