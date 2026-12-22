#include "bridge.hpp"
#include "campaign_view.hpp"
#include <array>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <thread>
using namespace oxrmp;
namespace fs=std::filesystem;

// Marker files coordinate independent processes; no assumptions about startup
// order, sleeps for packet delivery, ephemeral player ID or frame cadence.
int main(int argc,char** argv) {
    if(argc!=3) return 1;
    const std::string role=argv[1];
    const bool host=role=="host", rejoining=role=="guest2";
    if(!host && !rejoining && role!="guest1") return 1;
    const int self=host?1:(rejoining?3:2);
    const fs::path dir=argv[2];
    auto marked=[&](const std::string& flag) { return fs::exists(dir/flag); };
    auto mark=[&](const std::string& flag) {
        std::ofstream out(dir/flag); if(!out) throw std::runtime_error("cannot write smoke marker");
    };
    auto all=[&](const std::string& phase) {
        return marked("host."+phase) && marked("guest1."+phase) && marked("guest2."+phase);
    };
    const float p[]={float(self),0.f,3.f}, look[]={0.f,0.f,1.f};
    const std::array<std::uint64_t,4> original={0,section_id("host_prop"),section_id("peer_one_prop"),section_id("peer_two_prop")};
    const auto replacement=section_id("new_peer_two_prop");
    const auto held=static_cast<unsigned>(EquipmentSlot::held);
    using Clock=std::chrono::steady_clock;
    const auto deadline=Clock::now()+std::chrono::seconds(19);
    std::uint64_t initial_epoch=0, previous_guest=0;
    bool initial=false, signalled_hidden=false, resumed=false, dropped=false, cleared=false, done=false;
    auto log=[](const char* s){ std::cout<<s<<'\n'; };
    while(Clock::now()<deadline) {
        if(host && !marked("pause") && all("initial")) mark("pause");
        if(host && !marked("resume") && marked("guest1.hidden") && marked("guest2.hidden")) mark("resume");
        bool paused=host && marked("pause") && !marked("resume");
        if(rejoining && !dropped && all("resumed")) {
            native::stop(); dropped=true; mark("guest2.left");
        }
        // Observe removal on both remaining machines before reusing this game process.
        Equipment equipment{}; equipment[held]=host && marked("resume")?0:(rejoining && dropped?replacement:original[self]);
        const bool bare=host && !equipment[held];LoadoutDetail detail;
        detail.outfit=bare?OutfitState::unequipped:OutfitState::equipped;
        equipment[0]=bare?0:section_id("coat");
        detail.addons_known=!bare;detail.addons=bare?0:std::uint8_t(self%3+1);
        detail.detector=section_id("detector");detail.detector_active=!bare;
        detail.torch=section_id("lamp");detail.torch_on=!bare;
        if(!dropped || (marked("host.clear") && marked("guest1.clear")))
            native::tick(log,"smoke",paused?nullptr:p,paused?nullptr:look,0.f,1.f,Motion::idle,
                         Direction::forward,false,"actors\\test",equipment,1.f,detail);
        if(!initial_epoch && native::session_ready()) initial_epoch=native::connection_epoch();
        if(!done && initial_epoch && !dropped && initial_epoch!=native::connection_epoch()) return 2;
        auto visible=native::visible();
        std::array<std::uint64_t,4> remote{},props{};
        for(const auto& v:visible) {
            const int slot=int(std::lround(v.position[0]));
            if(slot<1 || slot>3 || slot==self || remote[slot] || std::abs(v.position[0]-slot)>0.01f ||
               std::abs(v.position[2]-3.f)>0.01f || (slot==1)!=(v.id==1)) return 3;
            if(!std::isfinite(v.pose_age_s) || v.pose_age_s<0 || v.pose_age_s>2.0) return 9;
            const bool removed=slot==1&&!v.equipment[held];
            if(v.detail.outfit!=(removed?OutfitState::unequipped:OutfitState::equipped) ||
               v.equipment[0]!=(removed?0:section_id("coat")) ||
               v.detail.addons!=(removed?0:slot%3+1) || v.detail.addons_known==removed ||
               v.detail.detector!=section_id("detector") || v.detail.detector_active==removed ||
               v.detail.torch!=section_id("lamp") || v.detail.torch_on==removed)return 10;
            props[slot]=v.equipment[held]; remote[slot]=v.id;
        }
        // Through the same bridge called by xrGame itself: initial publication,
        // guest authority boundary, HUD projection and late rejoin replay.
        bool campaign=false;
        if(native::session_ready()) {
            AgentState a; a.id=77; a.section=section_id("test_mutant"); a.level=native::campaign_level();
            if(a.level!=campaign_level_id("openxray16:smoke")) return 5;
            a.health=750; a.kind=AgentKind::stalker; a.hostile_to_host=true;
            a.name=host?"Fox":"Different local nickname"; a.position={100,0,500};
            QuestState q; q.id=88; q.task=section_id("test_survey"); q.objectives={QuestPhase::completed,QuestPhase::active};
            if(host) {native::observe_agent(a);native::observe_quest(q);}
            else if(native::observe_agent(a) || native::observe_quest(q)) return 6;
            auto agents=native::agent_snapshots(); auto quests=native::quest_snapshots();
            if(agents.size()==1 && quests.size()==1) {
                campaign_view::Labels sections,tasks;sections.learn("test_mutant");tasks.learn("test_survey");
                const auto rows=campaign_view::panel(host,agents,quests,a.level,sections,tasks,{0,0,0},0);
                const auto fresh=native::agent_presentations();
                campaign=fresh.size()==1 && fresh[0].name=="Fox" && fresh[0].position==a.position && rows.size()==5 && rows[2].find("Fox #77  hostile  75%")!=std::string::npos &&
                    rows.back()=="test_survey: active [+o]";
            }
        }
        // Keep servicing other processes after reaching the final barrier.
        // Continue observing the stationary NPC too: its fresh motion heartbeat,
        // not an old reliable baseline, makes it visible to a rejoining guest. A
        // host which already observed all .done flags may now close normally.
        if(done) {
            if(all("done")) {
                std::cout<<"BRIDGE_RUNTIME_OK "<<role<<std::endl; native::stop(); return 0;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(4));
            continue;
        }
        bool all_drawn=true; for(int i=1;i<=3;++i) if(i!=self && props[i]!=original[i]) all_drawn=false;
        if(!initial && all_drawn && visible.size()==2 && native::session_ready() && campaign) {
            previous_guest=remote[3]; initial=true; mark(role+".initial");
        }
        // Beyond the normal 2 s pose expiry, a missing host actor disappears,
        // but the guests must continue relaying poses through this exact session.
        if(!host && initial && !signalled_hidden && marked("pause") && !marked("resume") &&
           !remote[1] && remote[5-self] && native::session_ready()) {
            signalled_hidden=true; mark(role+".hidden");
        }
        if(!resumed && (host || (remote[1] && !props[1])) && marked("resume") && visible.size()==2 && native::session_ready()) {
            resumed=true; mark(role+".resumed");
        }
        if(!rejoining && !cleared && marked("guest2.left") && !remote[3] && visible.size()==1) {
            cleared=true; mark(role+".clear");
        }
        if(!done && (host || !props[1]) && (rejoining || props[3]==replacement) && campaign && visible.size()==2 && native::session_ready() &&
           (rejoining ? dropped && native::connection_epoch()!=initial_epoch : cleared && remote[3]!=previous_guest)) {
            done=true; mark(role+".done");
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(4));
    }
    std::cerr<<role<<" barrier timeout: initial="<<initial<<" hidden="<<signalled_hidden
             <<" resumed="<<resumed<<" dropped="<<dropped<<" cleared="<<cleared<<" done="<<done<<'\n';
    native::stop(); return 4;
}
