#include "managed_dialogue_panel.hpp"
#include <iostream>
using namespace oxrmp;namespace nd=native_guest_dialogue;
#define CHECK(x) do{if(!(x)){std::cerr<<"OV7 panel "<<__LINE__<<": " #x "\n";return 1;}}while(false)
int main(){
    managed_dialogue_panel::Panel p;nd::Outcome idle{nd::Status::idle,{},{},{},{},{}};
    p.key(0,true);CHECK(!p.take());p.key(0,false);
    p.update(idle,{},1);p.key(0,true);auto r=p.take();CHECK(r&&r->verb==nd::Verb::begin&&!r->token);
    CHECK(!p.take());p.key(0,true);CHECK(!p.take());p.key(0,false);
    nd::Outcome offer{nd::Status::offered,{10,11,12,"Guide"},77,{"Yes","No"},{},{}};
    p.update(offer,{},2);p.painted(77,1);p.key(2,true);CHECK(!p.take());p.key(2,false);p.painted(77,2);p.key(2,true);r=p.take();CHECK(r&&r->verb==nd::Verb::choose&&r->token==77&&r->row==1);
    p.key(2,false);p.key(1,true);offer.token=78;p.update(offer,{},3);CHECK(!p.take());
    p.key(1,false);p.key(9,true);r=p.take();CHECK(r&&r->verb==nd::Verb::cancel&&r->token==78);
    p.key(9,false);p.update({}, {},4);CHECK(!p.active()&&!p.ready());p.key(0,true);CHECK(!p.take());
    p.key(0,false);
    // Closed and ordinary denied/stale results can start a genuine new
    // dialogue. Uncertain native recovery cannot be treated as ordinary
    // closed; keep its message but never queue another effect.
    for(auto status:{nd::Status::closed,nd::Status::denied,nd::Status::stale,nd::Status::cancelled}){
        auto value=idle;value.status=status;
        if(status==nd::Status::closed){value.contact=offer.contact;value.selected="Yes";}
        p.update(value,{},5);p.key(0,true);r=p.take();CHECK(r&&r->verb==nd::Verb::begin);p.key(0,false);
    }
    auto recovery=idle;recovery.status=nd::Status::recovery;
    p.update(recovery,{},6);p.key(0,true);CHECK(p.ready()&&!p.active()&&!p.take());p.key(0,false);
    p.key(0,true);CHECK(!p.take());p.key(0,false);
    p.update(idle,{},7);p.key(0,true);CHECK(p.take());
    std::cout<<"OV7 panel gate: exact visible token, explicit key edge, no pending fallthrough\n";
}
