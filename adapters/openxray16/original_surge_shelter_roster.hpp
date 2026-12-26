#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string_view>
namespace oxrmp::original_surge_shelter {
constexpr std::size_t max_rows=64,max_text=max_rows*8;
struct Entry{std::uint16_t id{};bool unconditional{};};
struct Roster{
    std::array<Entry,max_rows> rows{};std::size_t count{};
    bool contains(std::uint16_t id)const noexcept{for(std::size_t i=0;i<count;++i)if(rows[i].id==id)return true;return false;}
};
// Only the independently authored fixed bounded numeric shape: sorted
// unique native IDs and a bit for an absent original cover condlist.
inline std::optional<Roster> parse(std::string_view text)noexcept{
    if(text.empty()||text.size()>max_text)return {};
    Roster out;std::size_t pos=0;unsigned prior=0;
    while(pos<text.size()){
        if(out.count==max_rows||text[pos]<'1'||text[pos]>'9')return {};
        unsigned id=0,digits=0;
        do{if(++digits>5)return {};id=id*10+unsigned(text[pos++]-'0');}
        while(pos<text.size()&&text[pos]>='0'&&text[pos]<='9');
        if(id<=prior||id>=65535||pos>=text.size()||text[pos++]!=':'||pos>=text.size()||(text[pos]!='0'&&text[pos]!='1'))return {};
        const bool unconditional=text[pos++]=='1';out.rows[out.count++]={static_cast<std::uint16_t>(id),unconditional};prior=id;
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
}
