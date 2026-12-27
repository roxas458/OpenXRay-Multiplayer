#include "oxrmp/native_party_sleep.hpp"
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
    return 0;
}
