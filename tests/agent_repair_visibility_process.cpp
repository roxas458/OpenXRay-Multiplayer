#include "oxrmp/endpoint.hpp"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <thread>
using namespace oxrmp;
namespace fs = std::filesystem;
using Clock = std::chrono::steady_clock;
using namespace std::chrono_literals;
#define CHECK(x) do { if (!(x)) throw std::runtime_error(std::string("repair line ") + std::to_string(__LINE__) + ": " #x); } while (false)

int main(int argc, char** argv) try {
    CHECK(argc == 5);
    const bool host = std::string(argv[1]) == "host", late = std::string(argv[4]) == "late";
    const auto port = static_cast<std::uint16_t>(std::stoul(argv[2]));
    const fs::path dir(argv[3]);
    const auto mark = [&](const char* n){ std::ofstream f(dir/n); CHECK(bool(f)); };
    const auto has = [&](const char* n){ return fs::exists(dir/n); };
    Profile profile{Game::call_of_pripyat, "openxray16:zaton", "repair-visibility", wire_version};
    AgentState row; row.id=10; row.section=7; row.story=42; row.level=campaign_level_id(profile.adapter);
    row.position={20,30,-40}; row.yaw=-17500; row.health=1000; row.name="Guide";
    const std::array<std::int32_t,3> final_pos{185,66,-12};
    const std::int16_t final_yaw=17600;
    auto exact = [&](const std::vector<AgentState>& rows, bool final) {
        if (rows.size()!=1) return false;
        const auto& a=rows.front();
        return a.id==row.id && a.section==row.section && a.story==row.story && a.level==row.level &&
            a.kind==row.kind && a.life==AgentLife::alive && a.health==row.health && a.name==row.name &&
            a.revision==(final?2u:1u) &&
            a.position==(final?final_pos:std::array<std::int32_t,3>{20,30,-40}) &&
            a.yaw==(final?final_yaw:std::int16_t(-17500));
    };
    Endpoint ep; CHECK(host?ep.listen(port,profile):ep.connect(port,profile));
    if(host) CHECK(ep.ready());
    bool joined=false, sample=false, changed=false, saw_first=false, saw_final=false, reopen=false;
    unsigned stationary=0;
    Clock::time_point last{}, first{}, hidden_since{}, fixed_at{};
    auto deadline=Clock::now()+12s;
    while(Clock::now()<deadline) {
        for(const auto& e:ep.poll()) {
            CHECK(e.kind!=Kind::reject);
            if(!host&&e.kind==Kind::welcome) CHECK(ep.ready());
            if(host&&e.kind==Kind::ready&&e.id!=1) joined=true;
        }
        const auto now=Clock::now();
        if(host && joined) {
            if(!changed && has("cut")) {
                row.position=final_pos;row.yaw=final_yaw;
                CHECK(sample && ep.observe_agent(row));changed=true;mark("changed");
            } else if(!changed && now-last>=50ms) {
                CHECK(ep.observe_agent(row)==!sample);sample=true;last=now;
            } else if(changed && late && has("resume") && now-last>=100ms) {
                // A fresh actual capture, but neither a changed position nor
                // a new semantic revision. Late metadata alone cannot do this.
                CHECK(!ep.observe_agent(row));++stationary;last=now;
            }
            if(has("done")) {
                CHECK(changed && (late?stationary>0:stationary==0));
                std::cout<<"REPAIR_HOST_OK stationary_observations="<<stationary<<"\n";return 0;
            }
        }
        if(!host) {
            const auto view=ep.agent_presentations(), cache=ep.agent_snapshots();
            if(!saw_first && exact(view,false)) {saw_first=true;first=now;mark("first");}
            if(saw_first && has("changed")) {
                if(view.empty() && hidden_since==Clock::time_point{}) hidden_since=now;
                if(late && hidden_since!=Clock::time_point{} && !reopen) CHECK(view.empty());
                if(exact(cache,true)) {
                    if(fixed_at==Clock::time_point{}) fixed_at=now;
                    if(late&&!reopen) {
                        CHECK(hidden_since!=Clock::time_point{} && view.empty());
                        if(now-fixed_at>=300ms){mark("resume");reopen=true;}
                    }
                    if(exact(view,true)) {
                        CHECK(!late || reopen);
                        if(!saw_final){saw_final=true;if(late){mark("done");std::cout<<"REPAIR_GUEST_OK late: expired, cached, invisible >=300ms, fresh same-revision capture restored\n";return 0;}}
                    }
                }
                // Cache must survive expiry but must not extend it: reliable
                // correction arrived after the first real motion and before
                // expiry; original track must already be absent at this point.
                if(!late && now-first>=2100ms) {
                    CHECK(saw_final && view.empty() && exact(cache,true));
                    mark("done");std::cout<<"REPAIR_GUEST_OK early: reliable-only correction then original expiry\n";return 0;
                }
            }
        }
        std::this_thread::sleep_for(2ms);
    }
    std::cerr<<"repair timeout host="<<host<<" late="<<late<<" first="<<saw_first<<" final="<<saw_final<<" captures="<<stationary<<"\n";return 2;
} catch(const std::exception& e){ std::cerr<<e.what()<<"\n";return 3; }
