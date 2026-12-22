#include "oxrmp/endpoint.hpp"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <thread>
using namespace oxrmp;
using Clock=std::chrono::steady_clock;
namespace fs=std::filesystem;
int main(int argc,char** argv) try {
    if(argc!=4) return 1;
    const std::string role=argv[1];const bool host=role=="host",first=role=="first",late=role=="late";
    const auto port=static_cast<std::uint16_t>(std::stoul(argv[2]));fs::path d=argv[3];
    auto mark=[&](const std::string& k){std::ofstream f(d/k);if(!f)throw std::runtime_error(k);};
    auto has=[&](const std::string& k){return fs::exists(d/k);};
    auto require=[&](bool ok,const std::string& s){if(!ok)throw std::runtime_error(role+": "+s);};
    const Profile profile{Game::call_of_pripyat,"openxray16:zaton","dialogue-test",wire_version};
    const auto level=campaign_level_id(profile.adapter);
    Endpoint ep; const auto until=Clock::now()+std::chrono::seconds(20);
    while(late && !has("begin-late") && Clock::now()<until) std::this_thread::sleep_for(std::chrono::milliseconds(3));
    require(host?ep.listen(port,profile):ep.connect(port,profile),"start");
    DialogueOffer offer{0,level,30,40,{{10,"Accept the errand"},{20,"Unsupported"}},"Mechanic"};
    if(host) {
        require(ep.ready(),"host ready");
        AgentState a;a.id=30;a.level=level;a.section=7;a.story=9;a.health=1000;
        require(ep.observe_agent(a),"host setup");
    }
    bool in_range=!first,got_held=false,reconnected=false,hostAnnounced=false,invited=false,invite_ack=false;
    unsigned accepted=0,own=0,nativeCalls=0,stage=0;
    std::uint32_t poseSequence=0;
    std::uint64_t initial=0;
    DialogueChoice last{};
    auto lastPose=Clock::time_point{},nextChoice=Clock::time_point{};
    while(Clock::now()<until) {
        for(auto& m:ep.poll()) {
            if(m.kind==Kind::welcome) {require(ep.ready(),"guest ready");if(!initial)initial=ep.id();}
            if(host && m.kind==Kind::pose && m.pose.position[0]==100 && m.pose.equipment[3]==81)mark("in-range");
            if(!host && m.kind==Kind::pose && m.id==1 && m.pose.equipment[3]==42)got_held=true;
            if(m.kind==Kind::dialogue_invite){
                require(host && m.invite.npc==30 && ep.claim_dialogue_invite(m.id,m.invite.sequence) &&
                    !ep.claim_dialogue_invite(m.id,m.invite.sequence),"consume invite");
                require(ep.set_dialogue_offer(offer),"simulate explicit native consent/open");
            }
            if(m.kind==Kind::dialogue_invite_reply){
                require(!host && !first && !late && m.invite_reply.result==DialogueResult::accepted,"invite ack");
                invite_ack=true;
            }
            if(m.kind==Kind::dialogue_request) {
                require(host && m.id!=1 && !ep.claim_dialogue(m.id+999,m.choice.sequence),"peer binding");
                require(ep.claim_dialogue(m.id,m.choice.sequence) && !ep.claim_dialogue(m.id,m.choice.sequence),"single claim");
                if(m.choice.phrase==20) require(ep.resolve_dialogue(m.id,m.choice.sequence,DialogueResult::unsupported),"deny");
                else {
                    require(m.choice.phrase==10 && !nativeCalls++,"one native action");
                    QuestState q;q.id=7;q.task=70;require(ep.observe_quest(q),"host quest");
                    require(!ep.announce_dialogue(m.choice,"duplicate native callback"),"no duplicate feed");
                    require(ep.resolve_dialogue(m.id,m.choice.sequence,DialogueResult::accepted,70),"commit");
                    require(!ep.resolve_dialogue(m.id,m.choice.sequence,DialogueResult::accepted,70),"no duplicate result");
                }
            }
            if(m.kind==Kind::dialogue_reply) {
                require(first && m.id==ep.id(),"private result");
                const auto seq=m.reply.sequence;
                if(seq==1){require(m.reply.result==DialogueResult::too_far,"too far");in_range=true;stage=2;}
                if(seq==2){require(m.reply.result==DialogueResult::unsupported,"unsupported");stage=4;}
                if(seq==3){require(m.reply.result==DialogueResult::stale,"old generation");stage=6;}
                if(seq==4){require(m.reply.result==DialogueResult::accepted,"accepted");stage=8;}
                nextChoice=Clock::now()+std::chrono::milliseconds(300);
            }
            if(m.kind==Kind::dialogue_event) {
                const auto& e=m.event;
                if(e.speaker!=1){require(!late && accepted++==0 && e.choice.npc==30 && e.task==70 &&
                    e.label=="Accept the errand" && e.npc_label=="Mechanic","committed guest event");}
                else {require(own++==0 && e.label=="Unsupported","committed host event");}
            }
        }
        auto now=Clock::now();
        if(host) {AgentState sample;sample.id=30;sample.level=level;sample.section=7;sample.story=9;sample.health=1000;ep.observe_agent(sample);}
        if(ep.is_ready() && now-lastPose>=std::chrono::milliseconds(85)){
            Pose p;p.sequence=++poseSequence;p.position={first?(in_range?100:1900):0,0,0};p.look={0,0,1000};
            p.equipment[3]=host?42:first?81:0;require(ep.publish(p),"pose");lastPose=Clock::now();
        }
        if(!host && !first && !late && !invited && got_held && !ep.agent_snapshots().empty() && poseSequence>=2){
            require(ep.invite_dialogue(level,30),"initiate from guest");invited=true;
        }
        if(!host && !late && (first||invite_ack) && got_held && ep.dialogue_offer().npc==30 && !has(role+".ready"))mark(role+".ready");
        if(first && has("first.ready") && has("second.ready") && now>=nextChoice) {
            auto o=ep.dialogue_offer();DialogueChoice c{0,o.generation,level,30,40,10};
            if(stage==0 && now-lastPose<std::chrono::milliseconds(75)){
                c.sequence=1;require(ep.request_dialogue(c),"request distant");stage=1;
            }else if(stage==2 && has("in-range")){
                c.sequence=2;c.phrase=20;require(ep.request_dialogue(c) && !ep.request_dialogue(c),"request repeat");stage=3;
            }else if(stage==4){
                c.sequence=3;c.generation+=99;require(ep.request_dialogue(c),"stale submission");stage=5;
            }else if(stage==6){
                c.sequence=4;require(ep.request_dialogue(c),"good submission");last=c;stage=7;
            }
        }
        if(!host)require(!ep.set_dialogue_offer(offer) && !ep.announce_dialogue(last,"guest cannot publish") &&
           !ep.resolve_dialogue(1,1,DialogueResult::accepted),"guest authority");
        if(!host && !first && !late && accepted==1 && ep.quest_snapshots().size()==1 && !has("second.committed"))mark("second.committed");
        if(first && stage==8 && accepted==1 && ep.quest_snapshots().size()==1 && !has("first.committed"))mark("first.committed");
        if(host && nativeCalls==1 && accepted==1 && has("second.committed") && has("first.committed") && !has("begin-late")){
            require(ep.set_dialogue_offer(offer),"new offer after consumption");mark("begin-late");
        }
        if(late && got_held && ep.quest_snapshots().size()==1 && ep.dialogue_offer().npc==30 && !has("late.ready"))mark("late.ready");
        if(first && stage==8 && !reconnected && has("late.ready")){
            ep.close();require(!ep.dialogue_offer().generation && ep.quest_snapshots().empty(),"clear on close");
            require(ep.connect(port,profile),"reconnect");reconnected=true;poseSequence=0;lastPose={};
        }
        if(first && reconnected && ep.is_ready() && ep.id()!=initial && ep.dialogue_offer().npc==30 && ep.quest_snapshots().size()==1 && !has("rejoined"))mark("rejoined");
        if(host && !hostAnnounced && has("rejoined")){
            const auto o=ep.dialogue_offer(); DialogueChoice c{0,o.generation,level,30,40,20};
            require(ep.announce_dialogue(c,"Unsupported",0,"Mechanic") && !ep.announce_dialogue(c,"Unsupported"),"host local commit");
            hostAnnounced=true;
        }
        if(own==1 && !has(role+".done"))mark(role+".done");
        if(has("host.done")&&has("first.done")&&has("second.done")&&has("late.done")) {
            std::cout<<"dialogue OK: "<<role<<"\n";return 0;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(3));
    }
    throw std::runtime_error(role+" timeout, stage="+std::to_string(stage));
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 2;}
