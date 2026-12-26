#include "oxrmp/native_guest_dialogue.hpp"
#include <iostream>
#include <new>
using namespace oxrmp;namespace nd=native_guest_dialogue;namespace nr=native_guest_role;
#define CHECK(x) do{if(!(x)){std::cerr<<"OV7 line "<<__LINE__<<": " #x "\n";return 1;}}while(false)
int main(){
    const nr::Frame ack{nr::Op::acknowledge,{{1,2,3,4},5,7,9,10,{11,12,13,{14,15}}},16,{17,18}};
    CHECK(nr::valid(ack));
    CHECK(nd::receipt_ack_follows(ack,ack));
    auto newer=ack;++newer.sequence;++newer.solved.step;
    CHECK(nd::receipt_ack_follows(ack,newer)&&!nd::receipt_ack_follows(newer,ack));
    auto wrong_owner=newer;++wrong_owner.scope.identity.birth;
    CHECK(!nd::receipt_ack_follows(ack,wrong_owner));
    auto wrong_role=newer;++wrong_role.solved.role;
    CHECK(!nd::receipt_ack_follows(ack,wrong_role));
    auto unacked=newer;unacked.op=nr::Op::grant;
    CHECK(!nd::receipt_ack_follows(ack,unacked));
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
    // A definite no-effect stale receipt retains exactly the sent ordinal
    // and may close the old offer only after a fresh ACK, never replay it.
    const nd::Outcome stale{nd::Status::stale,{},{},{},{},{}};
    CHECK(nd::follows_request(req,before,stale));
    const auto stale_bytes=nd::wire::encode(nd::Reply{newer,9,req.ordinal,stale});
    const auto stale_reply=nd::wire::reply(stale_bytes.data(),stale_bytes.size());
    CHECK(stale_reply&&stale_reply->request==req.ordinal&&nd::receipt_ack_follows(req.ack,stale_reply->ack)&&stale_reply->value==stale);
    CHECK(nd::defer_choice(req,before,local_pending)&&!nd::valid(local_pending)&&nd::same_request(req,*r));
    invalid=reply;invalid.value=local_pending;CHECK(nd::wire::encode(invalid).empty());
    auto later=req;++later.ordinal;CHECK(!nd::same_request(req,later));
    later=req;later.verb=nd::Verb::cancel;later.row=0;CHECK(!nd::defer_choice(later,before,local_pending));

    const nd::Outcome original_final{nd::Status::committed,npc,0,{},"Three","Done"};
    unsigned copies=0;
    const auto blocked=nd::stage_completion_receipt(req.ordinal,original_final,[&](const nd::Outcome& source)->nd::Outcome{
        if(++copies==2)throw std::bad_alloc();return source;
    });
    CHECK(!blocked&&copies==2&&original_final.status==nd::Status::committed&&original_final.selected=="Three");
    const auto staged=nd::stage_completion_receipt(req.ordinal,original_final);
    CHECK(staged&&staged->current==original_final&&staged->response&&staged->response->first==req.ordinal&&staged->response->second==original_final);
    nd::Event event{ack,7,3,npc,"Yes","Thank you",true};data=nd::wire::encode(event);
    const auto seen=nd::wire::event(data.data(),data.size());CHECK(seen&&seen->speaker==3&&seen->selected=="Yes"&&seen->committed);
    for(std::size_t n=0;n<data.size();++n)CHECK(!nd::wire::event(data.data(),n));
    nd::Request speech_sub{ack,nd::Verb::subscribe_host_speech,0,0,0};
    const auto sub_bytes=nd::wire::encode(speech_sub);
    CHECK(!sub_bytes.empty()&&nd::wire::request(sub_bytes.data(),sub_bytes.size())->verb==nd::Verb::subscribe_host_speech);
    ++speech_sub.ordinal;CHECK(!nd::valid(speech_sub)); // cannot become gameplay
    nd::Event host_speech{ack,8,1,npc,"Host answer",{},false};
    const auto host_bytes=nd::wire::encode(host_speech);
    CHECK(!host_bytes.empty()&&nd::wire::event(host_bytes.data(),host_bytes.size())->speaker==1);
    host_speech.selected=std::string(dialogue_observed_text_max,'a');
    const auto long_host=nd::wire::encode(host_speech);
    CHECK(!long_host.empty()&&nd::wire::event(long_host.data(),long_host.size())->selected==host_speech.selected);
    host_speech.speaker=3;CHECK(!nd::valid(host_speech)); // old guest bound unchanged
    host_speech.speaker=1;host_speech.committed=true;CHECK(!nd::valid(host_speech));
    host_speech.committed=false;host_speech.npc_reply="Invented";CHECK(!nd::valid(host_speech));
    std::cout<<"OV7_CODEC_OK exact role ACK, bounded choices, host-only outcome/feed types\n";
}
