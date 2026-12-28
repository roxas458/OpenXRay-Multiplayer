#pragma once
#include "coop_peer_view.hpp"
#include "oxrmp/local_lifetime.hpp"
#include <optional>
#include <utility>

// Rendering only. These slot numbers are not ordinary Ready player IDs and
// must never enter the proximity, transfer, collision or inventory mailbox.
namespace oxrmp::host_checkpoint_map {
constexpr unsigned first_slot=2,last_slot=4;
struct Entry {
    peer_view::Peer dot{};
    lifetime::Mark link,body,role;
};
struct Frame {
    std::array<char,96> level{};
    std::uint32_t frame{};
    std::array<Entry,last_slot-first_slot+1> entries{};
};
inline bool add(Frame& f,unsigned slot,const std::array<std::int32_t,3>& cm,
                lifetime::Mark link,lifetime::Mark body,lifetime::Mark role,peer_view::Clock::time_point sampled){
    if(slot<first_slot||slot>last_slot||!link.alive()||!body.alive()||!role.alive())return false;
    auto& dst=f.entries[slot-first_slot];
    if(dst.dot.id)return false;
    for(const auto& old:f.entries)if(old.dot.id&&
        (old.body.same(body)||old.role.same(role)))return false;
    dst={{slot,{cm[0]*.01f,cm[1]*.01f,cm[2]*.01f},sampled},link,body,role};return true;
}
struct Store{std::mutex guard;Frame f;};
inline Store& store(){static Store s;return s;}
inline void clear(){auto& s=store();std::lock_guard<std::mutex> guard(s.guard);s.f={};}
inline void publish(Frame f,std::string_view level,std::uint32_t frame){
    if(level.empty()||level.size()>=f.level.size()){clear();return;}
    std::copy(level.begin(),level.end(),f.level.begin());f.level[level.size()]='\0';f.frame=frame;
    auto& s=store();std::lock_guard<std::mutex> guard(s.guard);s.f=std::move(f);
}
using Dots=std::array<std::optional<peer_view::Peer>,last_slot-first_slot+1>;
inline Dots view(std::string_view level,std::uint32_t frame){
    Dots dots{};auto& s=store();std::lock_guard<std::mutex> guard(s.guard);
    if(level.empty()||s.f.frame!=frame||std::string_view(s.f.level.data())!=level)return dots;
    for(std::size_t n=0;n<dots.size();++n){
        const auto& row=s.f.entries[n];
        if(row.dot.id&&row.link.alive()&&row.body.alive()&&row.role.alive())dots[n]=row.dot;
    }
    return dots;
}
}
