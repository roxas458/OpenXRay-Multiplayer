#pragma once
#include "original_cop_surge.hpp"
#include <array>
#include <set>
#include <string>
#include <string_view>

// Pin the entire installed retail dialogue source classes, not individual
// quest IDs. These are hashes/sizes of owner-provided CoP 1.6.02 resources;
// no retail dialogue/sound/script bytes are included.
namespace oxrmp::stock_registry_xml {
struct Source{const char* path;original_surge_task::cop::Pin pin;};
inline constexpr std::array<Source,4> sources{{
    {"gameplay\\dialogs.xml",{97792,{{0xdf,0x68,0x64,0x07,0x04,0x29,0xca,0x6e,0x1c,0xf6,0xcd,0xff,0xb3,0x4d,0xc6,0xef,0x17,0x2a,0x90,0x78}},UINT64_C(0x6b47492517cb5b10)}},
    {"gameplay\\dialogs_zaton.xml",{324093,{{0xe9,0x05,0xd5,0x78,0x24,0xf5,0xdd,0xad,0x9a,0xdf,0x70,0xbb,0x29,0xcd,0xed,0x65,0xc8,0x29,0x17,0x50}},UINT64_C(0x4f7d8921e20ed10b)}},
    {"gameplay\\dialogs_jupiter.xml",{395213,{{0xe2,0x94,0xfe,0x68,0x84,0xb5,0x12,0x91,0xab,0x5a,0x54,0x45,0x88,0x11,0x17,0x4b,0x64,0xfd,0x05,0xc4}},UINT64_C(0x968e83b41b7ab4be)}},
    {"gameplay\\dialogs_pripyat.xml",{84535,{{0x55,0x86,0xc4,0x5a,0x80,0xd5,0x7c,0xff,0x54,0xb8,0xb2,0x6e,0xab,0xaa,0xa9,0x53,0x03,0x47,0xbe,0xf6}},UINT64_C(0x0e66400e62345b56)}}
}};
inline const Source* source(std::string_view path)noexcept{
    for(const auto& row:sources){
        const std::string_view expected=row.path;
        if(path.size()!=expected.size())continue;
        bool same=true;
        for(std::size_t i=0;i<path.size();++i)
            if((path[i]=='/'?'\\':path[i])!=expected[i]){same=false;break;}
        if(same)return &row;
    }
    return nullptr;
}
// A pure dialogue flag can otherwise let the original delayed task manager
// award actor zero for the guest's choice. Derive a conservative set of
// signed completion predicates from the actual pinned regional task rows.
// This is not a task implementation, payout amount, or new story-ID list.
// Parsing only literal signed flag tokens in complete condition rows, and only
// when the same task has a reward field, leaves ordinary lead/title/marker
// changes available. Conditional/repeated rewards stay with their provider.
inline bool flag_char(char c)noexcept{
    return (c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_'||c=='-'||c=='.'||c==':' ;
}
inline std::string_view trim(std::string_view s)noexcept{
    constexpr auto whitespace=" \t\r\n";
    const auto first=s.find_first_not_of(whitespace);
    if(first==std::string_view::npos)return {};
    return s.substr(first,s.find_last_not_of(whitespace)-first+1);
}
inline std::set<std::string> paid_predicate_flags(std::string_view source,char polarity){
    if(polarity!='+'&&polarity!='-')return {};
    std::set<std::string> result,pending;bool paid=false;
    const auto finish=[&]{if(paid)result.insert(pending.begin(),pending.end());pending.clear();paid=false;};
    while(!source.empty()){
        const auto end=source.find('\n');
        auto line=source.substr(0,end);
        source=end==std::string_view::npos?std::string_view{}:source.substr(end+1);
        line=trim(line.substr(0,line.find(';')));
        if(line.empty())continue;
        if(line.front()=='['){finish();continue;}
        const auto equal=line.find('=');if(equal==std::string_view::npos)continue;
        const auto key=trim(line.substr(0,equal)),value=trim(line.substr(equal+1));
        if(key.substr(0,7)=="reward_"&&!value.empty())paid=true;
        if(key.substr(0,9)!="condlist_"||value.find("complete")==std::string_view::npos)continue;
        // Examine only authored conditions of the requested polarity in
        // braces, not the subsequent % action % or opposite predicate.
        bool predicate=false;
        for(std::size_t i=0;i<value.size();++i){
            if(value[i]=='{'){predicate=true;continue;}
            if(value[i]=='}'){predicate=false;continue;}
            if(!predicate||value[i]!=polarity)continue;
            const auto begin=i+1;while(i+1<value.size()&&flag_char(value[i+1]))++i;
            if(i+1>begin)pending.emplace(value.substr(begin,i+1-begin));
        }
    }
    finish();return result;
}
inline std::set<std::string> paid_completion_flags(std::string_view source){return paid_predicate_flags(source,'+');}
inline std::set<std::string> paid_removal_flags(std::string_view source){return paid_predicate_flags(source,'-');}

}
