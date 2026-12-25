#include "oxrmp/endpoint.hpp"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <thread>
#include <stdexcept>
using namespace oxrmp;
namespace fs=std::filesystem;
using Clock=std::chrono::steady_clock;
using namespace std::chrono_literals;
#define CHECK(x) do { if(!(x))throw std::runtime_error(std::string("journal reorder line ")+std::to_string(__LINE__)+": " #x); } while(false)

int main(int argc,char** argv) try {
    CHECK(argc==4);
    const bool host=std::string(argv[1])=="host";const auto port=static_cast<std::uint16_t>(std::stoul(argv[2]));
    const fs::path dir(argv[3]);
    const auto mark=[&](const char* n){std::ofstream f(dir/n);CHECK(bool(f));};
    const auto has=[&](const char* n){return fs::exists(dir/n);};
    Profile p{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest({{19,23},{29,31}},"journal-reorder"),wire_version};
    const auto level=campaign_level_id(p.adapter);
    JournalBook b;for(unsigned i=1;i<=512;++i)b.rows.push_back({{i,1000+i,0},0,QuestPhase::active,i==1,"Task "+std::to_string(i),std::string(350,'x')});
    SyncFrame save{17,1,level,0,0,SyncVerb::save};
    Endpoint ep;CHECK(host?ep.listen(port,p):ep.connect(port,p));
    if(host){CHECK(ep.ready()&&ep.observe_journal(b));}
    bool commanded=false,received=false;unsigned saves=0;
    const auto deadline=Clock::now()+14s;
    while(Clock::now()<deadline) {
        for(const auto& m:ep.poll()){
            CHECK(m.kind!=Kind::reject);
            if(m.kind==Kind::welcome)CHECK(!host&&ep.ready());
            if(m.kind==Kind::sync_command) {
                CHECK(!host&&m.id==1&&sync_same(m.sync,save)&&m.sync.verb==SyncVerb::save&&++saves==1);
                auto receipt=save;receipt.verb=SyncVerb::saved;CHECK(ep.sync_send(1,receipt));received=true;
            }
            if(m.kind==Kind::sync_reply) {
                CHECK(host&&sync_same(m.sync,save)&&m.sync.verb==SyncVerb::saved&&++saves==1);received=true;
            }
        }
        if(host&&!commanded&&has("gap")){
            auto members=ep.sync_members();CHECK(members.size()==1&&ep.sync_send(members.front(),save));commanded=true;
        }
        if(!host) {
            if(!has("gap-released"))CHECK(!ep.journal()&&!received);
            auto view=ep.campaign_quest_baseline(p,ep.ground_generation());
            if(view&&received){
                CHECK(view->rows==b.rows&&view->revision==1&&saves==1);mark("guest-done");
                std::cout<<"JOURNAL_REORDER_GUEST_OK 512 rows, one checkpoint receipt\n";return 0;
            }
        } else if(has("guest-done")&&received){
            CHECK(commanded&&saves==1);std::cout<<"JOURNAL_REORDER_HOST_OK\n";return 0;
        }
        std::this_thread::sleep_for(2ms);
    }
    std::cerr<<"journal timeout host="<<host<<" saved="<<saves<<" complete="<<bool(ep.journal())<<"\n";return 2;
} catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 3;}
