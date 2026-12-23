#include "oxrmp/party_quest.hpp"
#include "oxrmp/endpoint.hpp"
#include <chrono>
#include <iostream>
#include <thread>
using namespace oxrmp;
namespace q=party_quest;
#define CHECK(b) do{if(!(b)){std::cerr<<"quest ENet line "<<__LINE__<<": " #b "\n";return 1;}}while(false)
int main(){
    const Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest({{1,2},{3,4}},"quest-party"),wire_version};
    const q::Scope scope{{99,100},51,campaign_level_id(profile.adapter),1};
    const q::Rule rule{{5005,5,0},88,54,"Field supplies","Bring one field medkit"};
    q::Host domain(profile,scope,rule);Endpoint server,fox,raven,late;
    std::uint16_t port=38733;while(port<38789&&!server.listen(port,profile))++port;
    CHECK(port<38789&&server.ready()&&fox.connect(port,profile)&&raven.connect(port,profile));
    auto wait=[&](auto check){
        const auto until=std::chrono::steady_clock::now()+std::chrono::seconds(4);
        do{server.poll();for(auto* g:{&fox,&raven,&late})if(g->active()){
               for(auto& m:g->poll())if(m.kind==Kind::welcome)g->ready();
           }
           if(check())return true;
           std::this_thread::sleep_for(std::chrono::milliseconds(2));
        }while(std::chrono::steady_clock::now()<until);return false;
    };
    CHECK(wait([&]{return server.identities().size()==3&&fox.id()!=raven.id()&&fox.id()&&raven.id();}));
    auto a=personal::bind_guest(profile,scope.campaign,{5,1}),b=personal::bind_guest(profile,scope.campaign,{5,2});
    const auto stock=personal::starter();auto empty=stock;empty.items.erase(empty.items.begin()+2);
    CHECK(domain.enroll(*a,{1,stock})&&domain.enroll(*b,{1,empty}));
    // Controlled host contact/identity/stock; journal delivery below is the real endpoint.
    auto run=[&](const personal::Binding& member,Endpoint& g,unsigned n,q::Action action,unsigned meds){
        auto peers=server.sync_members();if(std::find(peers.begin(),peers.end(),g.id())==peers.end())return q::Result::denied;
        const q::Request r{scope,domain.revision(),91,n,action};
        const auto identity=[&](const personal::Binding& bound,std::uint64_t peer,const auto& current){
            return current==scope&&((bound.player()==a->player()&&peer==fox.id())||(bound.player()==b->player()&&peer==raven.id()));};
        return domain.apply(member,g.id(),r,identity,[&](const auto&,const auto&){
            return std::optional<q::Contact>{{scope,member.player(),g.id(),91,std::uint16_t(g.id()+20),81,88,54,meds}};});
    };
    auto base=std::make_shared<JournalBook>();base->revision=base->epoch=1;
    base->rows={{{75,22,0},0,QuestPhase::failed,false,"Older quest","Already failed"}};
    const auto publish=[&]{const auto merged=domain.project(base,scope.level);return merged&&server.observe_journal(*merged);};
    const auto seen=[&](Endpoint& ep,QuestPhase phase){
        auto j=ep.campaign_quest_baseline(profile,1);
        return j&&j->rows.size()==2&&std::any_of(j->rows.begin(),j->rows.end(),[&](const auto& row){return row.key==rule.key&&row.phase==phase;});
    };
    CHECK(run(*a,fox,1,q::Action::take,0)==q::Result::committed&&publish());
    CHECK(wait([&]{return seen(fox,QuestPhase::active)&&seen(raven,QuestPhase::active);}));
    CHECK(run(*b,raven,1,q::Action::turn_in,0)==q::Result::missing_item&&!publish());
    CHECK(domain.replace_inventory(*b,1,stock)&&run(*b,raven,2,q::Action::turn_in,1)==q::Result::committed&&publish());
    CHECK(wait([&]{return seen(fox,QuestPhase::completed)&&seen(raven,QuestPhase::completed);}));
    CHECK(late.connect(port,profile));
    CHECK(wait([&]{return seen(late,QuestPhase::completed);}));
    CHECK(!late.observe_journal(*domain.journal())&&run(*b,raven,3,q::Action::turn_in,1)!=q::Result::committed);
    CHECK(domain.state_for(*a)->state==stock&&q::count(domain.state_for(*b)->state,personal::Kind::antirad)==1);
    std::cout<<"TWO_GUESTS_AND_LATE_ENET_JOURNAL_SINGLE_MODEL_DEBIT_REWARD\n";
}
