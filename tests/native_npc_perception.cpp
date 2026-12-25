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
    std::cout<<"Native NPC perception scope, target privacy and actual source age OK\n";
}
