#include "../net/src/agent_repair_schedule.hpp"
#include <chrono>
#include <iostream>
#include <vector>
using namespace oxrmp;
using namespace std::chrono;
#define CHECK(x) do { if(!(x)) {std::cerr<<"repair line "<<__LINE__<<": " #x "\n";return 1;} } while(false)
int main() {
    AgentRepairSchedule q;
    auto t=[](int ms){return steady_clock::time_point{}+milliseconds(ms);};
    auto poll=[&](int ms){std::vector<std::uint64_t> ids;q.promote(t(ms),[&](std::uint64_t id){ids.push_back(id);});return ids;};
    CHECK(poll(0).empty());
    // Last periodic baseline is 50. Its successor is not another semantic
    // event; every lossy copy can disappear. Continuous movement by actor 2
    // must not postpone actor 1's final reliable repair until the next second.
    for(int ms=100;ms<=1000;ms+=100){q.changed(1,t(ms));q.changed(2,t(ms));auto out=poll(ms);if(ms<1000)CHECK(out.empty());else CHECK(out.size()==2);}
    q.changed(1,t(1050));q.changed(2,t(1050));
    q.changed(2,t(1150));CHECK(poll(1150).empty());q.changed(2,t(1250));
    CHECK(poll(1250)==std::vector<std::uint64_t>{1});CHECK(poll(1300).empty());
    CHECK(poll(1450)==std::vector<std::uint64_t>{2});CHECK(poll(2000).empty());
    // Recycled IDs cannot erase or emit a replacement's outstanding repair.
    const std::uint64_t replacement=1+max_campaign_agents;
    q.changed(1,t(2050));q.erase(1);q.changed(replacement,t(2100));q.erase(1);
    CHECK(poll(2250).empty());CHECK(poll(2300)==std::vector<std::uint64_t>{replacement});
    q.changed(2,t(2400));q.erase(2);CHECK(poll(3000).empty());
    std::cout<<"one trailing repair per stopped incarnation; periodic recovery for continuous movement\n";
}
