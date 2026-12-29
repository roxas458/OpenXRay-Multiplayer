#include "oxrmp/native_party_sleep.hpp"
#include "oxrmp/remote_native_load_vote.hpp"
#include "oxrmp/remote_native_sleep.hpp"
#include <iostream>
using namespace oxrmp;namespace ns=native_party_sleep;namespace nr=native_guest_role;namespace ng=native_guest_actor;
using namespace std::chrono;
#define CHECK(x) do{if(!(x)){std::cerr<<"native sleep line "<<__LINE__<<": " #x "\n";return 1;}}while(false)
int main(){
    const bootstrap::Token token{44,71,2,7};
    const ng::View own{{17,91,{{100,0,-200},9000,750},3000,3,token,{5,17},5},16,3};
    const ng::GameClock clock{63499708800000ULL,63499709123456ULL,63499709567890ULL,10.0f,9.5f,91725,-1,1,1,3,false};
    const ng::GameView game{ng::game_identity(own),token,16,5,3,4,clock};
    const auto scope=nr::scope(own,game);CHECK(scope);
    nr::Frame ack{nr::Op::acknowledge,*scope,1,{77,12}};
    const auto time=ns::Clock::time_point{}+seconds(10);
    ns::Ballot ballot;ns::Mirror mirror;
    CHECK(!ballot.request(1,0,time)&&!ballot.request(1,25,time));
    CHECK(ballot.request(1,8,time)&&ballot.blocked());
    CHECK(!ballot.begin(1,time)&&!ballot.finish(1,true));
    ns::Frame prompt{ack,ns::Op::snapshot,1,ballot.state()};
    const auto bytes=ns::wire::encode(prompt);CHECK(bytes.size()==ns::wire::size);
    CHECK(ns::wire::decode(bytes.data(),bytes.size())->state==prompt.state);
    for(std::size_t n=0;n<bytes.size();++n)CHECK(!ns::wire::decode(bytes.data(),n));
    auto wrong=prompt;++wrong.ack.scope.identity.birth;
    CHECK(!mirror.apply(ack,ack,wrong));
    CHECK(mirror.apply(ack,ack,prompt)&&mirror.blocked());
    CHECK(mirror.view(ack)==std::optional<ns::State>(prompt.state));
    CHECK(mirror.mark_answer(1)&&!mirror.mark_answer(1));
    auto answer=prompt;answer.op=ns::Op::answer;answer.sequence=0;answer.state.vote=ns::Vote::consented;
    CHECK(ns::valid(answer));auto forged=answer;++forged.state.hours;
    CHECK(!ballot.answer(forged.state,time+seconds(1)));
    CHECK(ballot.answer(answer.state,time+seconds(1))&&!ballot.answer(answer.state,time+seconds(2)));
    CHECK(ballot.begin(1,time+seconds(2))&&!ballot.begin(1,time+seconds(2)));
    ballot.expire(time+seconds(90),false);CHECK(ballot.blocked()); // no timeout can commit or release stock execution
    CHECK(ballot.finish(1,true)&&!ballot.finish(1,true)&&!ballot.blocked());
    auto next=prompt;next.sequence=2;next.state=ballot.state();
    auto retained=ack;retained.op=nr::Op::grant;++retained.sequence;++retained.solved.step;
    CHECK(mirror.apply(ack,retained,next)&&!mirror.blocked()&&!mirror.view(retained));
    CHECK(!mirror.apply(ack,retained,prompt));
    auto regression=next;++regression.sequence;regression.state.vote=ns::Vote::consented;
    CHECK(!mirror.apply(ack,retained,regression));
    CHECK(!ballot.request(1,8,time+seconds(100)));
    CHECK(ballot.request(2,1,time+seconds(100)));
    CHECK(!ballot.answer(answer.state,time+seconds(101))); // old consent cannot vote for next ticket
    CHECK(!ballot.answer({2,1,ns::Vote::consented},time+seconds(130))&&!ballot.blocked());
    CHECK(ballot.state().vote==ns::Vote::cancelled&&!ballot.begin(2,time+seconds(131)));
    CHECK(ballot.request(3,24,time+seconds(132)));
    CHECK(ballot.answer({3,24,ns::Vote::declined},time+seconds(133))&&!ballot.begin(3,time+seconds(134)));
    CHECK(ballot.request(4,4,time+seconds(135)));
    ballot.expire(time+seconds(136),false);CHECK(!ballot.blocked()&&!ballot.begin(4,time+seconds(137)));
    // A real vote may arrive after its grant's short issued-ACK age, while
    // the same installed owner remains live. Retain the single answer only;
    // another independently admitted ACK must cover its original grant.
    ns::Ballot delayed;
    auto received=answer;received.sequence=0;received.state={1,8,ns::Vote::consented};
    ++received.ack.sequence;++received.ack.solved.step;
    auto issued=received.ack;issued.op=nr::Op::grant;
    CHECK(delayed.request(1,8,time));
    auto unrelated=issued;++unrelated.scope.identity.birth;
    CHECK(!delayed.retain_answer(received,unrelated,time+seconds(1)));
    CHECK(delayed.retain_answer(received,issued,time+seconds(1)));
    auto contrary=received;contrary.state.vote=ns::Vote::declined;
    CHECK(!delayed.retain_answer(contrary,issued,time+seconds(1)));
    CHECK(!delayed.confirm_answer(ack,time+seconds(2))&&!delayed.begin(1,time+seconds(2)));
    auto renewed=received.ack;++renewed.sequence;++renewed.solved.step;
    CHECK(delayed.confirm_answer(renewed,time+seconds(2))&&delayed.begin(1,time+seconds(2)));
    CHECK(!delayed.confirm_answer(renewed,time+seconds(3))&&delayed.finish(1,true));
    // A pending vote never moves its original host deadline, and a new
    // ticket/party cannot inherit the retained decision.
    received.state={2,8,ns::Vote::consented};
    CHECK(delayed.request(2,8,time+seconds(10))&&delayed.retain_answer(received,issued,time+seconds(39)));
    CHECK(!delayed.confirm_answer(renewed,time+seconds(40))&&!delayed.blocked());
    CHECK(delayed.request(3,8,time+seconds(41))&&!delayed.confirm_answer(renewed,time+seconds(42)));
    received.state={3,8,ns::Vote::declined};
    CHECK(delayed.retain_answer(received,issued,time+seconds(42)));
    delayed.expire(time+seconds(43),false);
    CHECK(!delayed.confirm_answer(renewed,time+seconds(44))&&delayed.state().vote==ns::Vote::cancelled);
    // Three independent ballots: neither a subset nor a duplicate owner
    // can start the one host ticket. A declined row leaves all live rows
    // unchanged, and an executing subset cannot publish a group success.
    ns::Ballot first,second,third;
    std::vector<ns::Ballot*> party{&first,&second,&third};
    const auto at=time+seconds(200);
    CHECK(!ns::transition_party(std::vector<ns::Ballot*>{&first,&first},[&](auto& b){return b.request(11,6,at);}));
    CHECK(first.state().vote==ns::Vote::idle);
    CHECK(ns::transition_party(party,[&](auto& b){return b.request(11,6,at);}));
    CHECK(first.answer({11,6,ns::Vote::consented},at)&&second.answer({11,6,ns::Vote::consented},at));
    CHECK(!ns::transition_party(party,[&](auto& b){return b.begin(11,at);}));
    CHECK(first.state().vote==ns::Vote::consented&&second.state().vote==ns::Vote::consented&&third.state().vote==ns::Vote::pending);
    CHECK(third.answer({11,6,ns::Vote::declined},at));
    CHECK(!ns::transition_party(party,[&](auto& b){return b.begin(11,at);}));
    CHECK(first.finish(11,false)&&second.finish(11,false)&&third.state().vote==ns::Vote::declined);
    CHECK(ns::transition_party(party,[&](auto& b){return b.request(12,2,at);}));
    for(auto* b:party)CHECK(b->answer({12,2,ns::Vote::consented},at));
    CHECK(!ns::transition_party(party,[&](auto& b){return b.finish(12,true);}));
    CHECK(ns::transition_party(party,[&](auto& b){return b.begin(12,at);}));
    CHECK(ns::transition_party(party,[&](auto& b){return b.finish(12,true);}));
    for(auto* b:party)CHECK(b->state().vote==ns::Vote::committed);
    namespace rv=remote_native_load_vote;
    const bootstrap::BaselineId target{71,19,12345,4096,2},other_target{71,19,12346,4096,3};
    rv::Ballot load_ballot;
    CHECK(!load_ballot.begin(21,target,0,at)&&!load_ballot.begin(21,target,4,at));
    CHECK(load_ballot.begin(21,target,3,at)&&load_ballot.blocked()&&!load_ballot.consume(21,at));
    const rv::State yes{21,target,rv::Phase::voting,rv::Choice::yes,0,0};
    auto no=yes;no.local=rv::Choice::no;auto foreign=yes;foreign.target=other_target;
    CHECK(!load_ballot.answer(0,foreign,at)&&load_ballot.answer(0,yes,at)&&!load_ballot.answer(0,yes,at));
    CHECK(load_ballot.answer(1,yes,at)&&!load_ballot.consume(21,at)&&load_ballot.report(2).local==rv::Choice::pending);
    CHECK(load_ballot.answer(2,no,at)&&load_ballot.report().phase==rv::Phase::declined&&!load_ballot.consume(21,at));
    CHECK(load_ballot.begin(22,other_target,3,at));auto current=yes;current.ticket=22;current.target=other_target;
    CHECK(!load_ballot.answer(0,yes,at)&&load_ballot.answer(0,current,at)&&load_ballot.answer(1,current,at)&&load_ballot.answer(2,current,at));
    CHECK(load_ballot.report().phase==rv::Phase::unanimous&&load_ballot.consume(22,at)&&!load_ballot.consume(22,at));
    CHECK(load_ballot.cancel(22)&&load_ballot.begin(23,target,1,at));current.ticket=23;current.target=target;
    CHECK(!load_ballot.answer(0,current,at+seconds(30))&&load_ballot.report().phase==rv::Phase::cancelled);
    // Actual transport's before/after-execution continuity predicate.
    // Two accepted votes must not be discarded because a third exact
    // connected owner is waiting for its fresh OR ACK. No fake yes; the
    // same transport still independently requires ALL fresh at consume.
    rv::Ballot waiting_load;CHECK(waiting_load.begin(41,target,3,at));
    const rv::State wait_yes{41,target,rv::Phase::voting,rv::Choice::yes,0,0};
    CHECK(waiting_load.answer(0,wait_yes,at)&&waiting_load.answer(1,wait_yes,at));
    CHECK(rv::cohort_continuity(true,false,false)&&!rv::cohort_continuity(false,true,false)&&
          !rv::cohort_continuity(true,false,true)&&rv::cohort_continuity(true,true,true));
    waiting_load.expire(at+milliseconds(900));
    CHECK(waiting_load.blocked()&&waiting_load.report().accepted==2&&waiting_load.report(2).local==rv::Choice::pending&&
          !waiting_load.consume(41,at+milliseconds(900)));
    // Existing exact roster recovered before the original timeout: the
    // third independently confirmed answer completes the old ticket once.
    CHECK(waiting_load.answer(2,wait_yes,at+seconds(1))&&waiting_load.consume(41,at+seconds(1))&&
          !waiting_load.consume(41,at+seconds(1)));
    CHECK(waiting_load.cancel(41)&&waiting_load.begin(42,target,3,at+seconds(2)));
    waiting_load.expire(at+seconds(32));
    CHECK(waiting_load.report().phase==rv::Phase::cancelled&&!waiting_load.consume(42,at+seconds(32)));
    // Separate group sleep remains proposal-only through the same OR
    // gap. Expiry/role loss never becomes consent, and executing requires
    // the original fresh native proof even after all three actual yes rows.
    ns::Ballot waiting_sleep;
    CHECK(waiting_sleep.request(42,8,at));
    waiting_sleep.expire(at+milliseconds(900),rv::cohort_continuity(true,false,false));
    CHECK(waiting_sleep.state().vote==ns::Vote::pending&&!waiting_sleep.begin(42,at+milliseconds(900)));
    waiting_sleep.expire(at+seconds(1),rv::cohort_continuity(false,true,false));
    CHECK(waiting_sleep.state().vote==ns::Vote::cancelled&&!waiting_sleep.begin(42,at+seconds(1)));
    const bootstrap::Token saved{90,71,3,7};
    rv::Frame vote_packet{rv::Op::state,saved,token,8,1,ack,{22,other_target,rv::Phase::unanimous,rv::Choice::yes,3,3}};vote_packet.tag.fill(0x5a);
    const auto signed_vote=rv::wire::encode(vote_packet);const auto decoded_vote=rv::wire::decode(signed_vote.data(),signed_vote.size());
    CHECK(decoded_vote&&decoded_vote->state==vote_packet.state&&rv::host_to_guest(decoded_vote->op));
    for(std::size_t n=0;n<signed_vote.size();++n)CHECK(!rv::wire::decode(signed_vote.data(),n));
    auto wrong_vote=vote_packet;wrong_vote.state.required=2;CHECK(rv::wire::encode(wrong_vote).empty());
    wrong_vote=vote_packet;wrong_vote.native=saved;CHECK(rv::wire::encode(wrong_vote).empty());
    rv::Frame answer_packet{rv::Op::answer,saved,token,8,1,ack,current};answer_packet.tag.fill(0x5a);
    const auto signed_answer=rv::wire::encode(answer_packet);CHECK(rv::wire::decode(signed_answer.data(),signed_answer.size())&&!rv::host_to_guest(answer_packet.op));
    {
        namespace rm=remote_native_motion;
        rm::ConfirmedAcks receipts{};
        auto next_ack=ack;++next_ack.sequence;++next_ack.solved.step;
        const auto arrived=at+milliseconds(100),now=at+milliseconds(200);
        CHECK(!rv::confirmed_answer(receipts,ack,next_ack,now)); // merely issued, never confirmed
        receipts[ack.sequence%receipts.size()]=rm::ConfirmedAck{ack,at,arrived};
        CHECK(rv::confirmed_answer(receipts,ack,ack,now)&&rv::confirmed_answer(receipts,ack,next_ack,now));
        CHECK(!rv::confirmed_answer(receipts,ack,next_ack,at+rm::source_ttl));
        CHECK(!rv::confirmed_answer(receipts,ack,next_ack,at)); // before actual host acknowledgement
        auto changed=ack;++changed.scope.identity.birth;
        CHECK(!rv::confirmed_answer(receipts,changed,next_ack,now));
        changed=ack;++changed.solved.step;CHECK(!rv::confirmed_answer(receipts,changed,next_ack,now));
        changed=next_ack;changed.sequence+=static_cast<std::uint32_t>(receipts.size()-1);
        CHECK(!rv::confirmed_answer(receipts,changed,changed,now)); // same ring slot, different sequence
        const rv::Prompt offered{current.ticket,ack};
        const rv::State declined{current.ticket,target,rv::Phase::declined,rv::Choice::pending,1,3};
        auto terminal=load_ballot.report(0); // expired, never consented
        CHECK(rv::closed_answer(offered,answer_packet,terminal,next_ack));
        CHECK(rv::closed_answer(offered,answer_packet,declined,next_ack));
        terminal.phase=rv::Phase::voting;CHECK(!rv::closed_answer(offered,answer_packet,terminal,next_ack));
        terminal=declined;terminal.target=other_target;CHECK(!rv::closed_answer(offered,answer_packet,terminal,next_ack));
        terminal=declined;terminal.local=rv::Choice::yes;CHECK(!rv::closed_answer(offered,answer_packet,terminal,next_ack));
        CHECK(!rv::closed_answer({current.ticket+1,ack},answer_packet,declined,next_ack));
        CHECK(!rv::closed_answer({current.ticket,next_ack},answer_packet,declined,next_ack));
        auto stranger=next_ack;++stranger.solved.role;CHECK(!rv::closed_answer(offered,answer_packet,declined,stranger));
    }
    // Genuine delayed vote may cancel its original unanswered prompt;
    // a three-member ballot must not count it as affirmative or consume.
    rv::Ballot delayed_load;CHECK(delayed_load.begin(current.ticket,target,3,at));
    CHECK(delayed_load.answer(0,current,at)); // already confirmed OTHER guest
    CHECK(rv::matches_prompt({current.ticket,ack},answer_packet,delayed_load.report(1)));
    CHECK(!rv::matches_prompt({current.ticket,ack},answer_packet,delayed_load.report(0)));
    CHECK(!rv::matches_prompt({current.ticket+1,ack},answer_packet,delayed_load.report(1)));
    auto wrong_target=answer_packet;wrong_target.state.target=other_target;
    CHECK(!rv::matches_prompt({current.ticket,ack},wrong_target,delayed_load.report(1)));
    CHECK(delayed_load.cancel(current.ticket)&&delayed_load.report(1).accepted==1&&
        delayed_load.report(1).local==rv::Choice::pending&&!delayed_load.consume(current.ticket,at));
    CHECK(rv::matches_prompt({current.ticket,ack},answer_packet,delayed_load.report(2)));
    answer_packet.state.accepted=1;CHECK(rv::wire::encode(answer_packet).empty());
    namespace rs=remote_native_sleep;
    rs::Frame sleep_packet{rs::Op::state,saved,token,8,1,ack,{31,8,ns::Vote::pending}};sleep_packet.tag.fill(0x5a);
    const auto signed_sleep=rs::wire::encode(sleep_packet);const auto decoded_sleep=rs::wire::decode(signed_sleep.data(),signed_sleep.size());
    CHECK(decoded_sleep&&decoded_sleep->state==sleep_packet.state&&decoded_sleep->op==rs::Op::state);
    CHECK(rs::wire::prefix(signed_sleep.data(),signed_sleep.size())&&!rv::wire::prefix(signed_sleep.data(),signed_sleep.size()));
    for(std::size_t n=0;n<signed_sleep.size();++n)CHECK(!rs::wire::decode(signed_sleep.data(),n));
    auto sleep_answer=sleep_packet;sleep_answer.op=rs::Op::answer;sleep_answer.state.vote=ns::Vote::consented;
    const auto signed_sleep_answer=rs::wire::encode(sleep_answer);CHECK(rs::wire::decode(signed_sleep_answer.data(),signed_sleep_answer.size()));
    CHECK(rs::advances(sleep_packet.state,sleep_answer.state)&&!rs::advances(sleep_answer.state,sleep_packet.state));
    // A reply in flight over cancellation is harmless, but only inside the
    // acknowledgement range of this advertised ballot and live native owner.
    const rs::Prompt first_sleep{31,ack};
    const ns::State closed{31,8,ns::Vote::cancelled};
    auto late=sleep_answer;late.ack=received.ack;
    CHECK(rs::cancelled_reply(first_sleep,late,closed,renewed));
    CHECK(!rs::cancelled_reply(first_sleep,late,sleep_packet.state,renewed));
    CHECK(!rs::cancelled_reply(first_sleep,late,{32,8,ns::Vote::cancelled},renewed));
    CHECK(!rs::cancelled_reply(first_sleep,late,{31,6,ns::Vote::cancelled},renewed));
    CHECK(!rs::cancelled_reply({30,ack},late,closed,renewed));
    CHECK(!rs::cancelled_reply({31,renewed},late,closed,renewed));
    CHECK(!rs::cancelled_reply(first_sleep,late,closed,ack));
    CHECK(rs::matches_prompt(first_sleep,late,sleep_packet.state));
    CHECK(rs::matches_prompt(first_sleep,late,closed));
    CHECK(!rs::matches_prompt(first_sleep,late,{31,6,ns::Vote::pending}));
    CHECK(!rs::matches_prompt(first_sleep,late,{31,8,ns::Vote::consented}));
    CHECK(!rs::matches_prompt(first_sleep,late,{31,8,ns::Vote::committed}));
    CHECK(!rs::matches_prompt({31,renewed},late,sleep_packet.state));
    auto other_role=renewed;++other_role.solved.role;
    CHECK(!rs::cancelled_reply(first_sleep,late,closed,other_role));
    sleep_answer.state.vote=ns::Vote::executing;CHECK(rs::wire::encode(sleep_answer).empty());
    sleep_answer.state.vote=ns::Vote::consented;sleep_answer.state.hours=25;CHECK(rs::wire::encode(sleep_answer).empty());
    sleep_answer.state.hours=8;sleep_answer.native=saved;CHECK(rs::wire::encode(sleep_answer).empty());
    CHECK(!rs::advances({31,8,ns::Vote::committed},{32,8,ns::Vote::consented}));
    return 0;
}
