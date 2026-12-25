#include "oxrmp/endpoint.hpp"
#include "oxrmp/replica.hpp"
#include "oxrmp/checkpoint_state.hpp"
#include <algorithm>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <thread>
using namespace oxrmp;
namespace fs=std::filesystem;
using Clock=std::chrono::steady_clock;
using namespace std::chrono_literals;
#define CHECK(x) do { if(!(x))throw std::runtime_error(std::string("campaign saturation line ")+std::to_string(__LINE__)+": " #x); } while(false)

static JournalBook edition(bool completed) {
    JournalBook b;
    // Large but valid host-authored journal, within the normal bounded sender.
    // Pin one edition; an ongoing campaign changes to a distinct complete
    // edition while a late player is admitted. No native game data required.
    for(unsigned task=1;task<=128;++task)for(unsigned obj=0;obj<4;++obj)
        b.rows.push_back({{task,1000+task,0},static_cast<std::uint16_t>(obj),completed&&task==1?QuestPhase::completed:QuestPhase::active,
            !completed&&task==1,"Task "+std::to_string(task)+"/"+std::to_string(obj),
            std::string(320,completed&&task==1?'y':'x')});
    return b;
}

int main(int argc,char** argv) try {
    CHECK(argc==6&&std::stoi(argv[4])==8&&std::stoi(argv[5])==200);
    const int role=std::stoi(argv[1]);const bool server=role==0,late=role==7;
    const auto port=static_cast<std::uint16_t>(std::stoul(argv[2]));
    const fs::path dir(argv[3]);
    const auto mark=[&](const std::string& n){std::ofstream f(dir/n);CHECK(bool(f));};
    const auto has=[&](const std::string& n){return fs::exists(dir/n);};
    const auto everyone=[&](const std::string& n){for(int i=1;i<=7;++i)if(!has(n+std::to_string(i)))return false;return true;};
    const Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest({{19,23},{29,31}},"saturated-test"),wire_version};
    const auto level=campaign_level_id(profile.adapter);
    auto seed=edition(false),latest=edition(true);
    AgentState row;row.section=7;row.level=level;row.health=900;
    agent_roster::List members;for(unsigned i=1;i<=max_campaign_agents;++i)members.emplace_back(i,AgentLife::alive);
    const auto deadline=Clock::now()+36s;
    Endpoint ep;bool opened=false,updated=false;
    const auto open=[&]{
        CHECK(server?ep.listen(port,profile):ep.connect(port,profile));opened=true;
        if(server) {
            CHECK(ep.ready());CHECK(ep.observe_journal(seed));
        }
    };
    if(!late)open();
    Replicas reps;checkpoint::Host save,travel;checkpoint::Guest guest;
    Clock::time_point last_pose{},last_capture{},save_started{},save_finished{},travel_started{},roster_missing{},closed_at{};
    std::uint32_t seq=0,steps=0,journal_rev=0,save_count=0,staged=0,released=0;
    unsigned full_views=0,roster_samples=0;long long max_missing=0;
    bool caught_up=false;
    while(Clock::now()<deadline&&!has("dump-failure-state")) {
        const auto now=Clock::now(),t0=now;const double t=std::chrono::duration<double>(now.time_since_epoch()).count();
        if(late&&!opened&&has("late-join"))open();
        if(opened)for(const auto& m:ep.poll()) {
            CHECK(m.kind!=Kind::reject);
            if(m.kind==Kind::welcome)CHECK(!server&&ep.ready());
            if(m.id!=ep.id())reps.apply(m,t);
            if(m.kind==Kind::sync_command) {
                CHECK(!server&&m.id==1&&m.sync.level==level);
                switch(guest.receive(m.sync)) {
                    case checkpoint::Guest::Action::save:
                        CHECK(!late&&++save_count==1&&guest.acknowledge(SyncVerb::saved)&&ep.sync_send(1,guest.last));
                        break;
                    case checkpoint::Guest::Action::prepare:
                        CHECK(caught_up&&guest.acknowledge(SyncVerb::ready)&&ep.sync_send(1,guest.last));
                        break;
                    case checkpoint::Guest::Action::commit:
                        CHECK(++staged==1&&guest.acknowledge(SyncVerb::departing)&&ep.sync_send(1,guest.last));
                        break;
                    case checkpoint::Guest::Action::release:
                        CHECK(++released==1&&staged==1);mark("recorded"+std::to_string(role));break;
                    default:CHECK(false);
                }
            }
            if(m.kind==Kind::sync_reply) {
                CHECK(server);
                if(m.sync.tx==1)CHECK(save.receive(m.id,m.sync));
                else {
                    CHECK(m.sync.tx==2&&travel.receive(m.id,m.sync));
                    if(m.sync.verb==SyncVerb::departing){
                        auto receipt=travel.frame;receipt.verb=SyncVerb::recorded;
                        CHECK(ep.sync_send(m.id,receipt));
                    }
                }
            }
        }
        if(opened&&ep.is_ready()&&now-last_pose>=52ms) {
            Pose p;p.sequence=++seq;p.look={0,0,1000};p.position={static_cast<int>(seq%200),0,role*125};
            CHECK(ep.publish(p));last_pose=Clock::now();
        }
        if(server&&now-last_capture>=100ms) {
            ++steps;
            for(unsigned i=1;i<=max_campaign_agents;++i) {
                row.id=i;row.story=i;row.kind=i%2?AgentKind::stalker:AgentKind::mutant;
                row.name="NPC "+std::to_string(i);
                row.position={int(i*30+steps*2),0,int(i*4)};row.yaw=static_cast<std::int16_t>(steps*10);
                CHECK(ep.observe_agent(row));
            }
            CHECK(ep.publish_agent_scan(true,members));
            CHECK(!ep.observe_journal(updated?latest:seed));
            last_capture=Clock::now();
        }
        if(server) {
            auto live=ep.sync_members();
            if(save.phase==checkpoint::Phase::idle&&live.size()==6&&steps>=8) {
                CHECK(save.begin({999,1,level,0,0,SyncVerb::save},live));
                for(auto id:live)CHECK(ep.sync_send(id,save.frame));
                save_started=Clock::now();
            }
            if(save.phase==checkpoint::Phase::saving&&save.count(SyncVerb::saved)==6&&!updated) {
                save_finished=Clock::now();
                CHECK(save_finished-save_started<7s);
                CHECK(ep.observe_journal(latest));updated=true;mark("late-join");
            }
            if(updated&&everyone("current")&&travel.phase==checkpoint::Phase::idle){
                CHECK(live.size()==7&&ep.freeze_travel(live)&&travel.begin({999,2,level,campaign_level_id("openxray16:jupiter"),55,SyncVerb::prepare},live));
                for(auto id:live)CHECK(ep.sync_send(id,travel.frame));
                travel_started=Clock::now();
            }
            if(travel.phase==checkpoint::Phase::preparing&&travel.agreed_roster(live)) {
                CHECK(travel.commit());
                for(auto id:live)CHECK(ep.sync_send(id,travel.frame));
            }
            if(travel.phase==checkpoint::Phase::committing&&travel.count(SyncVerb::departing)==7&&everyone("recorded")&&!has("finish")){
                CHECK(now-travel_started<7s);
                mark("finish");
                std::cout<<"SAVE_ALL_MS="<<std::chrono::duration_cast<std::chrono::milliseconds>(save_finished-save_started).count()
                         <<" TRAVEL_ALL_MS="<<std::chrono::duration_cast<std::chrono::milliseconds>(now-travel_started).count()<<" scans="<<steps<<"\n";
            }
        } else if(opened&&ep.is_ready()) {
            if(auto journal=ep.journal();journal&&journal_rev!=journal->revision) {
                CHECK(journal->epoch==ep.ground_generation());
                CHECK(journal->rows==seed.rows||journal->rows==latest.rows);
                CHECK(!late||journal->rows==latest.rows);
                journal_rev=journal->revision;
            }
            // Measure the exact complete actor scan gate, whose three-second
            // freshness is required by the existing journal/dialogue path.
            if(now-last_capture>=50ms){
                const auto cache=ep.agent_snapshots();
                if(cache.size()==max_campaign_agents) {
                    const bool verified=ep.agent_scan_verified();
                    if(verified) {
                        ++roster_samples;
                        if(roster_missing!=Clock::time_point{}) {
                            max_missing=std::max<long long>(max_missing,std::chrono::duration_cast<std::chrono::milliseconds>(now-roster_missing).count());
                            roster_missing={};
                        }
                    } else {
                        if(roster_missing==Clock::time_point{})roster_missing=now;
                        max_missing=std::max<long long>(max_missing,std::chrono::duration_cast<std::chrono::milliseconds>(now-roster_missing).count());
                    }
                    const auto view=ep.agent_presentations();if(view.size()==max_campaign_agents)++full_views;
                    const auto current=ep.campaign_quest_baseline(profile,ep.ground_generation());
                    if(!caught_up&&current&&current->rows==latest.rows&&verified&&full_views>=3&&reps.visible(t).size()==7) {
                        caught_up=true;mark("current"+std::to_string(role));
                    }
                }
                last_capture=now;
            }
        }
        if(has("finish")) {
            if(server){
                if(closed_at==Clock::time_point{})closed_at=now;
                if(now-closed_at<150ms){std::this_thread::sleep_for(2ms);continue;}
            } else {
                std::cout<<"role "<<role<<" full_views="<<full_views<<" census_verified_ticks="<<roster_samples<<" max_unverified_ms="<<max_missing<<"\n";
                CHECK(caught_up&&staged==1&&released==1&&save_count==(late?0u:1u)&&full_views>=3&&roster_samples>=3);
                CHECK(max_missing<3000);
            }
            std::cout<<"CAMPAIGN_SATURATED_PROCESS_OK "<<role<<"\n";return 0;
        }
        if(Clock::now()-t0<2ms)std::this_thread::sleep_for(2ms);
    }
    std::cerr<<"saturation role="<<role<<" ready="<<ep.is_ready()<<" stage="<<staged<<" released="<<released<<" journal="<<journal_rev
             <<" cached="<<ep.agent_snapshots().size()<<" full_views="<<full_views<<" census_verified="<<roster_samples
             <<" max_unverified_ms="<<max_missing<<" save="<<save.count(SyncVerb::saved)<<" departure="<<travel.count(SyncVerb::departing)<<"\n";
    return 2;
} catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 3;}
