#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string_view>
namespace oxrmp::original_surge_shelter {
constexpr std::size_t max_rows=64,max_text=max_rows*8;
struct Entry{std::uint16_t id{};bool unconditional{},shared{},allowed{},world_info_candidate{};unsigned plateau{};
    bool sheltered()const noexcept{return unconditional||(shared&&allowed);}
    // Independently observed geometry, never actor0's observed bit.
    bool sheltered(std::optional<bool> local)const noexcept{return plateau&&local?*local:sheltered();}
    bool unknown(std::optional<bool> local)const noexcept{return plateau&&local?false:unknown();}
    bool unknown()const noexcept{return !unconditional&&!shared;}
};
struct Roster{
    std::array<Entry,max_rows> rows{};std::size_t count{};
    bool contains(std::uint16_t id)const noexcept{for(std::size_t i=0;i<count;++i)if(rows[i].id==id)return true;return false;}
};
// Only the independently authored fixed bounded numeric shape: sorted
// unique native IDs and a bit for an absent original cover condlist. Only
// the separately exact original CoP callback may carry a shared condition
// result (2=denied, 3=allowed) or an exact shape-only shared-info
// candidate (4, still unknown until independently verified by the native
// host), or exact plateau shape (5, optionally observed actor0 result
// 6=false/7=true). Generic/AtmosFear input rejects all optional values.
inline std::optional<Roster> parse(std::string_view text,bool cop_shared=false)noexcept{
    if(text.empty()||text.size()>max_text)return {};
    Roster out;std::size_t pos=0;unsigned prior=0;
    while(pos<text.size()){
        if(out.count==max_rows||text[pos]<'1'||text[pos]>'9')return {};
        unsigned id=0,digits=0;
        do{if(++digits>5)return {};id=id*10+unsigned(text[pos++]-'0');}
        while(pos<text.size()&&text[pos]>='0'&&text[pos]<='9');
        if(id<=prior||id>=65535||pos>=text.size()||text[pos++]!=':'||pos>=text.size()||(text[pos]!='0'&&text[pos]!='1'&&(!cop_shared||(text[pos]<'2'||text[pos]>'7'))))return {};
        const char mode=text[pos++];out.rows[out.count++]={static_cast<std::uint16_t>(id),mode=='1',mode=='2'||mode=='3',mode=='3',mode=='4',mode>='5'?unsigned(mode-'0'):0u};prior=id;
        if(pos==text.size())break;
        if(text[pos++]!=','||pos==text.size())return {};
    }
    return out.count?std::optional<Roster>(out):std::nullopt;
}
// Do not infer guest eligibility from the host's actor-specific condition
// check. A conditional-only contact is unknown, never exposed or safe.
enum class Guest:int{unavailable=-1,outside=0,unconditional=1,conditional_unknown=2};
inline Guest classify(bool inside_unconditional,bool inside_conditional)noexcept{
    return inside_unconditional?Guest::unconditional:(inside_conditional?Guest::conditional_unknown:Guest::outside);
}
// Exactly one complete read-only observation per admitted native guest.
// Any provably exposed member keeps the original task pointing to cover,
// even if a different member's conditional shelter cannot be evaluated.
// Unknown geometry/incomplete ownership is not a partial roster result.
inline constexpr std::size_t party_limit=3;
using PartyCoverage=std::array<Guest,party_limit>;
inline Guest party_status(const PartyCoverage& rows,std::size_t count)noexcept{
    if(!count||count>rows.size())return Guest::unavailable;
    bool outside=false,conditional=false;
    for(std::size_t i=0;i<rows.size();++i){
        if(i>=count){if(rows[i]!=Guest::unavailable)return Guest::unavailable;continue;}
        switch(rows[i]){
        case Guest::outside:outside=true;break;
        case Guest::unconditional:break;
        case Guest::conditional_unknown:conditional=true;break;
        default:return Guest::unavailable;
        }
    }
    return outside?Guest::outside:(conditional?Guest::conditional_unknown:Guest::unconditional);
}
}
