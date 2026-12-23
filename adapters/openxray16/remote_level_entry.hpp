#pragma once
#include <string>
#include <string_view>

// The only supported target-side action in a cold Shared Campaign probe: inspect
// resources the local stock VFS already lists. No archive mount, simulation,
// KERNEL:start, gameplay-ready, level load, guest journal or input callbacks.
namespace oxrmp::remote_entry {
enum class Assets {present,not_mounted,incomplete,unsupported,ambiguous};
inline constexpr bool stock_client_entry_available() noexcept { return false; }
inline bool component(std::string_view s) noexcept {
    if(s.empty()||s.size()>54)return false;
    for(char c:s)if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||
                     (c>='0'&&c<='9')||c=='-'||c=='_'))return false;
    return true;
}
inline bool same_component(std::string_view a,std::string_view b) noexcept {
    if(a.size()!=b.size())return false;
    const auto fold=[](char c){return c>='A'&&c<='Z'?char(c-'A'+'a'):c;};
    for(std::size_t n=0;n<a.size();++n)if(fold(a[n])!=fold(b[n]))return false;
    return true;
}
template<class Folders,class Exists> Assets mounted(std::string_view target,const Folders& local,Exists&& exists){
    if(!component(target)||local.size()>512)return Assets::unsupported;
    std::string_view folder;
    for(const char* item:local){
        if(!item)continue;
        std::string_view entry(item);
        if(entry.empty()||(entry.back()!='/'&&entry.back()!='\\'))continue;
        const auto leaf=entry.substr(0,entry.size()-1);
        if(!component(leaf)||!same_component(leaf,target))continue;
        if(!folder.empty())return Assets::ambiguous;
        folder=entry;
    }
    if(folder.empty())return Assets::not_mounted;
    // Use the enumerated local spelling and separator, never build a path from
    // the remote adapter label. These are precisely Level_Append's four names.
    const std::string prefix(folder);
    for(const char* file:{"level","level.ltx","level.geom","level.cform"})
        if(!exists(prefix+file))return Assets::incomplete;
    return Assets::present; // presence, NOT version/hash proof or a loaded world
}
}
