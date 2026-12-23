#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace oxrmp {
// Host-authored UTF-8 is for display only. Choices never carry text, paths,
// Lua identifiers, arbitrary task IDs, or native pointers from a guest.
constexpr std::size_t dialogue_options_max=64, dialogue_label_max=96, dialogue_name_max=64;
struct DialogueOption {
    std::uint64_t phrase=0;
    std::string label;
    bool operator==(const DialogueOption& b) const {return phrase==b.phrase && label==b.label;}
};
struct DialogueOffer {
    std::uint32_t generation=0;
    std::uint64_t level=0,npc=0,dialogue=0;
    std::vector<DialogueOption> options;
    std::string npc_label;
};
struct DialogueChoice {
    std::uint32_t sequence=0,generation=0;
    std::uint64_t level=0,npc=0,dialogue=0,phrase=0;
};
enum class DialogueResult:std::uint8_t {accepted=1,stale,unavailable,too_far,busy,rate_limited,unsupported,denied,duplicate};
struct DialogueInvite {
    std::uint32_t sequence=0;
    std::uint64_t level=0,npc=0;
    std::uint32_t generation=0; // fence invitations that cross a rollback or travel barrier
};
struct DialogueInviteReply {
    std::uint32_t sequence=0;
    DialogueResult result=DialogueResult::denied; // accepted = forwarded, not native execution
};
struct DialogueReply {
    std::uint32_t sequence=0,generation=0;
    DialogueResult result=DialogueResult::denied;
};
enum class TaskChange : std::uint8_t { none, accepted, completed, failed };
struct TaskCard {
    TaskChange change=TaskChange::none;
    std::string title{};
};
struct DialogueEvent {
    std::uint64_t speaker=0;
    DialogueChoice choice{};
    std::uint64_t task=0; // optional known content fingerprint; never an instruction
    std::string label,npc_label;
    TaskCard card{};
};
inline bool valid_dialogue_label(std::string_view s,std::size_t limit=dialogue_label_max) {
    if(s.empty() || s.size()>limit) return false;
    bool visible=false;
    for(std::size_t i=0;i<s.size();) {
        const auto first=static_cast<unsigned char>(s[i++]);
        unsigned extra=0, cp=first,minimum=0;
        if(first>=0xc2 && first<=0xdf) {extra=1;cp=first&31;minimum=0x80;}
        else if(first>=0xe0 && first<=0xef) {extra=2;cp=first&15;minimum=0x800;}
        else if(first>=0xf0 && first<=0xf4) {extra=3;cp=first&7;minimum=0x10000;}
        else if(first>=0x80) return false;
        if(extra>s.size()-i) return false;
        for(unsigned j=0;j<extra;++j) {
            const auto part=static_cast<unsigned char>(s[i++]);
            if((part&0xc0)!=0x80) return false;
            cp=(cp<<6)|(part&63);
        }
        if(cp<minimum || cp>0x10ffff || (cp>=0xd800 && cp<=0xdfff) ||
           cp<0x20 || (cp>=0x7f && cp<=0x9f) || (cp>=0x200b && cp<=0x200f) ||
           (cp>=0x2028 && cp<=0x202e) || (cp>=0x2060 && cp<=0x206f) || cp==0xfeff) return false;
        visible|=cp!=0x20 && cp!=0xa0;
    }
    return visible;
}
inline bool valid_dialogue_offer(const DialogueOffer& s) {
    if(!s.generation || !s.level || s.options.size()>dialogue_options_max) return false;
    if(s.options.empty()) return !s.npc && !s.dialogue && s.npc_label.empty();
    if(!s.npc || !s.dialogue || (!s.npc_label.empty() && !valid_dialogue_label(s.npc_label,dialogue_name_max))) return false;
    for(std::size_t i=0;i<s.options.size();++i) {
        if(!s.options[i].phrase || !valid_dialogue_label(s.options[i].label)) return false;
        for(std::size_t j=0;j<i;++j) if(s.options[j].phrase==s.options[i].phrase) return false;
    }
    return true;
}
inline bool valid_dialogue_choice(const DialogueChoice& x) {
    return x.sequence && x.generation && x.level && x.npc && x.dialogue && x.phrase;
}
inline bool valid_dialogue_reply(const DialogueReply& x) {
    return x.sequence && x.generation && x.result>=DialogueResult::accepted && x.result<=DialogueResult::duplicate;
}
inline bool valid_dialogue_event(const DialogueEvent& x) {
    return x.card.change<=TaskChange::failed &&
        (x.card.change==TaskChange::none ? x.card.title.empty() :
            x.task && valid_dialogue_label(x.card.title)) &&
        x.speaker && valid_dialogue_choice(x.choice) && valid_dialogue_label(x.label) &&
        (x.npc_label.empty() || valid_dialogue_label(x.npc_label,dialogue_name_max));
}
inline const DialogueOption* dialogue_option(const DialogueOffer& o,const DialogueChoice& c) {
    if(!valid_dialogue_choice(c) || c.generation!=o.generation || c.level!=o.level || c.npc!=o.npc || c.dialogue!=o.dialogue) return nullptr;
    for(const auto& e:o.options) if(e.phrase==c.phrase) return &e;
    return nullptr;
}
}
