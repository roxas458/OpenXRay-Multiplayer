#include "dropin_menu_flow.hpp"
#include <iostream>
using namespace oxrmp::dropin_menu;
#define CHECK(b) do{if(!(b)){std::cerr<<"menu failure line "<<__LINE__<<": " #b "\n";return 1;}}while(false)
struct Offer {unsigned serial=0;};
struct Fake {
    using Ticket=Offer;int connections=0,stops=0,read_checks=0;bool discovered=true,active=true,identical=true,snapshot=true,done=false,good=true;
    std::optional<Offer> offer;Result begin(unsigned short){++connections;return discovered?Result::connecting:Result::no_candidate;}
    void stop(){++stops;}
    bool poll(){return active;}std::optional<Offer> current(){return offer;}
    bool same(const Offer& a,const Offer& b){return a.serial==b.serial;}
    bool match(const Offer&){return identical;}
    bool complete(){return snapshot;}
    bool verify(const Offer&){++read_checks;return true;}
    std::optional<bool> verified(){return done?std::optional<bool>(good):std::nullopt;}
};
int main(){
    using D=Result;
    Request req{true,true,true,true,"127.0.0.1",29860};
    Fake f;Flow<Fake> ui(f);
    for(unsigned i=0;i<6;++i){
        auto bad=req;
        if(!i)bad.opt_in=false;else if(i==1)bad.cold=false;else if(i==2)bad.party=false;
        else if(i==3)bad.guest=false;else if(i==4)bad.host="192.168.3.2";else bad.port=0;
        ui.start(bad,0);CHECK(!ui.busy()&&f.connections==0);
    }
    f.discovered=false;ui.start(req,0);CHECK(ui.result()==D::no_candidate);
    f.discovered=true;ui.start(req,1);CHECK(ui.result()==D::connecting);
    ui.start(req,2);CHECK(f.connections==2);ui.tick(2);CHECK(ui.busy()&&!f.read_checks);
    f.offer=Offer{3};f.identical=false;ui.tick(3);CHECK(ui.result()==D::changed&&!f.read_checks);
    ui.start(req,4);f.identical=true;f.snapshot=false;ui.tick(4);CHECK(ui.result()==D::receiving);
    f.snapshot=true;ui.tick(5);CHECK(f.read_checks==1&&ui.result()==D::checking_file);
    ++f.offer->serial;ui.tick(6);CHECK(ui.result()==D::changed); // late disk work cannot authorize
    ui.start(req,7);ui.tick(8);f.done=true;f.good=false;ui.tick(9);CHECK(ui.result()==D::bad_package);
    ui.start(req,10);f.good=true;ui.tick(11);ui.tick(12);CHECK(ui.result()==D::verified_locked&&!ui.busy());
    f.offer.reset();ui.start(req,13);ui.tick(13+timeout_ms);CHECK(ui.result()==D::timeout);
    ui.start(req,20);ui.cancel();CHECK(ui.result()==D::idle&&!ui.busy());ui.tick(21);
    // Flow exposes no Ready, install, stock load, slot creation, script or role-changing callback.
    std::cout<<"Probe-only GUI: exact preconditions, live row/byte gates, stale ticket, timeout and cancel\n";
}
