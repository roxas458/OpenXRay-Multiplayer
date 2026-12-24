#include "agent_motion_pending.hpp"
#include <iostream>
#include <stdexcept>
using namespace oxrmp;
namespace Clock=std::chrono;
#define CHECK(x) do{if(!(x))throw std::runtime_error(std::string("pending motion line ")+std::to_string(__LINE__)+": " #x);}while(false)
int main()try{
    const auto t=std::chrono::steady_clock::time_point{}+Clock::seconds(10);
    const auto later=[&](int ms){return t+Clock::milliseconds(ms);};
    CampaignState state{7};PendingAgentMotion pending;
    AgentMotion motion{10,4,2,100,{40,0,0},900};
    AgentState alive;alive.id=10;alive.level=7;alive.section=4;alive.revision=1;alive.health=1000;
    CHECK(pending.stage(state,motion,t));CHECK(state.agents().empty());
    CHECK(!pending.stage(state,motion,later(10))); // duplicate cannot extend receipt age
    CHECK(state.apply(alive));CHECK(!pending.take(alive,later(20))); // metadata baseline still missing
    alive.revision=2;CHECK(state.apply(alive));auto got=pending.take(alive,later(100));
    CHECK(got&&got->received==t&&got->motion.revision==4&&state.agent(10)->revision==2);
    CHECK(!pending.take(alive,later(110))&&!pending.stage(state,motion,later(120))); // actual full baseline exists
    auto future=motion;future.id+=max_campaign_agents;future.baseline=future.revision=1;future.stamp=200;
    CHECK(pending.stage(state,future,later(200)));CHECK(!pending.stage(state,motion,later(210)));
    CHECK(!pending.take(alive,later(220))); // cannot relabel a new lifetime to old actor
    auto next=alive;next.id=future.id;next.revision=1;CHECK(state.apply(next));pending.erase(alive.id);
    got=pending.take(next,later(250));CHECK(got&&got->motion.id==future.id&&got->received==later(200));
    CHECK(!pending.stage(state,motion,later(300))); // retired slot token fence
    auto newer=future;newer.id+=max_campaign_agents;newer.stamp=300;CHECK(pending.stage(state,newer,later(400)));
    auto dead=next;dead.id=newer.id;dead.life=AgentLife::dead;dead.health=0;CHECK(state.apply(dead));CHECK(!pending.take(dead,later(500)));
    CHECK(!pending.stage(state,newer,later(510))); // dead same incarnation never revives
    auto last=newer;last.id+=max_campaign_agents;last.stamp=400;CHECK(pending.stage(state,last,later(600)));
    auto last_alive=alive;last_alive.id=last.id;last_alive.revision=1;CHECK(state.apply(last_alive));
    CHECK(!pending.take(last_alive,later(2601))); // original two-second age, not baseline arrival
    // Expired pending data still keeps its exact incarnation/stamp watermark;
    // a very late duplicate may not renew the original arrival time.
    CampaignState missing{7};PendingAgentMotion delayed;
    CHECK(delayed.stage(missing,motion,t));CHECK(!delayed.stage(missing,motion,later(2001)));
    auto fresh=motion;fresh.stamp++;CHECK(delayed.stage(missing,fresh,later(2002)));
    auto metadata=alive;metadata.revision=2;CHECK(missing.apply(metadata));
    const auto fresh_sample=delayed.take(metadata,later(2010));CHECK(fresh_sample&&fresh_sample->received==later(2002));
    std::cout<<"bounded pending real agent motion: actual receipt, metadata revision, stale/dead/superseded incarnation\n";
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
