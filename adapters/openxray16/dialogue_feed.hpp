#pragma once
#include "dialogue_view.hpp"
#include <utility>
namespace oxrmp::dialogue_feed {
struct Line {
    std::string player,npc,phrase;
    bool local=false;
    std::string npc_reply;
};
inline Line make(std::string_view player,std::string_view npc,std::string_view phrase,bool local,std::string_view npc_reply={}){
    return {dialogue_view::wire(player,72),dialogue_view::wire(npc,64),dialogue_view::wire(phrase,192),local,dialogue_view::wire(npc_reply,192)};
}
// The original native callback is the sole source of success. Rejected,
// duplicate clicks or exceptions never announce a selected line.
template<class Invoke,class Report>
bool after_native(const std::string& npc,const std::string& label,Invoke invoke,Report report){
    if(!invoke())return false;
    if(!npc.empty()&&!label.empty())report(npc,label);
    return true;
}
struct Entry {Line line;std::uint64_t time=0;};
class Recent {
    std::deque<Entry> rows_;
public:
    static constexpr std::uint64_t life=9500,fade=1300;
    static unsigned alpha(const Entry& e,std::uint64_t now){
        const auto age=now>=e.time?now-e.time:0;
        return age>=life?0:age<=life-fade?255:static_cast<unsigned>(std::max<std::uint64_t>(1,255*(life-age)/fade));
    }
    void expire(std::uint64_t now){while(!rows_.empty()&&!alpha(rows_.front(),now))rows_.pop_front();}
    void add(Line row,std::uint64_t now){
        expire(now);if(row.player.empty()||row.npc.empty()||row.phrase.empty())return;
        if(rows_.size()==3)rows_.pop_front();
        rows_.push_back({std::move(row),now});
    }
    const auto& rows()const{return rows_;}
};
}
