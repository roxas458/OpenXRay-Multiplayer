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
#define CHECK(b) do{if(!(b)){std::cerr<<role<<" line "<<__LINE__<<": " #b "\n";return 1;}}while(false)
int main(int argc,char** argv){
    if(argc!=4)return 1;
    const std::string role=argv[1];const auto port=static_cast<uint16_t>(std::stoi(argv[2]));
    const fs::path dir=argv[3];auto signal=[&](const std::string& p){std::ofstream f(dir/p);f<<"ok";};
    auto seen=[&](const std::string& p){return fs::exists(dir/p);};
    Profile p{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest({{1,2},{3,4}},"coop"),wire_version};
    reserve::Counts before,after;before.general={1,2,3};before.task={4,5,6};
    Endpoint ep;auto wait=[&](auto fn){const auto end=steady_clock::now()+seconds(5);
        do{for(auto& m:ep.poll())if(m.kind==Kind::welcome)ep.ready();if(fn())return true;
            std::this_thread::sleep_for(milliseconds(2));}while(steady_clock::now()<end);
        return false;};
    if(role=="host"){
        Profile plain=p;plain.manifest="vanilla";CHECK(ep.listen(port,plain)&&ep.ready());
        CHECK(!ep.observe_reserve(before)&&!ep.party_reserve());ep.close();
        CHECK(ep.listen(port,p)&&ep.ready());CHECK(ep.observe_reserve(before));signal("listening");
        CHECK(wait([&]{return seen("first")&&seen("second")&&seen("late");}));
        CHECK(ep.sync_members().size()==3 && ep.observe_reserve(after));signal("spent");
        CHECK(wait([&]{return seen("donefirst")&&seen("donesecond")&&seen("donelate");}));
    }else{
        CHECK(wait([&]{return seen("listening")&&(role!="late"||seen("first"));}));
        CHECK(ep.connect(port,p));CHECK(wait([&]{auto v=ep.party_reserve();return v && *v==before;}));
        CHECK(!ep.observe_reserve(after));signal(role);
        CHECK(wait([&]{auto v=ep.party_reserve();return seen("spent")&&v&&*v==after;}));
        ep.close();CHECK(!ep.party_reserve());signal("done"+role);
    }
    std::cout<<"reserve OK: "<<role<<"\n";
}
