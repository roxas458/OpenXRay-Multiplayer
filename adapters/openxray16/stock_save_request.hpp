#pragma once
#include <algorithm>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace oxrmp::stock_save_request {
struct Value{std::string slot;bool update{};};
inline constexpr std::size_t max_basename=200; // fits the original stock string256 native load packet
// Preserve the exact stock local basename (including the original localized
// scenario autosave names), never an absolute/relative path, special Windows
// stream/device name, or our own exclusive recovery namespace.
inline bool valid_slot(std::string_view value){
    if(value.empty()||value.size()>max_basename||value.back()=='.'||value.back()==' '||
       value.find_first_of("/\\:*?\"<>|")!=std::string_view::npos)return false;
    std::string ascii;ascii.reserve(value.size());
    for(const unsigned char c:value){
        if(c<32||c==127)return false;
        ascii.push_back(c>='A'&&c<='Z'?static_cast<char>(c-'A'+'a'):static_cast<char>(c));
    }
    if(ascii.compare(0,6,"oxrmp_")==0)return false;
    auto first=ascii.substr(0,ascii.find('.'));
    while(!first.empty()&&(first.back()==' '||first.back()=='.'))first.pop_back();
    if(first=="con"||first=="prn"||first=="aux"||first=="nul"||first=="conin$"||first=="conout$"||
       (first.size()==4&&(first.compare(0,3,"com")==0||first.compare(0,3,"lpt")==0)&&first[3]>='1'&&first[3]<='9'))return false;
    return true;
}
inline std::optional<Value> decode(const void* ptr,std::size_t n){
    if(!ptr||n<3||n>max_basename+2)return {};
    const auto* bytes=static_cast<const unsigned char*>(ptr);
    if(bytes[n-2]||bytes[n-1]>1||std::find(bytes,bytes+n-2,0)!=bytes+n-2)return {};
    const std::string name(reinterpret_cast<const char*>(bytes),n-2);
    return valid_slot(name)?std::optional<Value>(Value{name,bytes[n-1]!=0}):std::nullopt;
}
}
