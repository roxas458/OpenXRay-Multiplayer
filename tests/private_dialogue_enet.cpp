#include "oxrmp/endpoint.hpp"
#include "oxrmp/party_profile.hpp"
#include <chrono>
#include <iostream>
#include <thread>
using namespace oxrmp;using Clock=std::chrono::steady_clock;
#define CHECK(x) do{if(!(x)){std::cerr<<"private dialogue "<<__LINE__<<": " #x "\n";return 1;}}while(false)
int main(){
    const Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest({{1,2},{3,4}},"private-dialogue"),wire_version};
    Endpoint host,a,b,late;std::uint16_t port=24385;while(port<24420&&!host.listen(port,profile))++port;
    CHECK(port<24420&&host.ready()&&a.connect(port,profile)&&b.connect(port,profile));
    AgentState npc;npc.id=71;npc.section=9;npc.story=5;npc.health=1000;npc.name="Guide";npc.level=campaign_level_id(profile.adapter);
    std::vector<Message> hs,as,bs,ls;unsigned seq=0;Clock::time_point last{};
    auto pump=[&]{
        host.observe_agent(npc);for(auto& m:host.poll())hs.push_back(m);
        for(auto pair:{std::pair{&a,&as},std::pair{&b,&bs},std::pair{&late,&ls}})if(pair.first->active()){
            for(auto& m:pair.first->poll()){if(m.kind==Kind::welcome)pair.first->ready();pair.second->push_back(m);}
        }
        auto now=Clock::now();if(now-last>=std::chrono::milliseconds(80)){
            Pose p;p.sequence=++seq;p.look={0,0,1000};for(auto* g:{&a,&b,&late})if(g->is_ready())g->publish(p);last=now;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    };
    auto wait=[&](auto predicate){const auto end=Clock::now()+std::chrono::seconds(4);while(Clock::now()<end){pump();if(predicate())return true;}return false;};
    auto count=[&](const std::vector<Message>& messages,Kind kind){unsigned n=0;for(auto& x:messages)if(x.kind==kind)++n;return n;};
    CHECK(wait([&]{return a.is_ready()&&b.is_ready()&&a.ground_generation()&&b.ground_generation()&&count(hs,Kind::pose)>=2;}));
    const DialogueOffer root{0,npc.level,npc.id,14,{{21,"Ask about work"}},"Guide"};
    CHECK(host.set_dialogue_offer(root,a.id())&&host.dialogue_offer_owner()==a.id());
    CHECK(wait([&]{return a.dialogue_offer().npc==npc.id&&b.dialogue_offer().generation==a.dialogue_offer().generation;}));
    CHECK(!b.dialogue_offer().npc&&b.dialogue_offer().options.empty());
    const auto visit=a.dialogue_offer().generation;
    // Even by copying the valid local visit tuple a bystander cannot claim it.
    CHECK(b.request_dialogue({1,visit,npc.level,npc.id,14,21}));
    CHECK(wait([&]{return count(bs,Kind::dialogue_reply)==1;}));
    CHECK(!count(hs,Kind::dialogue_request)&&!host.claim_dialogue(b.id(),1));
    CHECK(a.request_dialogue({1,visit,npc.level,npc.id,14,21}));
    CHECK(wait([&]{return count(hs,Kind::dialogue_request)==1;}));
    CHECK(host.claim_dialogue(a.id(),1)&&host.confirm_dialogue_claim(a.id(),{1,visit,npc.level,npc.id,14,21}));
    CHECK(!host.announce_dialogue({1,visit,npc.level,npc.id,14,21},"Ask about work"));
    CHECK(host.resolve_dialogue(a.id(),1,DialogueResult::accepted));
    CHECK(wait([&]{return count(as,Kind::dialogue_event)==1&&count(bs,Kind::dialogue_event)==1&&count(hs,Kind::dialogue_event)==1;}));
    DialogueOffer next=root;next.options={{22,"Yes"},{23,"No"}};
    CHECK(host.set_dialogue_offer(next,a.id()));
    CHECK(late.connect(port,profile));CHECK(wait([&]{return late.is_ready()&&late.dialogue_offer().generation==a.dialogue_offer().generation&&a.dialogue_offer().options.size()==2;}));
    CHECK(!late.dialogue_offer().npc&&!b.dialogue_offer().npc&&!host.set_dialogue_offer(root));
    const auto resume=Clock::now()+std::chrono::milliseconds(260);while(Clock::now()<resume)pump();
    const auto generation=a.dialogue_offer().generation;CHECK(a.request_dialogue({2,generation,npc.level,npc.id,14,23}));
    CHECK(wait([&]{return count(hs,Kind::dialogue_request)==2;}));
    CHECK(host.claim_dialogue(a.id(),2)&&host.resolve_dialogue(a.id(),2,DialogueResult::accepted));
    CHECK(wait([&]{return count(hs,Kind::dialogue_event)==2&&count(as,Kind::dialogue_event)==2&&count(bs,Kind::dialogue_event)==2&&count(ls,Kind::dialogue_event)==1;}));
    for(auto* q:{&hs,&as,&bs,&ls})for(auto& m:*q)if(m.kind==Kind::dialogue_event)CHECK(m.event.speaker==a.id()&&!m.event.task&&m.event.card.change==TaskChange::none);
    CHECK(!host.journal()&&!host.dialogue_offer_owner());
    CHECK(host.set_dialogue_offer(root,a.id()));a.close();
    CHECK(wait([&]{return !host.dialogue_offer_owner()&&!host.dialogue_offer().npc;}));
    std::cout<<"PRIVATE_DIALOGUE_ENET_OK one recipient options; all admitted peers see exact accepted speaker/line, no fake task; late join no choice\n";
}
