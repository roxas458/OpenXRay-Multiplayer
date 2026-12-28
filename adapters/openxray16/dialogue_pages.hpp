#pragma once
#include "oxrmp/dialogue.hpp"
#include <algorithm>
#include <optional>

namespace oxrmp::dialogue_pages {
// Local presentation only. Page keys never generate a network request or change the host's UI.
inline constexpr std::size_t per_page=8;
struct Layout {std::size_t rows=0;bool title=false,pager=false;};
// Leave at least one selectable answer. On a two-line screen use the other
// line for the pager rather than consuming the entire panel with headings.
inline Layout layout(std::size_t available,std::size_t count) noexcept {
    if(!available||!count)return {};
    if(count<=per_page&&count<available)return {count,true,false};
    const bool title=available>=3,pager=available>=2;
    return {std::min(per_page,available-std::size_t(title)-std::size_t(pager)),title,pager};
}
// Signed private NPC-first speech has a separate local text window and
// scroll hint, independent of the original numbered replies. Leave space
// for at least one choice. At the smallest size the hint may be omitted,
// but both independent scroll controls still work.
struct OpeningWindow {std::size_t rows=0;bool title=false,pager=false;};
inline OpeningWindow opening_window(std::size_t available,std::size_t count,std::size_t text_rows)noexcept{
    if(available<2||!count||!text_rows)return {};
    const std::size_t reserve=count>1&&available>=3?2:1;
    const auto space=available-reserve;
    const bool title=space>=2&&(text_rows<=space-1||space>=3);
    const auto free=space-std::size_t(title);
    const bool pager=text_rows>std::min<std::size_t>(4,free)&&free>=2;
    return {std::min<std::size_t>({4,text_rows,free-std::size_t(pager)}),title,pager};
}
// The NPC heading, when possible, was already added by the opening block.
inline Layout after_opening(std::size_t available,std::size_t count)noexcept{
    if(!available||!count)return {};
    const bool pager=count>available&&available>=2;
    return {std::min({per_page,count,available-std::size_t(pager)}),false,pager};
}
struct Page {
    std::uint32_t generation=0;
    std::uint64_t level=0,npc=0,dialogue=0;
    std::size_t total=0,number=0,capacity=per_page;
    bool matches(const DialogueOffer& o) const noexcept {
        return generation && generation==o.generation && level==o.level && npc==o.npc &&
            dialogue==o.dialogue && total==o.options.size();
    }
    void bind(const DialogueOffer& o) {
        if(matches(o))return;
        *this={};
        if(o.generation && o.npc && !o.options.empty() && o.options.size()<=dialogue_options_max)
            *this={o.generation,o.level,o.npc,o.dialogue,o.options.size(),0};
    }
    void fit(std::size_t rows)noexcept {
        const auto anchor=first();
        capacity=std::max<std::size_t>(1,std::min(per_page,rows));
        number=anchor/capacity;
    }
    std::size_t pages() const noexcept {return (total+capacity-1)/capacity;}
    std::size_t first() const noexcept {return number*capacity;}
    std::size_t size() const noexcept {return first()<total?std::min(capacity,total-first()):0;}
    bool turn(bool forward) noexcept {
        if(forward){if(number+1>=pages())return false;++number;}
        else{if(!number)return false;--number;}
        return true;
    }
    std::optional<std::size_t> row(const DialogueOffer& live,std::size_t local) const noexcept {
        if(!matches(live)||local>=size())return {};
        return first()+local;
    }
};
}
