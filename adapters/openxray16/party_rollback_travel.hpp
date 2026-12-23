#pragma once
#include "oxrmp/rescue.hpp"
namespace oxrmp::party_rollback {
// An irreversible stock change_level and a rollback must never own the same
// actor simultaneously. Only an unbound or fully armed host may start travel.
inline bool disarm_travel(rescue::Host& host,rescue::Guest& local,std::uint64_t time){
    if(host.phase()==rescue::Phase::idle)return true;
    if(host.phase()!=rescue::Phase::armed)return false;
    auto stop=local.reply(RescueVerb::missing,0);
    return stop&&host.receive(1,*stop,time)&&host.phase()==rescue::Phase::idle;
}
}
