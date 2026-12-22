#include "oxrmp/endpoint.hpp"
#include <chrono>
#include <iostream>
#include <stdexcept>
#include <thread>
#include <vector>
using namespace oxrmp;
using Clock=std::chrono::steady_clock;
#define REQUIRE(x) do{if(!(x))throw std::runtime_error(std::string("line ")+std::to_string(__LINE__)+": " #x);}while(false)

struct Fixture {
    Endpoint h,a,b;
    Profile profile{Game::call_of_pripyat,"openxray16:zaton","dialogue-race",wire_version};
    const std::uint64_t level=campaign_level_id(profile.adapter);
    AgentState npc{};
    DialogueOffer offer{0,level,30,40,{{51,"Accept"}},"Guide"};
    std::vector<Message> host,one,two;
    std::int32_t bx=0;
    bool refresh=true;
    std::uint32_t seq=0;
    Clock::time_point last_publish{};
    Fixture() {
        npc.id=30;npc.section=7;npc.story=9;npc.health=1000;npc.level=level;
        std::uint16_t port=24340;
        for(;port<24380 && !h.listen(port,profile);++port){}
        REQUIRE(port<24380 && h.ready() && h.observe_agent(npc));
        REQUIRE(a.connect(port,profile) && b.connect(port,profile));
        wait([&]{return a.is_ready() && b.is_ready() && count(host,Kind::pose)>=2;});
    }
    static unsigned count(const std::vector<Message>& q,Kind k) {
        unsigned n=0;for(auto& x:q)if(x.kind==k)++n;return n;
    }
    static bool result(const std::vector<Message>& q,unsigned seq,DialogueResult value,bool invite=false) {
        for(auto& m:q) {
            if(invite && m.kind==Kind::dialogue_invite_reply && m.invite_reply.sequence==seq && m.invite_reply.result==value) return true;
            if(!invite && m.kind==Kind::dialogue_reply && m.reply.sequence==seq && m.reply.result==value) return true;
        }
        return false;
    }
    void pump() {
        const auto now=Clock::now();
        if(refresh)h.observe_agent(npc);
        for(auto& m:h.poll()) host.push_back(m);
        for(auto& m:a.poll()) {if(m.kind==Kind::welcome) REQUIRE(a.ready());one.push_back(m);}
        for(auto& m:b.poll()) {if(m.kind==Kind::welcome) REQUIRE(b.ready());two.push_back(m);}
        if(now-last_publish>=std::chrono::milliseconds(80) && a.is_ready() && b.is_ready()){
            Pose p;p.sequence=++seq;p.look={0,0,1000};REQUIRE(a.publish(p));p.position[0]=bx;REQUIRE(b.publish(p));last_publish=Clock::now();
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
    template<class F> void wait(F stop) {
        auto until=Clock::now()+std::chrono::seconds(4);
        while(!stop() && Clock::now()<until)pump();
        REQUIRE(stop());
    }
    void pass(int ms) {
        const auto until=Clock::now()+std::chrono::milliseconds(ms);
        while(Clock::now()<until)pump();
    }
    DialogueChoice choice(unsigned sequence,unsigned gen) const {return {sequence,gen,level,30,40,51};}
};
int main() try {
    Fixture f;
    REQUIRE(!f.h.invite_dialogue(f.level,30) && !f.a.claim_dialogue_invite(f.b.id(),1));
    REQUIRE(f.a.invite_dialogue(f.level,30)); // no host dialog yet
    f.wait([&]{return f.result(f.one,1,DialogueResult::accepted,true);});
    REQUIRE(f.count(f.host,Kind::dialogue_invite)==1 && !f.h.claim_dialogue_invite(f.b.id(),1));
    REQUIRE(f.b.invite_dialogue(f.level,30));
    f.wait([&]{return f.result(f.two,1,DialogueResult::busy,true);});
    REQUIRE(f.h.claim_dialogue_invite(f.a.id(),1) && !f.h.claim_dialogue_invite(f.a.id(),1));
    REQUIRE(f.a.invite_dialogue(f.level,30));
    f.wait([&]{return f.result(f.one,2,DialogueResult::rate_limited,true);});
    REQUIRE(!f.h.dialogue_offer().npc && f.h.quest_snapshots().empty()); // accepting invite executes nothing
    REQUIRE(f.h.set_dialogue_offer(f.offer));
    f.wait([&]{return f.a.dialogue_offer().npc && f.b.dialogue_offer().npc;});
    const auto visit=f.a.dialogue_offer().generation;
    REQUIRE(f.a.request_dialogue(f.choice(1,visit)));
    f.wait([&]{return f.count(f.host,Kind::dialogue_request)==1;});
    REQUIRE(!f.h.resolve_dialogue(f.a.id(),1,DialogueResult::accepted));
    REQUIRE(f.b.request_dialogue(f.choice(1,visit)));
    f.wait([&]{return f.result(f.two,1,DialogueResult::busy);});
    REQUIRE(f.a.request_dialogue(f.choice(2,visit)));
    f.wait([&]{return f.result(f.one,2,DialogueResult::rate_limited);});
    REQUIRE(f.h.set_dialogue_offer({}) && f.h.set_dialogue_offer(f.offer));
    f.wait([&]{return f.result(f.one,1,DialogueResult::stale) && f.a.dialogue_offer().generation>visit;});
    REQUIRE(!f.h.claim_dialogue(f.a.id(),1)); // old visit, even with identical native options
    f.pass(240);
    REQUIRE(f.a.request_dialogue(f.choice(3,visit)));
    f.wait([&]{return f.result(f.one,3,DialogueResult::stale);});
    REQUIRE(f.b.request_dialogue(f.choice(2,f.b.dialogue_offer().generation)));
    f.wait([&]{return f.count(f.host,Kind::dialogue_request)==2;});
    f.bx=1000;f.pass(140);
    REQUIRE(!f.h.claim_dialogue(f.b.id(),2)); // move after arrival, before execution
    f.wait([&]{return f.result(f.two,2,DialogueResult::too_far);});
    f.pass(240);
    REQUIRE(f.a.request_dialogue(f.choice(4,f.a.dialogue_offer().generation)));
    f.wait([&]{return f.count(f.host,Kind::dialogue_request)==3;});
    f.pass(2120); // recover an unhandled request rather than executing on timeout
    REQUIRE(!f.h.claim_dialogue(f.a.id(),4) && f.result(f.one,4,DialogueResult::stale));
    f.refresh=false;
    f.pass(2110); // a cached campaign entity is not a fresh native NPC witness
    REQUIRE(!f.h.dialogue_offer().npc && !f.h.set_dialogue_offer(f.offer));
    REQUIRE(f.a.invite_dialogue(f.level,30));f.wait([&]{return f.result(f.one,3,DialogueResult::unavailable,true);});
    REQUIRE(f.count(f.host,Kind::dialogue_event)==0 && f.count(f.one,Kind::dialogue_event)==0);
    std::cout<<"dialogue race, invite, cooldown and freshness OK\n";return 0;
} catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
