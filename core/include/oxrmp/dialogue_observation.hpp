#pragma once
#include "oxrmp/dialogue.hpp"
namespace oxrmp {
// Display-only. No quest, callback, task, object handle, or chosen speaker ID
// exists in this payload. The host attributes it to the admitted ENet member.
constexpr std::size_t dialogue_observed_text_max=192;
struct DialogueObservation {std::uint32_t sequence=0;std::uint64_t level=0;std::string npc_label,label;};
inline bool valid_dialogue_observation(const DialogueObservation& o){
    return o.sequence&&o.level&&valid_dialogue_label(o.npc_label,dialogue_name_max)&&
           valid_dialogue_label(o.label,dialogue_observed_text_max);
}
template<class Number,class Label> bool write_dialogue_observation(const DialogueObservation& o,Number n,Label text){
    if(!valid_dialogue_observation(o))return false;
    n(o.sequence,4);n(o.level,8);text(o.npc_label);text(o.label);return true;
}
template<class Number,class Label> bool read_dialogue_observation(DialogueObservation& o,Number n,Label text){
    o.sequence=static_cast<std::uint32_t>(n(4));o.level=n(8);
    return text(o.npc_label,dialogue_name_max)&&text(o.label,dialogue_observed_text_max)&&valid_dialogue_observation(o);
}
}
