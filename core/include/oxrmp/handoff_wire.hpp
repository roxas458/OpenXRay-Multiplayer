#pragma once
#include "oxrmp/handoff.hpp"
#include <cstddef>
#include <optional>
#include <random>
namespace oxrmp::handoff_wire {
// Private, reliable, targeted consent only. No path, script, native object ID,
// token-to-spawn mapping, transfer authorization or materialization message.
enum class Stage : std::uint8_t { propose=1,accept,decline,verify,cancel,invite,recheck,consented,declined,expired,blocked };
struct Packet {
 Stage stage{}; std::uint32_t seq{}; std::uint64_t tx{},source{},target{},token{};
 handoff::Section type{};std::uint32_t condition{};std::uint8_t remaining{},maximum{};
};
inline constexpr std::size_t size=44;
inline bool equivalent(const Packet& a,const Packet& b){
 return a.seq==b.seq&&a.tx==b.tx&&a.source==b.source&&a.target==b.target&&a.token==b.token&&a.type==b.type
     &&a.condition==b.condition&&a.remaining==b.remaining&&a.maximum==b.maximum;
}
inline bool valid(bool event,std::uint64_t origin,const Packet& p){
 if(!origin||!p.seq||!p.source||!p.target||p.source==p.target||!p.token||p.type<handoff::Section::bandage||p.type>handoff::Section::antirad||
    p.condition>0x3f800000u||!p.remaining||p.maximum<p.remaining)return false;
 if(event){
    if(origin!=p.source&&origin!=p.target)return false;
    switch(p.stage){
    case Stage::invite:return p.tx&&origin==p.target;
    case Stage::recheck:return p.tx&&origin==p.source;
    case Stage::consented:case Stage::declined:case Stage::expired:return p.tx!=0;
    case Stage::blocked:return p.tx!=0||origin==p.source;
    default:return false;
    }
 }
 switch(p.stage){
 case Stage::propose:return !p.tx&&origin==p.source;
 case Stage::verify:case Stage::cancel:return p.tx&&origin==p.source;
 case Stage::accept:case Stage::decline:return p.tx&&origin==p.target;
 default:return false;
 }
}
template<class Put>void write(const Packet& p,Put put){
 put(static_cast<unsigned>(p.stage),1);put(p.seq,4);put(p.tx,8);put(p.source,8);put(p.target,8);put(p.token,8);
 put(static_cast<unsigned>(p.type),1);put(p.condition,4);put(p.remaining,1);put(p.maximum,1);
}
template<class Get>Packet read(Get get){
 Packet p;p.stage=static_cast<Stage>(get(1));p.seq=static_cast<std::uint32_t>(get(4));p.tx=get(8);p.source=get(8);p.target=get(8);p.token=get(8);
 p.type=static_cast<handoff::Section>(get(1));p.condition=static_cast<std::uint32_t>(get(4));p.remaining=static_cast<std::uint8_t>(get(1));p.maximum=static_cast<std::uint8_t>(get(1));return p;
}
// Session-owned host coordinator; only sender, intended recipient see events.
class Drum {
 struct Entry {Packet p{};std::uint64_t at{};};
 struct Seen {std::uint64_t id{},at{};std::uint32_t seq{};};
 std::array<Entry,8> entries_{};std::array<Seen,8> seen_{};std::uint64_t next_{};
public:
 // Runtime host tickets from unrelated sessions must not alias on a later save.
 // Randomization is namespace separation, not a credential. Never authorize
 // materialization from a tx ID, even in the improbable event of a collision.
 static std::uint64_t namespace_seed()noexcept{try{std::random_device r;std::uint64_t x=r();x=(x<<32)^r();return x?x:UINT64_MAX;}catch(...){return UINT64_MAX;}}
 explicit Drum(std::uint64_t seed=0):next_(seed){}
 std::size_t count()const{std::size_t n=0;for(auto& x:entries_)if(x.p.tx)++n;return n;}
 std::optional<Packet> propose(Packet p,std::uint64_t now,bool in_range){
  if(!valid(false,p.source,p)||p.stage!=Stage::propose||!in_range||next_==UINT64_MAX)return {};
  Seen* sender=nullptr;for(auto& v:seen_)if(v.id==p.source){sender=&v;break;}else if(!sender&&!v.id)sender=&v;
  if(!sender || (sender->id && (p.seq<=sender->seq || now<sender->at || now-sender->at<750)))return {};
  Entry* slot=nullptr;for(auto& e:entries_){
    if(!e.p.tx){if(!slot)slot=&e;continue;}
    // One open transaction per participant; no ambiguous accept-shortcut target.
    if(e.p.source==p.source||e.p.source==p.target||e.p.target==p.source||e.p.target==p.target)return {};
  }
  if(!slot)return {};
  *sender={p.source,now,p.seq};p.tx=++next_;p.stage=Stage::invite;*slot={p,now};return p;
 }
 std::optional<Packet> react(const Packet& r,std::uint64_t authenticated,std::uint64_t now,bool in_range){
  if(!valid(false,authenticated,r))return {};
  for(auto& e:entries_){
   if(!e.p.tx||!equivalent(e.p,r))continue;
   if(now<e.at || now-e.at>=12000){auto p=e.p;e={};p.stage=Stage::expired;return p;}
   bool pending=e.p.stage==Stage::invite;
   if(r.stage==Stage::cancel || (pending&&r.stage==Stage::decline)){auto p=e.p;e={};p.stage=Stage::declined;return p;}
   if((pending&&r.stage!=Stage::accept)||(!pending&&r.stage!=Stage::verify))return {};
   if(!in_range){auto p=e.p;e={};p.stage=Stage::blocked;return p;}
   if(pending){e.p.stage=Stage::recheck;return e.p;}
   auto p=e.p;e={};p.stage=Stage::consented;return p;
  }
  return {};
 }
 template<class Emit>void tick(std::uint64_t now,std::uint64_t departed,Emit send){
  for(auto& e:entries_)if(e.p.tx&&(now<e.at||now-e.at>=12000||e.p.source==departed||e.p.target==departed)){
   auto p=e.p;e={};p.stage=Stage::expired;send(p);}
  if(departed)for(auto& v:seen_)if(v.id==departed)v={};
 }
};
}
