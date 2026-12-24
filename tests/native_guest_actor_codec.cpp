#include "oxrmp/native_guest_actor.hpp"
#include <iostream>
#include <stdexcept>
using namespace oxrmp;
namespace ng=native_guest_actor;
#define CHECK(b) do{if(!(b))throw std::runtime_error(std::string("native guest descriptor line ")+std::to_string(__LINE__)+": " #b);}while(false)
int main()try{
    static_assert(!std::is_default_constructible_v<ng::Evidence>);
    static_assert(!std::is_constructible_v<ng::Evidence,ng::Observation>);
    const bootstrap::Token token{44,71,2,7};const personal::Guid member{91,30};
    const ng::Observation row{17,91,{{-300,200,101},9000,1000},-500,3,token,member,5};
    ng::Frame frame{token,16,5,1,row};
    const auto bytes=ng::wire::encode(frame);CHECK(bytes.size()==ng::wire::header+ng::wire::row_size);
    const auto copy=ng::wire::decode(bytes.data(),bytes.size());CHECK(copy&&copy->row&&ng::same_identity(row,*copy->row)&&copy->row->body==row.body&&copy->row->pitch==-500);
    for(std::size_t n=0;n<bytes.size();++n)CHECK(!ng::wire::decode(bytes.data(),n));
    auto bad=frame;bad.row->offer.serial++;CHECK(ng::wire::encode(bad).empty());
    bad=frame;bad.row->id=UINT16_MAX;CHECK(ng::wire::encode(bad).empty());
    bad=frame;bad.row->birth=0;CHECK(ng::wire::encode(bad).empty());
    bad=frame;bad.row->native_client=0;CHECK(ng::wire::encode(bad).empty());
    bad=frame;bad.row->member={};CHECK(ng::wire::encode(bad).empty());
    bad=frame;bad.row->pitch=9000;CHECK(ng::wire::encode(bad).empty());
    bad=frame;bad.row->body.health=0;CHECK(ng::wire::encode(bad).empty());
    bad=frame;bad.grant=0;CHECK(ng::wire::encode(bad).empty());
    ng::Mirror mirror;
    CHECK(!mirror.apply(token,17,5,member,frame)&&!mirror.apply(token,16,7,member,frame)&&!mirror.apply(token,16,5,{91,31},frame));
    CHECK(mirror.apply(token,16,5,member,frame)&&!mirror.apply(token,16,5,member,frame));
    bad=frame;bad.sequence=2;bad.grant=17;CHECK(!mirror.apply(token,17,5,member,bad));
    bad=frame;bad.sequence=2;bad.row->native_client++;CHECK(!mirror.apply(token,16,5,member,bad));
    bad=frame;bad.sequence=2;bad.row->birth++;CHECK(!mirror.apply(token,16,5,member,bad));
    bad=frame;bad.sequence=2;bad.row->id++;CHECK(!mirror.apply(token,16,5,member,bad));
    auto move=frame;move.sequence=2;move.row->body.position[0]=100;CHECK(mirror.apply(token,16,5,member,move));
    CHECK(mirror.view()&&mirror.view()->row&&mirror.view()->row->body.position[0]==100);
    ng::Frame withdraw{token,16,5,3,{}};auto stop=ng::wire::encode(withdraw);
    CHECK(stop.size()==ng::wire::header&&ng::wire::decode(stop.data(),stop.size())&&mirror.apply(token,16,5,member,withdraw));
    CHECK(!mirror.view());move.sequence=4;CHECK(!mirror.apply(token,16,5,member,move)); // same grant does not revive
    ng::Mirror expired;CHECK(expired.apply(token,16,5,member,frame));expired.expire();
    CHECK(!expired.view()&&!expired.apply(token,16,5,member,move));
    std::cout<<"bounded native guest own-row codec and immutable grant identity OK\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
