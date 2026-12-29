#pragma once
#include <cstdint>
#include <initializer_list>
#include <optional>
#include <string>
#include <string_view>
// Closed, owner-local lookup of a direct authored pair in mounted stock
// spawn sections. Section, alias and profile are independent identifiers.
// No retail config text is embedded and no peer can send these values.
namespace oxrmp::stock_registered_contact {
inline bool key(std::string_view s)noexcept{
    if(s.empty()||s.size()>128)return false;
    for(const char c:s)if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_'||c=='-'))return false;
    return true;
}
inline std::string_view trim(std::string_view s)noexcept{
    const auto ws=[](char c){return c==' '||c=='\t'||c=='\r';};
    while(!s.empty()&&ws(s.front()))s.remove_prefix(1);
    while(!s.empty()&&ws(s.back()))s.remove_suffix(1);
    return s;
}
struct Authored{std::string alias,profile;};
struct Scan{bool section{};std::optional<Authored> authored;};
// Require both keys directly authored in this section. A duplicated
// section or key (even equal) is ambiguous. A missing direct story key
// is not evidence that the NPC has an authored story identity.
inline std::optional<Scan> scan(std::string_view bytes,std::string_view section){
    if(!key(section)||bytes.empty()||bytes.size()>65536)return {};
    Scan out;bool active=false;std::optional<std::string> alias,profile;
    while(!bytes.empty()){
        const auto stop=bytes.find('\n');auto line=bytes.substr(0,stop);
        bytes=stop==std::string_view::npos?std::string_view{}:bytes.substr(stop+1);
        line=trim(line.substr(0,line.find(';')));if(line.empty())continue;
        if(line.front()=='['){
            const auto end=line.find(']');if(end==std::string_view::npos)return {};
            active=trim(line.substr(1,end-1))==section;
            if(active){if(out.section)return {};out.section=true;}
            continue;
        }
        if(!active)continue;
        const auto eq=line.find('=');if(eq==std::string_view::npos)continue;
        const auto name=trim(line.substr(0,eq)),value=trim(line.substr(eq+1));
        auto* field=name=="story_id"?&alias:name=="character_profile"?&profile:nullptr;
        if(field){if(*field||!key(value))return {};field->emplace(value);}
    }
    if(alias&&profile)out.authored=Authored{*alias,*profile};
    return out;
}
// Bind the scoped interaction to the exact alias and profile, not to
// a display name or a recycled engine object ID. All identifiers come
// exclusively from validated mounted data and live host-owned resources.
inline std::uint64_t stamp(std::string_view section,std::string_view alias,std::string_view profile,std::string_view specific)noexcept{
    std::uint64_t h=UINT64_C(14695981039346656037);
    for(const auto part:{section,alias,profile,specific}){
        if(!key(part))return 0;
        for(const unsigned char c:part){h^=c;h*=UINT64_C(1099511628211);}
        h*=UINT64_C(1099511628211); // unambiguous NUL between identifier fields
    }
    return h;
}
}
