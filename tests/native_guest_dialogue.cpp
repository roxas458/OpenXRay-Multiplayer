#include "oxrmp/native_guest_dialogue.hpp"
#include <iostream>
using namespace oxrmp;namespace nd=native_guest_dialogue;namespace nr=native_guest_role;
#define CHECK(x) do{if(!(x)){std::cerr<<"OV7 line "<<__LINE__<<": " #x "\n";return 1;}}while(false)
int main(){
    const nr::Frame ack{nr::Op::acknowledge,{{1,2,3,4},5,7,9,10,{11,12,13,{14,15}}},16,{17,18}};
    CHECK(nr::valid(ack));
    nd::Request req{ack,nd::Verb::choose,11,101,2};
    auto data=nd::wire::encode(req);CHECK(!data.empty());const auto r=nd::wire::request(data.data(),data.size());
    CHECK(r&&r->verb==req.verb&&r->ordinal==11&&r->token==101&&r->row==2&&nd::same_ack(r->ack,ack));
    for(std::size_t n=0;n<data.size();++n)CHECK(!nd::wire::request(data.data(),n));
    auto bad=req;bad.row=8;CHECK(nd::wire::encode(bad).empty());bad=req;bad.token=0;CHECK(nd::wire::encode(bad).empty());
    nd::Contact npc{51,61,71,"Guide"};
    nd::Outcome action{nd::Status::spoken,npc,123,{"Yes","No"},"Ask","Can you help?"};
    nd::Reply reply{ack,8,11,action};data=nd::wire::encode(reply);CHECK(!data.empty());
    const auto decoded=nd::wire::reply(data.data(),data.size());CHECK(decoded&&decoded->value==action&&decoded->request==11);
    for(std::size_t n=0;n<data.size();++n)CHECK(!nd::wire::reply(data.data(),n));
    auto invalid=reply;invalid.value.status=nd::Status::committed;CHECK(nd::wire::encode(invalid).empty());
    invalid=reply;invalid.value.options[0]="\x01";CHECK(nd::wire::encode(invalid).empty());
    const nd::Outcome before{nd::Status::offered,npc,101,{"One","Two","Three"},{},{}};
    const nd::Outcome local_pending{nd::Status::pending,{},{},{},{},{}};
    CHECK(nd::defer_choice(req,before,local_pending)&&!nd::valid(local_pending)&&nd::same_request(req,*r));
    invalid=reply;invalid.value=local_pending;CHECK(nd::wire::encode(invalid).empty());
    auto later=req;++later.ordinal;CHECK(!nd::same_request(req,later));
    later=req;later.verb=nd::Verb::cancel;later.row=0;CHECK(!nd::defer_choice(later,before,local_pending));

    nd::Event event{ack,7,3,npc,"Yes","Thank you",true};data=nd::wire::encode(event);
    const auto seen=nd::wire::event(data.data(),data.size());CHECK(seen&&seen->speaker==3&&seen->selected=="Yes"&&seen->committed);
    for(std::size_t n=0;n<data.size();++n)CHECK(!nd::wire::event(data.data(),n));
    std::cout<<"OV7_CODEC_OK exact role ACK, bounded choices, host-only outcome/feed types\n";
}
