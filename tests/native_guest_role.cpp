#include "oxrmp/native_guest_role.hpp"
#include <cassert>
#include <iostream>
using namespace oxrmp;
namespace nr=native_guest_role;
namespace ng=native_guest_actor;
#define CHECK(x) do{if(!(x))return __LINE__;}while(false)
int main(){
    const bootstrap::Token token{44,71,2,7};
    const ng::View actor{{17,91,{{100,0,-200},9000,750},3000,3,token,{5,17},5},16,3};
    const ng::GameClock clock{63499708800000ULL,63499709123456ULL,63499709567890ULL,10.0f,9.5f,91725,-1,1,1,3,false};
    const ng::GameView game{ng::game_identity(actor),token,16,5,3,4,clock};
    auto own=nr::scope(actor,game);CHECK(own&&nr::matches(actor,game,*own));
    nr::Frame request{nr::Op::request,*own,0,{}};
    CHECK(nr::valid(request)&&nr::wire::decode(nr::wire::encode(request).data(),nr::wire::size));
    auto bad=request;bad.sequence=1;CHECK(!nr::valid(bad));bad=request;bad.scope.identity.id=0;CHECK(!nr::valid(bad));
    nr::Frame grant{nr::Op::grant,*own,1,{77,12}};
    auto bytes=nr::wire::encode(grant);CHECK(bytes.size()==nr::wire::size&&nr::wire::decode(bytes.data(),bytes.size()));
    CHECK(!nr::wire::decode(bytes.data(),bytes.size()-1));bytes.push_back(0);CHECK(!nr::wire::decode(bytes.data(),bytes.size()));
    nr::Mirror mirror;CHECK(!mirror.apply(*own,request)&&mirror.apply(*own,grant)&&mirror.view());
    CHECK(!mirror.apply(*own,grant));
    auto next=grant;++next.sequence;++next.solved.step;CHECK(mirror.apply(*own,next));
    auto changed=next;++changed.sequence;++changed.solved.role;CHECK(!mirror.apply(*own,changed));
    changed=next;++changed.sequence;--changed.solved.step;CHECK(!mirror.apply(*own,changed));
    changed=next;++changed.scope.identity.birth;++changed.sequence;CHECK(!mirror.apply(*own,changed));
    changed=next;++changed.scope.game_sequence;++changed.sequence;CHECK(!mirror.apply(*own,changed));
    auto retired=next;++retired.sequence;retired.op=nr::Op::withdraw;CHECK(mirror.apply(*own,retired)&&!mirror.view());
    ++next.sequence;++next.sequence;CHECK(!mirror.apply(*own,next));
    nr::Mirror expiry;CHECK(expiry.apply(*own,grant));expiry.expire();CHECK(!expiry.apply(*own,next)&&!expiry.view());
    lifetime::Owner scene,body,game_owner,link;nr::LocalSource source{scene.mark(),body.mark(),game_owner.mark(),link.mark()};
    CHECK(source.alive());lifetime::Owner other;CHECK(!source.same(nr::LocalSource{scene.mark(),body.mark(),other.mark(),link.mark()}));
    body.retire();CHECK(!source.alive());
    std::cout<<"exact active native role wire, host solved-step monotonicity and irrevocable local resource loss\n";
}
