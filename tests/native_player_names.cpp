#include "oxrmp/native_player_names.hpp"
#include <iostream>
using namespace oxrmp;namespace np=native_player_names;namespace nr=native_guest_role;namespace ng=native_guest_actor;
using namespace std::chrono;
#define CHECK(x) do{if(!(x)){std::cerr<<"native name line "<<__LINE__<<": " #x "\n";return 1;}}while(false)
int main(){
    const bootstrap::Token token{44,71,2,7};
    const ng::View own{{17,91,{{100,0,-200},9000,750},3000,3,token,{5,17},5},16,3};
    const ng::GameClock clock{63499708800000ULL,63499709123456ULL,63499709567890ULL,10.0f,9.5f,91725,-1,1,1,3,false};
    const ng::GameView game{ng::game_identity(own),token,16,5,3,4,clock};
    const auto scope=nr::scope(own,game);CHECK(scope);
    nr::Frame ack{nr::Op::acknowledge,*scope,1,{77,12}};
    np::Frame request{ack,np::Op::subscribe,1,0,"Лис",{}};
    np::Frame snapshot{ack,np::Op::snapshot,1,1,"Лис",{{0,100,"Хост"},{17,200,"Ворон"}}};
    auto bytes=np::wire::encode(snapshot);CHECK(!bytes.empty()&&bytes.size()<=np::wire::limit);
    const auto decoded=np::wire::decode(bytes.data(),bytes.size());
    CHECK(decoded&&decoded->rows==snapshot.rows&&decoded->nickname==request.nickname);
    for(std::size_t n=0;n<bytes.size();++n)CHECK(!np::wire::decode(bytes.data(),n));
    auto invalid=snapshot;invalid.rows[1].visual=ack.scope.grant;CHECK(!np::valid(invalid));
    invalid=snapshot;invalid.rows[1].visual=0;CHECK(!np::valid(invalid));
    invalid=snapshot;invalid.rows[0].nickname="%c[red]";CHECK(!np::valid(invalid));
    invalid=snapshot;invalid.rows[0].nickname="P12";CHECK(!np::valid(invalid));
    invalid=request;invalid.rows=snapshot.rows;CHECK(!np::valid(invalid)); // client never specifies other body/id
    invalid=request;invalid.nickname=std::string(49,'X');CHECK(!np::valid(invalid));
    const auto time=np::Clock::time_point{}+seconds(10);np::Mirror mirror;
    auto wrong=snapshot;++wrong.ack.scope.identity.birth;
    CHECK(!mirror.apply(request,ack,wrong,time)&&!mirror.confirmed(request));
    CHECK(mirror.apply(request,ack,snapshot,time)&&mirror.confirmed(request));
    const auto current=mirror.fresh(request,ack,time);const auto* host=np::match(current,0,100);const auto* companion=np::match(current,17,200);
    CHECK(host&&companion&&host->nickname=="Хост"&&companion->nickname=="Ворон");
    CHECK(!np::match(current,17,100)&&!np::match(current,16,200));
    CHECK(!mirror.apply(request,ack,snapshot,time+milliseconds(100)));
    CHECK(!mirror.fresh(request,ack,time+np::ttl)&&mirror.confirmed(request)); // no retry for mere TTL
    auto rename=request;++rename.proposal;rename.nickname="Новый Лис";
    CHECK(!mirror.fresh(rename,ack,time)&&!mirror.confirmed(rename));
    snapshot.sequence=2;
    CHECK(!mirror.apply(rename,ack,snapshot,time+milliseconds(200)));
    snapshot.proposal=rename.proposal;snapshot.nickname=rename.nickname;snapshot.rows.clear();
    auto retained=ack;retained.op=nr::Op::grant;++retained.sequence;++retained.solved.step;
    CHECK(mirror.apply(rename,retained,snapshot,time+milliseconds(200))&&mirror.confirmed(rename));
    CHECK(!mirror.fresh(rename,retained,time+milliseconds(200))); // actual ACK required at use
    retained.op=nr::Op::acknowledge;
    CHECK(mirror.fresh(rename,retained,time+milliseconds(200))->rows.empty());
    ++snapshot.sequence;CHECK(!mirror.apply(rename,retained,snapshot,time)); // no clock rewind
    ++retained.scope.grant;CHECK(!mirror.fresh(rename,retained,time+milliseconds(200))); // successor role
    return 0;
}
