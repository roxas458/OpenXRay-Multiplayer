#include "oxrmp/native_npc_perception.hpp"
#include <iostream>
using namespace oxrmp;namespace p=native_npc_perception;namespace ng=native_guest_actor;
#define CHECK(x) do{if(!(x)){std::cerr<<"perception line "<<__LINE__<<": " #x "\n";return 1;}}while(false)
int main(){
    const bootstrap::Token token{44,71,2,7};const ng::View own{{17,91,{{100,200,300},9000,750},0,3,token,{5,17},5},16,12};
    const auto identity=ng::game_identity(own);auto other=identity;++other.birth;
    p::Scope scope{token,16,5,11,identity};const std::uint64_t model=99;
    p::HostRow actual{3,model,p::Target::managed,true,identity};
    CHECK(p::valid(actual)&&p::for_recipient(actual,identity).engagement==p::Engagement::self);
    CHECK(p::for_recipient(actual,other).engagement==p::Engagement::other);
    actual.target=p::Target::none;CHECK(!p::valid(actual));actual.managed.reset();actual.visible=false;
    CHECK(p::valid(actual)&&p::for_recipient(actual,identity).engagement==p::Engagement::none);
    actual.target=p::Target::story;actual.visible=true;
    auto host=p::for_recipient(actual,identity);CHECK(host.engagement==p::Engagement::story&&host.visible);
    int me=1,target=2,unknown=3;std::map<const int*,p::HostRow> exact{{&target,{0,0,p::Target::story,false,{}}}};
    int calls=0;auto seen=[&](const int* current){++calls;return current==&target;};
    CHECK(!p::observe_target(3,model,&me,&unknown,exact,seen)&&!p::observe_target(3,model,&me,&me,exact,seen)&&calls==0);
    const auto idle=p::observe_target(3,model,&me,static_cast<int*>(nullptr),exact,seen);
    CHECK(idle&&idle->target==p::Target::none&&!idle->visible&&calls==0);
    const auto live=p::observe_target(3,model,&me,&target,exact,seen);
    CHECK(live&&live->target==p::Target::story&&live->visible&&calls==1);
    auto frame=p::Frame{p::Op::snapshot,scope,1,300,{host}};
    const auto bytes=p::wire::encode(frame);auto decoded=p::wire::decode(bytes.data(),bytes.size());
    CHECK(decoded&&decoded->rows==frame.rows&&decoded->source_age_ms==300);
    CHECK(!p::wire::decode(bytes.data(),bytes.size()-1));
    auto bad=frame;bad.rows[0].engagement=p::Engagement::none;CHECK(!p::valid(bad));
    bad=frame;bad.rows.push_back(host);CHECK(!p::valid(bad));
    using namespace std::chrono;const auto now=p::Clock::now();p::Mirror mirror;
    CHECK(mirror.apply(own,frame,now)&&mirror.fresh(now+milliseconds(699))&&!mirror.fresh(now+milliseconds(700)));
    CHECK(!mirror.apply(own,frame,now+milliseconds(700))); // duplicate cannot renew host observation
    ++frame.sequence;frame.rows[0].id+=max_campaign_agents;CHECK(mirror.apply(own,frame,now));
    ++frame.sequence;frame.rows[0]=host;CHECK(!mirror.apply(own,frame,now));
    frame.rows.clear();CHECK(mirror.apply(own,frame,now)&&mirror.fresh(now)->rows.empty());
    auto wrong=own;++wrong.birth;CHECK(!mirror.apply(wrong,frame,now));
    // Explicit upgraded native creature cycle, exact old bytes before it.
    const auto cycle=p::capture_cycle(p::creature_clip("stand_run_fwd_0"),.25f,1.2f,1.5f,false);
    CHECK(cycle&&p::valid(*cycle)&&cycle->at_ms==250&&cycle->total_ms==1200&&cycle->speed_milli==1500);
    CHECK(!p::capture_cycle(cycle->clip,2.f,1.f,1.f,false)&&!p::capture_cycle(cycle->clip,0.f,1.f,9.f,false));
    p::HostRow creature{3,model,p::Target::other,true,{},cycle};
    CHECK(p::valid(creature)&&!p::for_recipient(creature,identity).cycle);
    const auto cycle_only=p::cycle_only(creature);CHECK(cycle_only&&cycle_only->target==p::Target::unknown&&!cycle_only->visible);
    const auto cycle_row=p::for_recipient(*cycle_only,identity,true);
    CHECK(cycle_row.cycle==cycle&&cycle_row.engagement==p::Engagement::unknown&&!cycle_row.visible);
    p::Frame upgraded{p::Op::cycle_snapshot,scope,1,200,{cycle_row}};
    auto extended=p::wire::encode(upgraded);CHECK(extended.size()==p::wire::header+p::wire::cycle_width);
    auto back=p::wire::decode(extended.data(),extended.size());CHECK(back&&back->rows==upgraded.rows);
    CHECK(bytes.size()==p::wire::header+p::wire::width); // unchanged deployed wire
    auto invalid=upgraded;invalid.op=p::Op::snapshot;CHECK(!p::valid(invalid));
    invalid=upgraded;invalid.source_age_ms=p::cycle_ttl_ms;CHECK(!p::valid(invalid));
    invalid=upgraded;invalid.rows[0].cycle.reset();CHECK(!p::valid(invalid));
    extended.back()=2;CHECK(!p::wire::decode(extended.data(),extended.size()));
    p::Mirror newer;
    CHECK(newer.apply(own,upgraded,now)&&newer.fresh_cycles(now+milliseconds(299))&&!newer.fresh_cycles(now+milliseconds(300)));
    CHECK(newer.fresh(now+milliseconds(300))); // ordinary target view longer, not old cycle
    CHECK(!newer.apply(own,upgraded,now+milliseconds(400))); // duplicate cannot revive
    p::Frame legacy{p::Op::snapshot,scope,2,0,{host}};CHECK(!newer.apply(own,legacy,now+milliseconds(400)));
    upgraded.sequence=2;upgraded.rows.clear();CHECK(newer.apply(own,upgraded,now+milliseconds(400))&&newer.fresh_cycles(now+milliseconds(400))&&newer.fresh(now+milliseconds(400))->rows.empty());
    std::cout<<"Native NPC perception scope, target privacy and actual source age/creature cycle OK\n";
}
