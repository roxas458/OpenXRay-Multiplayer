#include "oxrmp/native_guest_dialogue.hpp"
#include "oxrmp/remote_native_dialogue.hpp"
#include "oxrmp/remote_dialogue_watch.hpp"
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
    {
        const nd::Contact scripted{51,UINT32_MAX,71,"Colonel",script_dialogue::Person::kovalsky};
        auto missing=scripted;missing.script=script_dialogue::Person::none;
        auto mixed=scripted;mixed.story=61;
        CHECK(nd::valid(scripted)&&!nd::valid(missing)&&!nd::valid(mixed));
        nd::Outcome first{nd::Status::offered,scripted,55,{"Ask"}, {}, "Greeting"};
        const auto packet=nd::wire::encode(nd::Reply{ack,8,11,first});
        const auto decoded=nd::wire::reply(packet.data(),packet.size());
        CHECK(decoded&&decoded->value==first&&packet.size()>nd::wire::header+17+14);
        auto wrong=packet;wrong[nd::wire::header+17+14]=0xff;
        CHECK(!nd::wire::reply(wrong.data(),wrong.size()));
        for(const auto person:{script_dialogue::Person::vano,script_dialogue::Person::beard,script_dialogue::Person::registered}){
            auto next=first;next.contact.script=person;
            CHECK(nd::valid(next)&&!(next.contact==first.contact));
            const auto v=nd::wire::encode(nd::Reply{ack,8,11,next});
            const auto r=nd::wire::reply(v.data(),v.size());
            CHECK(r&&r->value==next&&v.size()==packet.size());
        }
        for(std::size_t end=0;end<packet.size();++end)CHECK(!nd::wire::reply(packet.data(),end));
        nd::Outcome speech{nd::Status::closed,scripted,0,{},"Ask","Reply"};
        CHECK(nd::valid(speech));speech.status=nd::Status::committed;CHECK(nd::valid(speech));
        speech.status=nd::Status::spoken;speech.token=77;speech.options={"Next"};speech.wallet=nd::WalletDelta{10,false};
        CHECK(!nd::valid(speech));
        nd::Event event{ack,9,3,scripted,"Ask","Reply",false};
        CHECK(nd::valid(event));event.committed=true;CHECK(nd::valid(event));
        event.contact.script=script_dialogue::Person::vano;CHECK(nd::valid(event));
        event.contact.script=script_dialogue::Person::beard;CHECK(nd::valid(event));event.speaker=1;CHECK(!nd::valid(event));
        event.speaker=3;event.npc_reply.clear();CHECK(nd::valid(event));
        const auto terminal_speech=nd::wire::encode(event);CHECK(!terminal_speech.empty());
        const auto spoken=nd::wire::event(terminal_speech.data(),terminal_speech.size());
        CHECK(spoken&&spoken->selected=="Ask"&&spoken->npc_reply.empty()&&spoken->committed&&spoken->speaker==3);
        speech.wallet.reset();speech.status=nd::Status::committed;speech.token=0;speech.options.clear();
        speech.contact.script=script_dialogue::Person::beard;CHECK(nd::valid(speech));
        CHECK(!nd::wire::encode(nd::Reply{ack,8,11,speech}).empty());
        auto forbidden= speech;forbidden.wallet=nd::WalletDelta{10,false};CHECK(!nd::valid(forbidden));
        // Exact host-origin committed terminal member phrase may be the
        // entire dialogue outcome; signed receipt retains the chosen text.
        auto terminal=speech;terminal.npc_reply.clear();CHECK(nd::valid(terminal));
        const auto terminal_bytes=nd::wire::encode(nd::Reply{ack,8,11,terminal});
        const auto received=nd::wire::reply(terminal_bytes.data(),terminal_bytes.size());
        CHECK(received&&received->value==terminal);
        auto only_choice=first;only_choice.contact=terminal.contact;
        const nd::Request member_request{ack,nd::Verb::choose,11,55,0};
        CHECK(nd::follows_request(member_request,only_choice,terminal));
        auto unsupported=terminal;unsupported.status=nd::Status::spoken;unsupported.token=99;unsupported.options={"Next"};
        CHECK(!nd::valid(unsupported)); // continuing speech still requires an NPC reply
        unsupported=terminal;unsupported.selected="Different";CHECK(!nd::follows_request(member_request,only_choice,unsupported));
        forbidden=speech;forbidden.contact.script=script_dialogue::Person::vano;CHECK(nd::valid(forbidden));
        forbidden.contact.script=script_dialogue::Person::kovalsky;CHECK(nd::valid(forbidden));
        forbidden.contact.script=script_dialogue::Person::registered;CHECK(nd::valid(forbidden));
        forbidden.contact.story=61;CHECK(!nd::valid(forbidden));
        event.committed=false;event.speaker=1;CHECK(!nd::valid(event));
    }
    nd::Outcome action{nd::Status::spoken,npc,123,{"Yes","No"},"Ask","Can you help?"};
    nd::Reply reply{ack,8,11,action};data=nd::wire::encode(reply);CHECK(!data.empty());
    const auto decoded=nd::wire::reply(data.data(),data.size());CHECK(decoded&&decoded->value==action&&decoded->request==11);
    for(std::size_t n=0;n<data.size();++n)CHECK(!nd::wire::reply(data.data(),n));
    auto invalid=reply;invalid.value.status=nd::Status::committed;CHECK(nd::wire::encode(invalid).empty());
    invalid=reply;invalid.value.options[0]="\x01";CHECK(nd::wire::encode(invalid).empty());
    const nd::Outcome before{nd::Status::offered,npc,101,{"One","Two","Three"},{},{}};
    const nd::Outcome opening{nd::Status::offered,npc,101,{"One","Two","Three"},{},"The original NPC speaks first"};
    const nd::Outcome idle{nd::Status::idle,{},{},{},{},{}};
    const nd::Request begin{ack,nd::Verb::begin,10,0,0};
    CHECK(nd::valid(opening)&&nd::follows_request(begin,idle,opening)&&!nd::accepted(opening.status)&&
          !nd::follows_request(req,before,opening));
    const auto intro_bytes=nd::wire::encode(nd::Reply{ack,8,begin.ordinal,opening});
    CHECK(!intro_bytes.empty()&&intro_bytes[2]==17);
    const auto intro=nd::wire::reply(intro_bytes.data(),intro_bytes.size());CHECK(intro&&intro->value==opening);
    auto legacy=intro_bytes;legacy[2]=7;CHECK(!nd::wire::prefix(legacy.data(),legacy.size())&&!nd::wire::reply(legacy.data(),legacy.size()));
    const auto begin_bytes=nd::wire::encode(begin);legacy=begin_bytes;legacy[2]=7;
    CHECK(!nd::wire::request(legacy.data(),legacy.size()));
    auto broken=opening;broken.selected="invented player speech";CHECK(!nd::valid(broken));
    broken=opening;broken.npc_reply="\x01";CHECK(!nd::valid(broken));
    broken=opening;broken.status=nd::Status::stale;broken.token=0;broken.options.clear();broken.contact={};CHECK(!nd::valid(broken));
    auto full_opening=opening;full_opening.contact.npc=std::string(dialogue_name_max,'n');
    full_opening.npc_reply=std::string(nd::opening_text_max,'g');
    full_opening.options.assign(nd::max_options,std::string(dialogue_label_max,'x'));
    CHECK(nd::valid(full_opening)&&nd::opening_fits(full_opening));
    const auto full_opening_bytes=nd::wire::encode(nd::Reply{ack,8,begin.ordinal,full_opening});
    CHECK(!full_opening_bytes.empty()&&full_opening_bytes.size()>nd::wire::ordinary_limit&&full_opening_bytes.size()<=nd::wire::limit);
    const auto full_read=nd::wire::reply(full_opening_bytes.data(),full_opening_bytes.size());CHECK(full_read&&full_read->value==full_opening);
    auto long_normal=action;long_normal.npc_reply=std::string(382,'g');CHECK(!nd::valid(long_normal));
    broken=full_opening;broken.options[0].push_back('x');CHECK(!nd::valid(broken));
    broken=full_opening;broken.npc_reply.push_back('g');CHECK(!nd::valid(broken));
    broken=opening;broken.wallet=nd::WalletDelta{100,false};CHECK(!nd::valid(broken));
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
    namespace rd=remote_native_dialogue;
    const bootstrap::Token checkpoint{90,2,4,8};
    rd::Frame typed{rd::Op::intent,checkpoint,ack.scope.token,44,3,2};typed.intent=req;typed.tag.fill(0x5a);
    const auto signed_intent=rd::wire::encode(typed);const auto typed_read=rd::wire::decode(signed_intent.data(),signed_intent.size());
    CHECK(typed_read&&typed_read->intent&&nd::same_request(*typed_read->intent,req)&&typed_read->basis==2&&!rd::host_to_guest(typed_read->op));
    for(std::size_t n=0;n<signed_intent.size();++n)CHECK(!rd::wire::decode(signed_intent.data(),n));
    auto wrong=typed;wrong.native=checkpoint;CHECK(rd::wire::encode(wrong).empty());
    wrong=typed;wrong.basis=0;CHECK(rd::wire::encode(wrong).empty());
    wrong=typed;wrong.intent=nd::Request{ack,nd::Verb::subscribe_host_speech,0,0,0};CHECK(rd::wire::encode(wrong).empty());
    wrong=typed;wrong.receipt=reply;CHECK(rd::wire::encode(wrong).empty());
    rd::Frame final{rd::Op::receipt,checkpoint,ack.scope.token,44,5,typed.serial};final.receipt=nd::Reply{newer,1,req.ordinal,original_final};final.tag.fill(0x5a);
    const auto final_bytes=rd::wire::encode(final);const auto final_read=rd::wire::decode(final_bytes.data(),final_bytes.size());
    CHECK(final_read&&rd::follows(req,before,*final_read->receipt)&&rd::host_to_guest(final_read->op));
    auto pending_wire=final;pending_wire.receipt->value=local_pending;CHECK(rd::wire::encode(pending_wire).empty());
    // Personal money receipt is a distinct typed reply; ordinary accepted
    // public speech is unchanged and cannot carry another player's wallet.
    auto wallet_final=final;wallet_final.receipt->value.wallet=nd::WalletDelta{1000,false};
    const auto wallet_bytes=rd::wire::encode(wallet_final);const auto wallet_read=rd::wire::decode(wallet_bytes.data(),wallet_bytes.size());
    CHECK(wallet_read&&wallet_read->receipt&&wallet_read->receipt->value.wallet==wallet_final.receipt->value.wallet&&rd::follows(req,before,*wallet_read->receipt));
    auto local_money=nd::wire::encode(*wallet_final.receipt);CHECK(local_money[3]==4);
    for(std::size_t n=0;n<local_money.size();++n)CHECK(!nd::wire::reply(local_money.data(),n));
    local_money[3]=2;CHECK(!nd::wire::reply(local_money.data(),local_money.size()));
    auto wrong_money=wallet_final;wrong_money.receipt->value.wallet->amount=0;CHECK(rd::wire::encode(wrong_money).empty());
    wrong_money=wallet_final;wrong_money.receipt->value.status=nd::Status::closed;CHECK(rd::wire::encode(wrong_money).empty());
    // Same exact private wallet reply can acknowledge a committed original
    // NPC credit followed by the sole fresh member close. No private amount
    // is published in the public Event and no old token survives.
    auto wallet_close=wallet_final;auto& continuation=wallet_close.receipt->value;
    continuation.status=nd::Status::spoken;continuation.token=102;continuation.options={"Leave"};
    const auto close_bytes=rd::wire::encode(wallet_close);const auto close_read=rd::wire::decode(close_bytes.data(),close_bytes.size());
    CHECK(close_read&&close_read->receipt&&close_read->receipt->value==continuation&&rd::follows(req,before,*close_read->receipt));
    auto replay_close=*close_read->receipt;replay_close.value.token=before.token;CHECK(!rd::follows(req,before,replay_close));
    wrong_money=wallet_close;wrong_money.receipt->value.options.clear();CHECK(rd::wire::encode(wrong_money).empty());
    wrong_money=wallet_close;wrong_money.receipt->value.token=0;CHECK(rd::wire::encode(wrong_money).empty());


    rd::Frame remote_intro{rd::Op::receipt,checkpoint,ack.scope.token,44,12,10};
    remote_intro.receipt=nd::Reply{ack,11,begin.ordinal,full_opening};remote_intro.tag.fill(0x5a);
    const auto remote_intro_bytes=rd::wire::encode(remote_intro);const auto remote_intro_read=rd::wire::decode(remote_intro_bytes.data(),remote_intro_bytes.size());
    CHECK(remote_intro_read&&remote_intro_read->receipt&&remote_intro_read->receipt->value==full_opening&&rd::follows(begin,idle,*remote_intro_read->receipt));
    auto legacy_remote=remote_intro_bytes;legacy_remote[rd::wire::header+2]=7;
    CHECK(!rd::wire::decode(legacy_remote.data(),legacy_remote.size()));
    auto mismatched=*final_read->receipt;++mismatched.request;CHECK(!rd::follows(req,before,mismatched));
    mismatched=*final_read->receipt;mismatched.value.selected="Other";CHECK(!rd::follows(req,before,mismatched));
    // Ordered speech after a host-only ACK gap/slow retransmission is the
    // original event, not another native dialogue or refreshed timestamp.
    // The local guest stays active; a newly installed exact host ACK can
    // rebase that retained event while wrong role/epoch/owner never can.
    using Ms=std::chrono::milliseconds;
    const auto spoken=std::chrono::steady_clock::time_point{}+Ms(1000);
    for(const int rtt : {180,200}){
        const auto delayed=spoken+Ms(750+rtt);
        const auto rebased=rd::rebase_speech(event,newer,spoken,delayed);
        CHECK(rebased&&nd::same_ack(rebased->ack,newer)&&rebased->sequence==event.sequence&&
            rebased->speaker==event.speaker&&rebased->contact==event.contact&&rebased->selected==event.selected&&
            rebased->npc_reply==event.npc_reply&&rebased->committed==event.committed&&nd::same_ack(event.ack,ack));
        CHECK(!rd::rebase_speech(event,wrong_owner,spoken,delayed));
        CHECK(!rd::rebase_speech(event,wrong_role,spoken,delayed));
        CHECK(!rd::rebase_speech(event,unacked,spoken,delayed));
        auto foreign=newer;foreign.scope.world+=2;CHECK(!rd::rebase_speech(event,foreign,spoken,delayed));
        CHECK(!rd::rebase_speech(event,newer,spoken,spoken+rd::event_ttl));
        CHECK(!rd::rebase_speech(event,newer,spoken,spoken-Ms(1)));
    }
    rd::Frame speech{rd::Op::event,checkpoint,ack.scope.token,44,6,0};speech.event=event;speech.tag.fill(0x5a);
    const auto speech_bytes=rd::wire::encode(speech);const auto speech_read=rd::wire::decode(speech_bytes.data(),speech_bytes.size());
    CHECK(speech_read&&speech_read->event&&speech_read->event->speaker==3);
    speech.basis=3;CHECK(rd::wire::encode(speech).empty());
    namespace cw=remote_dialogue_watch;
    cw::Frame join{cw::Op::join,checkpoint,ack.scope.token,44,1,0,0,ack};join.tag.fill(0x5a);
    const auto join_bytes=cw::wire::encode(join);
    CHECK(!join_bytes.empty()&&cw::wire::decode(join_bytes.data(),join_bytes.size()));
    join.value.leader=2;CHECK(cw::wire::encode(join).empty());join.value.leader=0;
    cw::Conversation original{1,71,7,9,"Leader","Guide","Actual accepted","Actual reply"};
    for(unsigned i=0;i<64;++i)original.options.push_back(std::string(80,'a')+std::to_string(i));
    CHECK(cw::valid(original));cw::Mirror watch;const auto now=std::chrono::steady_clock::now();
    cw::Frame base{cw::Op::withdraw,checkpoint,ack.scope.token,44,8,1,0,ack};base.tag.fill(0x5a);
    auto page1=cw::page(base,original,0,8);auto first_bytes=cw::wire::encode(page1);
    CHECK(!first_bytes.empty()&&first_bytes.size()<=checkpoint_transfer::packet_limit);
    for(std::size_t n=0;n<first_bytes.size();++n)CHECK(!cw::wire::decode(first_bytes.data(),n));
    const auto page1_read=cw::wire::decode(first_bytes.data(),first_bytes.size());
    CHECK(page1_read&&watch.apply(*page1_read,now)&&!watch.fresh(now));
    ++base.serial;auto page2=cw::page(base,original,24,8);
    CHECK(watch.apply(page2,now)&&!watch.fresh(now));
    ++base.serial;auto page3=cw::page(base,original,48,8);
    CHECK(watch.apply(page3,now)&&watch.fresh(now)&&*watch.fresh(now)==original);
    CHECK(!watch.fresh(now+cw::view_ttl));
    ++base.serial;auto next_original=original;next_original.visit++;
    const auto next1=cw::page(base,next_original,0,base.serial);CHECK(watch.apply(next1,now)&&!watch.fresh(now));
    CHECK(!watch.apply(page2,now)); // not a page of the new original visit
    ++base.serial;CHECK(watch.apply(base,now)&&!watch.fresh(now)); // explicit withdrawal
    auto self=original;self.leader=ack.scope.token.peer;CHECK(!cw::valid(cw::page(base,self,0,base.serial)));
    auto impossible=cw::page(base,original,100,base.serial);CHECK(!cw::valid(impossible));
    CHECK(cw::nearby({0,0,0},{400,0,0})&&!cw::nearby({0,0,0},{400,400,0}));
    std::cout<<"OV7_CODEC_OK exact role ACK, bounded choices, host-only outcome/feed types\n";
}
