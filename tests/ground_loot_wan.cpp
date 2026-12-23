#include "oxrmp/endpoint.hpp"
#include "oxrmp/party_profile.hpp"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <thread>

using namespace oxrmp;
namespace fs=std::filesystem;
using namespace std::chrono;
#define CHECK(b) do{if(!(b)){std::cerr<<"ground WAN role "<<role<<" line "<<__LINE__<<": " #b "\n";return 1;}}while(false)
int main(int argc,char** argv){
    if(argc!=6)return 1;
    const unsigned role=unsigned(std::stoul(argv[1])),n=unsigned(std::stoul(argv[4]));
    const auto port=static_cast<std::uint16_t>(std::stoul(argv[2]));
    const fs::path dir=argv[3];const bool host=role==0,late=role==n-1;
    const auto signal=[&](const std::string& k){std::ofstream f(dir/k);f<<"ok";};
    const auto seen=[&](const std::string& k){return fs::exists(dir/k);};
    const auto all=[&](const std::string& k,unsigned count){for(unsigned i=0;i<count;++i){
        if(!seen(k+std::to_string(i)))return false;}
        return true;
    };
    Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest({{1,2},{3,4}},"ground-wan"),wire_version};
    ground_loot::Drop med{1,section_id("medkit"),{50,20,20}},food{1,section_id("bread"),{110,20,20}};
    Endpoint ep;std::uint32_t pose_seq=0;
    auto pump=[&]{
        if(!ep.active())return;
        for(const auto& m:ep.poll())if(m.kind==Kind::welcome)ep.ready();
        if(!ep.is_ready())return;
        Pose pose{++pose_seq,{100,0,0},{0,0,1000}};ep.publish(pose);
        if(!ep.ground_generation())return;
        ground_loot::List rows;
        if(!seen("withdraw")){if(host)rows.push_back(med);else if(role==1)rows.push_back(food);}
        ep.ground_publish(rows);
    };
    auto until=[&](auto predicate,int seconds_limit=7){
        const auto limit=steady_clock::now()+seconds(seconds_limit);
        do{pump();if(predicate())return true;std::this_thread::sleep_for(milliseconds(4));}while(steady_clock::now()<limit);
        return false;
    };
    if(host){CHECK(ep.listen(port,profile)&&ep.ready());signal("listening");}
    else{
        CHECK(until([&]{return seen("listening")&&(!late||seen("allow-late"));}));
        CHECK(ep.connect(port,profile));
    }
    CHECK(until([&]{
        if(!ep.ground_generation())return false;
        const auto view=ep.ground_peers();
        unsigned seen_m=0,seen_f=0;
        for(const auto& r:view){
            if(r.owner==ep.id() || !r.owner)return false;
            if(r.owner==1&&r.item==med)++seen_m;
            else if(r.owner!=1&&r.item==food)++seen_f;
            else return false;
        }
        // Client IDs are allocated by the host, independent of OS scheduling.
        return seen_m==(host?0u:1u)&&seen_f==(role==1?0u:1u);
    }));
    signal("visible-"+std::to_string(role));
    if(host){
        CHECK(until([&]{return all("visible-",n-1);}));
        signal("allow-late");
        CHECK(until([&]{return all("visible-",n);}));
        signal("withdraw");
    }
    CHECK(until([&]{return seen("withdraw")&&ep.ground_peers().empty()&&ep.ground_generation()!=0;}));
    signal("gone-"+std::to_string(role));
    if(host){CHECK(until([&]{return all("gone-",n);}));signal("finish");}
    else {CHECK(until([&]{return seen("finish");}));signal("ack-"+std::to_string(role));}
    if(host)CHECK(until([&]{for(unsigned i=1;i<n;++i)if(!seen("ack-"+std::to_string(i)))return false;return true;}));
    std::cout<<"GROUND_PROCESS_OK "<<role<<" confirmed two reporters, late baseline and withdrawal\n";
}
