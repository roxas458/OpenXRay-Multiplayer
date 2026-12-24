#include "stock_quest_witness.hpp"
#include "stock_quest_events.hpp"
#include <iostream>
#include <thread>
#include <map>
#include <vector>
using namespace oxrmp;
namespace e=stock_quest::events;
namespace q=stock_quest;
struct Registry{std::map<int,std::vector<int>> rows;const auto& objects()const{return rows;}};
#define CHECK(x) do{if(!(x)){std::cerr<<"canonical task event line "<<__LINE__<<": " #x "\n";return 1;}}while(false)
int main(){
 int registry=0,host_manager=0,other_manager=0,other_registry=0;
 const e::Scope a{81,51,3,&registry,&host_manager};
 auto& h=e::owner();
 h.mark(&host_manager);CHECK(!h.pending()); // no Shared Campaign owner armed
 h.arm(a);h.mark(&other_manager);CHECK(!h.pending());
 h.mark(&host_manager);CHECK(h.pending()); // actual stock postcommit schedules prompt refresh
 h.mark(&host_manager);CHECK(h.pending()); // nested stock events coalesce, no task/reward claims
 h.arm(a);CHECK(!h.pending()); // only consumed by verified canonical refresh
 h.mark(&host_manager);
 auto b=a;b.generation+=2;h.arm(b);CHECK(!h.pending()); // rollback generation fence
 h.mark(&host_manager);auto c=b;c.registry=&other_registry;h.arm(c);CHECK(!h.pending());
 h.mark(&host_manager);h.forget(&other_manager);CHECK(h.pending());h.forget(&host_manager);CHECK(!h.pending());
 h.mark(&host_manager);CHECK(!h.pending()); // stale destructor/pointer cannot create observation authority
 h.arm(a);std::thread other([&]{e::owner().mark(&host_manager);});other.join();CHECK(!h.pending()); // owner thread only
 h.mark(&host_manager);h.clear();CHECK(!h.pending());h.mark(&host_manager);CHECK(!h.pending());
 Registry actual;actual.rows[42]={42};
 auto reader=[](const std::vector<int>& rows){JournalBook b;for(auto id:rows)b.rows.push_back({{static_cast<std::uint64_t>(id),1,0},0,QuestPhase::active,false,"task",""});return b;};
 const auto* private_owner=&actual.rows.at(42);std::vector<int> fallback{999};
 CHECK(!q::capture_observation(actual,private_owner,reader)); // private rows are not story progress
 CHECK(!q::capture_observation(actual,&fallback,reader)); // debug/stale manager cache
 auto empty=q::capture_observation(actual,static_cast<const std::vector<int>*>(nullptr),reader);
 CHECK(empty&&empty->rows.empty()&&actual.rows.size()==1); // no allocation/registration of actor 0 for observation
 actual.rows[0]={111};const auto* canonical=&actual.rows.at(0);
 CHECK(!q::capture_observation(actual,static_cast<const std::vector<int>*>(nullptr),reader)); // manager not bound yet
 auto real=q::capture_observation(actual,canonical,reader);CHECK(real&&real->rows.size()==1&&real->rows[0].key.task==111);
 auto omitted=q::capture_observation(actual,canonical,[](const auto&){JournalBook b;b.omitted=1;return b;});
 CHECK(omitted&&omitted->omitted==1); // truthful bounded observer, never an attribution proof
 std::cout<<"canonical host hints and exact actor-0 manager rows only\n";
 return 0;
}
