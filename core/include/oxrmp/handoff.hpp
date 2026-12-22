#pragma once
#include <array>
#include <cstdint>
#include <string_view>
namespace oxrmp::handoff {
// No remote payload can establish these facts. A future host adapter must prove
// them from a native identity/ownership journal; section names alone NEVER do.
enum class Section : std::uint8_t { unknown,bandage,medkit,antirad };
inline Section section(std::string_view s) {
    return s=="bandage"?Section::bandage:s=="medkit"?Section::medkit:s=="antirad"?Section::antirad:Section::unknown;
}
// CALifeSimulatorBase::spawn_item/create calls set_name_replace with
// section + decimal native ID, zero-padded to at least four digits. A
// designer's named instance is not an ordinary transferable candidate.
inline bool generated_name(std::string_view type,std::string_view name,std::uint16_t local) {
    if(type.empty()||local==UINT16_MAX||name.size()<=type.size()||name.substr(0,type.size())!=type)return false;
    auto suffix=name.substr(type.size());const std::size_t n=local<10000?4u:5u;
    if(suffix.size()!=n)return false;
    unsigned value=local;
    for(std::size_t i=n;i>0;--i){if(suffix[i-1]!=static_cast<char>('0'+value%10))return false;value/=10;}
    return value==0;
}
struct Facts {
    Section type{};
    bool in_own_ruck{},trading_allowed{},metadata_complete{},quest{},script{},story{},special{};
};
inline bool previewable(const Facts& f) {
    return (f.type==Section::bandage || f.type==Section::medkit || f.type==Section::antirad)
        && f.in_own_ruck && f.trading_allowed && f.metadata_complete && !f.quest && !f.script && !f.story && !f.special;
}
struct Item {
    std::uint64_t token{},owner{},revision{};
    Section type{};
    std::uint32_t condition_bits{}; // exact positive IEEE float in [0,1], never coarse mirror permille
    std::uint16_t units{},remaining_uses{},max_uses{};
};
inline bool same(const Item& a,const Item& b) {
    return a.token==b.token && a.owner==b.owner && a.revision==b.revision && a.type==b.type
        && a.condition_bits==b.condition_bits && a.units==b.units
        && a.remaining_uses==b.remaining_uses && a.max_uses==b.max_uses;
}
struct Proof {
    Item item{}; Facts facts{};
    bool authoritative_instance{},script_external_refs_audited{};
};
inline bool proven(const Proof& p) {
    const auto& i=p.item;
    return previewable(p.facts) && p.authoritative_instance && p.script_external_refs_audited
        && i.token && i.owner && i.revision && i.type==p.facts.type && i.condition_bits<=0x3f800000u
        && i.units==1 && i.remaining_uses && i.remaining_uses<=i.max_uses;
}
struct Contact {
    std::uint64_t epoch{},level{},source{},recipient{};
    bool both_ready{},fresh_poses{},within_3m{},same_level{};
};
inline bool can_meet(const Contact& c) {
    return c.epoch && c.level && c.source && c.recipient && c.source!=c.recipient
        && c.both_ready && c.fresh_poses && c.within_3m && c.same_level;
}
// Bounded logical escrow/consent gate; deliberately NO commit/spawn/drop API.
// Source item stays where it is. One active reservation per persistent token.
// Sequence high-water marks survive cancellation/expiry inside the session.
struct Ticket { std::uint64_t epoch{},source{},sequence{},recipient{}; };
inline bool same(const Ticket& a,const Ticket& b){
    return a.epoch==b.epoch&&a.source==b.source&&a.sequence==b.sequence&&a.recipient==b.recipient;
}
class Offers {
    struct Slot {Ticket ticket{};Item item{};std::uint64_t level{},since{};bool accepted{};};
    struct Water {std::uint64_t owner{},seq{};};
    std::array<Slot,8> slots_{};
    std::array<Water,8> waters_{};
    std::uint64_t epoch_;
    Slot* find(const Ticket& t){for(auto& s:slots_)if(s.ticket.source&&same(s.ticket,t))return &s;return nullptr;}
public:
    explicit Offers(std::uint64_t epoch):epoch_(epoch){}
    void expire(std::uint64_t now){for(auto& s:slots_)if(s.ticket.source && (now<s.since || now-s.since>=5000))s={};}
    void leave(std::uint64_t peer){for(auto& s:slots_)if(s.ticket.source==peer || s.ticket.recipient==peer)s={};}
    bool reserve(Ticket t,const Proof& p,const Contact& c,std::uint64_t now){
        expire(now);
        if(!can_meet(c)||!proven(p)||!t.sequence||!epoch_||c.epoch!=epoch_||t.epoch!=epoch_||t.source!=c.source
            ||t.recipient!=c.recipient||t.source!=p.item.owner)return false;
        Slot* free=nullptr;for(auto& s:slots_){if(s.ticket.source&&s.item.token==p.item.token)return false;if(!s.ticket.source&&!free)free=&s;}
        Water* w=nullptr;for(auto& h:waters_){if(h.owner==t.source){w=&h;break;}if(!h.owner&&!w)w=&h;}
        if(!free||!w||t.sequence<=w->seq)return false;
        *w={t.source,t.sequence};*free={t,p.item,c.level,now,false};return true;
    }
    bool respond(Ticket t,std::uint64_t authenticated_recipient,bool agree,const Proof& latest,const Contact& c,std::uint64_t now){
        expire(now);auto* s=find(t);
        if(!s || !authenticated_recipient || authenticated_recipient!=t.recipient || s->accepted)return false;
        if(!agree){*s={};return false;}
        if(!can_meet(c)||c.level!=s->level||c.epoch!=t.epoch||c.source!=t.source||c.recipient!=t.recipient||
           !proven(latest)||!same(s->item,latest.item)){*s={};return false;}
        s->accepted=true;return true; // consented once, item NOT transferred
    }
    bool cancel(Ticket t,std::uint64_t actor){auto* s=find(t);if(!s||!actor||(actor!=t.source&&actor!=t.recipient))return false;*s={};return true;}
    std::size_t active()const{std::size_t n=0;for(auto& s:slots_)if(s.ticket.source)++n;return n;}
};
}
