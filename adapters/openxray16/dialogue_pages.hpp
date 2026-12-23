#pragma once
#include "oxrmp/dialogue.hpp"
#include <algorithm>
#include <optional>

namespace oxrmp::dialogue_pages {
// Local presentation only. Page keys never generate a network request or change the host's UI.
inline constexpr std::size_t per_page=8;
struct Page {
    std::uint32_t generation=0;
    std::uint64_t level=0,npc=0,dialogue=0;
    std::size_t total=0,number=0;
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
    std::size_t pages() const noexcept {return (total+per_page-1)/per_page;}
    std::size_t first() const noexcept {return number*per_page;}
    std::size_t size() const noexcept {return first()<total?std::min(per_page,total-first()):0;}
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
