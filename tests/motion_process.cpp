#include "oxrmp/endpoint.hpp"
#include "oxrmp/replica.hpp"
#include <algorithm>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <set>
#include <stdexcept>
#include <thread>
#include <tuple>
using namespace oxrmp;
namespace fs=std::filesystem;
using Clock=std::chrono::steady_clock;
#define REQUIRE(x) do{if(!(x))throw std::runtime_error(std::string("line ")+std::to_string(__LINE__)+": " #x);}while(false)
// Failure evidence only. Keep the existing completion predicate and motion
// lifetime unchanged. Cached authoritative rows can outlive visible tracks;
// record their progress independently before the tracks expire.
struct FinalRows {
    unsigned rows=0,revision51=0,position_mismatch=0,yaw_mismatch=0,exact=0;
};
static FinalRows inspect_final(const std::vector<AgentState>& rows){
    FinalRows out;out.rows=static_cast<unsigned>(rows.size());
    for(const auto& row:rows){
        const bool revision=row.revision==51;
        const bool position=row.id>=10&&row.id<34&&row.position==std::array<std::int32_t,3>{51*13+int(row.id-10)*5,0,0};
        const bool yaw=row.yaw==51*99;
        out.revision51+=revision;out.position_mismatch+=!position;out.yaw_mismatch+=!yaw;
        out.exact+=revision&&position&&yaw;
    }
    return out;
}
struct FinalProgress {
    FinalRows last{},best{};unsigned max_rows=0,max_revision51=0;long long best_ms=-1,first_24_ms=-1,last_24_ms=-1,first_exact_ms=-1;
    void record(const std::vector<AgentState>& rows,long long ms){
        last=inspect_final(rows);
        max_rows=std::max(max_rows,last.rows);max_revision51=std::max(max_revision51,last.revision51);
        if(best_ms<0||std::tie(last.exact,last.revision51,last.rows)>std::tie(best.exact,best.revision51,best.rows)){best=last;best_ms=ms;}
        if(last.rows==24){if(first_24_ms<0)first_24_ms=ms;last_24_ms=ms;}
        if(last.rows==24&&last.exact==24&&first_exact_ms<0)first_exact_ms=ms;
    }
    void print(const char* label)const{
        auto counts=[](const FinalRows& r){std::cerr<<r.rows<<'/'<<r.revision51<<'/'<<r.position_mismatch<<'/'<<r.yaw_mismatch<<'/'<<r.exact;};
        std::cerr<<' '<<label<<"_max_rows/rev51="<<max_rows<<'/'<<max_revision51
            <<" best(rows/rev51/pos_mismatch/yaw_mismatch/exact)=";counts(best);
        std::cerr<<" at="<<best_ms<<"ms last=";counts(last);
        std::cerr<<" first24/last24/firstExact_ms="<<first_24_ms<<'/'<<last_24_ms<<'/'<<first_exact_ms;
    }
};
int main(int argc,char** argv) try {
    if(argc!=5&&argc!=6)return 1;
    const unsigned nominal=argc==6?unsigned(std::stoul(argv[5])):0;const bool wan=nominal!=0;
    const int count=std::stoi(argv[4]);if(count!=4 && count!=8)return 1;
    const int role=std::stoi(argv[1]);const bool host=role==0;auto port=std::uint16_t(std::stoul(argv[2]));
    const fs::path d=argv[3];auto mark=[&](std::string name){std::ofstream f(d/name);REQUIRE(bool(f));};
    auto has=[&](std::string name){return fs::exists(d/name);};
    auto everyone=[&](const std::string& kind,int first){for(int i=first;i<count;++i)if(!has(kind+std::to_string(i)))return false;return true;};
    Endpoint ep;Profile p{Game::call_of_pripyat,"openxray16:zaton","motion-test",wire_version};
    const auto level=campaign_level_id(p.adapter);
    REQUIRE(host?ep.listen(port,p):ep.connect(port,p));if(host) REQUIRE(ep.ready());
    Replicas reps;std::uint32_t seq=0;auto last=Clock::time_point{},until=Clock::now()+std::chrono::seconds(20);
    int steps=0,seen_live=0;unsigned actions=0;bool started=false,done=false,final_visual=false;
    bool spoke=false,requested=false,renamed=false;unsigned reports=0,authority=0,phases=0,sky_rev=0;
    auto last_sky=Clock::time_point{};std::vector<std::uint32_t> rtts,variations;
    unsigned welcomed=0,joined=0,left=0,ready_events=0,rejected=0;
    auto final_seen_at=Clock::time_point{};FinalProgress cached_final,visible_final;
    while(Clock::now()<until && !has("dump-failure-state")){const auto now=Clock::now();const auto time=std::chrono::duration<double>(now.time_since_epoch()).count();
        for(const auto& m:ep.poll()){if(m.kind==Kind::welcome){++welcomed;REQUIRE(ep.ready());}
            if(m.kind==Kind::joined)++joined;
            if(m.kind==Kind::ready)++ready_events;
            if(m.kind==Kind::left)++left;
            if(m.kind==Kind::reject)++rejected;
            if(m.id!=ep.id())reps.apply(m,time);
            if(wan&&m.kind==Kind::dialogue_observation){REQUIRE(role!=1&&m.observation.label=="Hello from the guest"&&m.observation.level==level&&++reports==1);}
            if(wan&&m.kind==Kind::dialogue_request){REQUIRE(host&&ep.claim_dialogue(m.id,m.choice.sequence)&&ep.resolve_dialogue(m.id,m.choice.sequence,DialogueResult::accepted));}
            if(wan&&m.kind==Kind::dialogue_event){REQUIRE(m.event.speaker!=1&&m.event.label=="Enter"&&++authority==1);}

            if(!host&&m.kind==Kind::action&&m.id==1&&m.action.motion==Motion::jump)++actions;
        }
        if(ep.is_ready()&&now-last>=std::chrono::milliseconds(52)){
            Pose pos;pos.look={0,0,1000};pos.sequence=++seq;pos.position={std::min(steps,50)*13,0,role*125};
            if(wan){
                if(!renamed)REQUIRE(ep.set_identity({std::string("\xd0\x98\xd0\xb3\xd1\x80\xd0\xbe\xd0\xba")+std::to_string(role),10u+unsigned(role)}));
                if(role==1&&steps>=34&&!renamed)renamed=ep.set_identity({"\xd0\xa1\xd0\xbc\xd0\xb5\xd0\xbd\xd0\xb0",11});
                if(steps<=18){pos.equipment[0]=91;pos.equipment[3]=71;pos.detail={OutfitState::equipped,2,true,32,true,true,64};}
                else if(steps<37){pos.equipment[0]=91;pos.equipment[3]=71;pos.detail={OutfitState::equipped,0,true,32,true,false,64};}
                else pos.detail.outfit=OutfitState::unequipped;
                if(started){const auto link=ep.link_stats();if(link.available){rtts.push_back(link.rtt_ms);variations.push_back(link.jitter_ms);}}
            }
            REQUIRE(ep.publish(pos));last=Clock::now();
            if(started){
                const bool changed=steps<=50;
                if(changed)++steps;
                if(host){
                    // The native collector keeps observing live stationary
                    // actors. An identical scan must neither advance their
                    // revision nor resend cached motion from a dead source.
                    for(int i=0;i<24;++i){AgentState a;a.id=i+10;a.section=7;a.story=i;a.level=level;a.health=1000;
                        a.kind=i%2?AgentKind::mutant:AgentKind::stalker;a.position={steps*13+i*5,0,0};a.yaw=std::int16_t(steps*99);
                        a.name=i%2?"Fang":(i==0&&steps>=35?"Guide Two":"Guide");REQUIRE(ep.observe_agent(a)==changed);}
                    if(changed){
                        if(wan&&steps==9)REQUIRE(ep.set_dialogue_offer({0,level,10,40,{{1,"Enter"}},"Guide"}));
                        if(steps==12)REQUIRE(ep.publish_action({1,Motion::jump}));
                        if(steps==30){QuestState q;q.id=7;q.task=8;REQUIRE(ep.observe_quest(q));}
                        if(steps==40)mark("withhold-final-motion");
                        if(steps==51)mark("end_motion");
                    }
                }
            }
        }
        if(wan&&ep.is_ready()&&started){
            if(now-last_sky>std::chrono::milliseconds(400)){
                EnvironmentState sky;sky.level=level;sky.revision=++sky_rev;sky.cycle="clear";sky.frame_key={5,6};sky.frame_ms={0,1800};
                if(steps>=30){sky.effect="storm";sky.remaining_ms=12000;}
                REQUIRE(ep.observe_environment(sky)==host);last_sky=Clock::now();
            }
            if(role==1&&steps>=20&&!spoke){REQUIRE(ep.report_dialogue("Guide","Hello from the guest"));spoke=true;}
            if(role==1&&!requested){auto o=ep.dialogue_offer();if(o.npc==10){REQUIRE(ep.request_dialogue({1,o.generation,level,o.npc,o.dialogue,1}));requested=true;}}
            if(!host)if(auto v=reps.sample(1,time)){
                const auto& g=v->detail;
                if(g.outfit==OutfitState::equipped&&g.addons_known&&g.detector_active&&g.detector==32){
                    if(g.addons==2&&g.torch_on&&g.torch==64)phases|=1;
                    if(!g.addons&&!g.torch_on&&g.torch==64)phases|=2;
                }
                if(g.outfit==OutfitState::unequipped&&!v->equipment[0]&&!g.torch_on&&!g.detector_active)phases|=4;
            }
        }
        bool extra=!wan;
        if(wan&&started&&authority==1&&reports==(role==1?0u:1u)&&(!host?phases==7:true)){
            std::set<std::string> names;const auto roster=ep.identities();
            for(auto& row:roster){
                const auto& id=row.second;if(id.faction>=10&&id.faction<10u+unsigned(count))names.insert(id.nickname);
            }
            const auto sky=ep.environment();extra=sky&&sky->effect=="storm"&&names.size()==std::size_t(count)&&names.count("\xd0\xa1\xd0\xbc\xd0\xb5\xd0\xbd\xd0\xb0")==1;
            for(int i=0;i<count&&extra;++i)if(i!=1)extra=names.count(std::string("\xd0\x98\xd0\xb3\xd1\x80\xd0\xbe\xd0\xba")+std::to_string(i))==1;
        }
        if(ep.is_ready()&&reps.visible(time).size()==static_cast<std::size_t>(count-1)&&!has("ready"+std::to_string(role)))mark("ready"+std::to_string(role));
        if(!started && everyone("ready",0))started=true;
        if(!host && started){
            auto view=ep.agent_presentations();if(view.size()==24 && view[0].position[0]>25 && view[0].position[0]<610)++seen_live;
            // The first guest loses final lossy NPC motion. Before removing
            // that outage, verify reliable-only correction or that *all*
            // expired tracks are hidden despite the exact authoritative cache.
            if(has("end_motion")){
                if(final_seen_at==Clock::time_point{})final_seen_at=now;
                const auto ms=std::chrono::duration_cast<std::chrono::milliseconds>(now-final_seen_at).count();
                // Log only on failure, but retain which rows were exact at any
                // point after the end marker instead of just after the timeout.
                auto a=ep.agent_snapshots();cached_final.record(a,ms);visible_final.record(view,ms);
                if(view.size()==24) {
                    bool exact=true;
                    for(const auto& row:view)
                        exact=exact && row.revision==51 && row.position[0]==51*13+int(row.id-10)*5 && row.yaw==51*99;
                    final_visual=final_visual||exact;
                }
                if(role==1&&!has("restore-live-motion")&&cached_final.last.exact==24&&
                   (final_visual||view.empty()))mark("restore-live-motion");
                if(seen_live>=10&&actions==1 && ep.quest_snapshots().size()==1 && (role!=1||final_visual)) {
                    bool ok=a.size()==24;
                    for(auto& row:a)ok=ok&&row.revision==51&&row.position[0]==51*13+int(row.id-10)*5&&row.name==((row.id-10)%2?"Fang":(row.id==10?"Guide Two":"Guide"));
                    if(ok&&extra&&!done){mark("done"+std::to_string(role));done=true;}
                }
            }
        }
        if(everyone("done",1)&&extra){
            if(wan){REQUIRE(rtts.size()>10);std::sort(rtts.begin(),rtts.end());std::sort(variations.begin(),variations.end());
                const auto r=rtts[rtts.size()/2];REQUIRE(r>=nominal/2&&r<nominal*3);
                std::cout<<"nominal RTT "<<nominal<<"ms, ENet median "<<r<<"ms / variation "<<variations[variations.size()/2]<<"ms; ";
            }
            std::cout<<"MOTION_PROCESS_OK "<<role<<" presentation_frames="<<seen_live<<"\n";return 0;}
        std::this_thread::sleep_for(std::chrono::milliseconds(3));
    }
    std::cerr<<"role="<<role<<" active="<<ep.active()<<" id="<<ep.id()<<" ready="<<ep.is_ready()
             <<" welcome/join/ready/left/reject="<<welcomed<<"/"<<joined<<"/"<<ready_events<<"/"<<left<<"/"<<rejected
             <<" final_visual="<<final_visual<<" visible="<<reps.visible(std::chrono::duration<double>(Clock::now().time_since_epoch()).count()).size()<<" steps="<<steps<<" live="<<seen_live<<" actions="<<actions<<" reports="<<reports<<" event="<<authority<<" equipment="<<phases<<" roster="<<ep.identities().size()<<" rows="<<ep.agent_snapshots().size()<<"\n";
    if(!host&&final_seen_at!=Clock::time_point{}){
        std::cerr<<"role="<<role<<" after_end_marker_ms="<<std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now()-final_seen_at).count();
        cached_final.print("cached");visible_final.print("visible");std::cerr<<"\n";
    }
    return 2;
} catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 3;}
