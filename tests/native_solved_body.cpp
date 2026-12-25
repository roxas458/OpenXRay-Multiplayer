#include "oxrmp/native_solved_body.hpp"
#include <iostream>
using namespace oxrmp;
namespace ns=native_solved_body;namespace nr=native_guest_role;namespace ng=native_guest_actor;
#define CHECK(x) do{if(!(x)){std::cerr<<"solved body line "<<__LINE__<<": " #x "\n";return 1;}}while(false)
int main(){
    const bootstrap::Token token{44,71,2,7};
    const ng::View actor{{17,91,{{100,0,-200},9000,750},3000,3,token,{5,17},5},16,3};
    const ng::GameClock clock{63499708800000ULL,63499709123456ULL,63499709567890ULL,10.0f,9.5f,91725,-1,1,1,3,false};
    const ng::GameView game{ng::game_identity(actor),token,16,5,3,4,clock};const auto own=*nr::scope(actor,game);
    const ns::Sample solved{actor.body,actor.pitch,{.7f,1.6f,.7f},.35f,{0,0,0},22,.02f,.44,ns::Stance::standing,false,false,true,false,true};
    CHECK(ns::valid(solved,22));
    ns::Frame f{ns::Op::snapshot,own,1,{77,22},solved};CHECK(ns::valid(f)&&ns::matches(actor,game,f));
    auto bytes=ns::wire::encode(f);CHECK(bytes.size()==ns::wire::size&&ns::wire::decode(bytes.data(),bytes.size()));
    CHECK(!ns::wire::decode(bytes.data(),bytes.size()-1));bytes.push_back(0);CHECK(!ns::wire::decode(bytes.data(),bytes.size()));
    auto extended=f;extended.sample->path_distance=7.25;
    auto measured=ns::wire::encode(extended);auto decoded=ns::wire::decode(measured.data(),measured.size());
    CHECK(decoded&&decoded->sample&&decoded->sample->path_distance==extended.sample->path_distance&&measured.size()==ns::wire::size+8);
    CHECK(!ns::wire::decode(measured.data(),measured.size()-1));
    auto upgrade=ns::wire::encode({ns::Op::subscribe_path,own,0,{}, {}});
    CHECK(upgrade.size()==nr::wire::size&&ns::wire::decode(upgrade.data(),upgrade.size())->op==ns::Op::subscribe_path);
    for(const double invalid:{-1.,std::numeric_limits<double>::quiet_NaN(),std::numeric_limits<double>::infinity()}){
        extended.sample->path_distance=invalid;CHECK(!ns::valid(extended));
    }
    auto bad=f;bad.sample->body.position[0]++;CHECK(!ns::matches(actor,game,bad));
    bad=f;bad.sample->dimensions[0]=.8f;bad.sample->dimensions[2]=.8f;CHECK(!ns::valid(bad));
    bad=f;bad.sample->body_step=21;CHECK(!ns::valid(bad)); // stale contact cannot be positive
    bad.sample->support_contact=false;CHECK(ns::valid(bad));
    bad=f;bad.sample->grounded=true;bad.sample->at_wall=true;CHECK(!ns::valid(bad));
    ns::Mirror mirror;CHECK(mirror.apply(own,f)&&mirror.view());CHECK(!mirror.apply(own,f));
    auto next=f;++next.sequence;++next.solved.step;++next.sample->body_step;next.sample->elapsed_seconds+=.02;next.sample->stance=ns::Stance::crouch;next.sample->dimensions[1]=1.f;
    CHECK(mirror.apply(own,next));bad=next;++bad.sequence;++bad.solved.role;CHECK(!mirror.apply(own,bad));
    auto withdraw=next;++withdraw.sequence;withdraw.op=ns::Op::withdraw;withdraw.sample.reset();CHECK(mirror.apply(own,withdraw)&&!mirror.view());
    ++next.sequence;++next.sequence;++next.solved.step;CHECK(!mirror.apply(own,next));
    auto req=ns::Frame{ns::Op::subscribe,own,0,{}, {}};CHECK(ns::valid(req)&&ns::wire::encode(req).size()==nr::wire::size);
    std::cout<<"OV8 exact actor+clock/role/actual solved stance, dimensions and fresh contact; no admission, no stale replay\n";
}
