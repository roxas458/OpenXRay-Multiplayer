#include "resident_book.hpp"
#include "oxrmp/companion_input_wire.hpp"
#include <iostream>
using namespace oxrmp;
#define CHECK(x) do{if(!(x)){std::cerr<<"resident control "<<__LINE__<<": " #x "\n";return 1;}}while(false)
struct Body{};
int main(){
    lifetime::Owner socket1,socket2;resident::Book<Body> book;
    int server,scene,story;resident::Domain d{&server,&scene,&story,1,1};
    resident::Links ls;ls.world=1;ls.size=2;ls.members[0]={2,socket1.mark()};ls.members[1]={3,socket2.mark()};
    CHECK(!book.control_lease(2));CHECK(book.sync(d,ls,[]{return std::make_unique<Body>();})==2);
    auto a=book.control_lease(2),b=book.control_lease(3);
    CHECK(a&&b&&a->alive()&&b->alive()&&a->peer()==2&&b->peer()==3&&!a->same_lifetime(*b));
    CHECK(book.control_lease(2)->same_lifetime(*a));
    ls.size=1;CHECK(book.sync(d,ls,[]{return std::make_unique<Body>();})==1&&a->alive()&&!b->alive());
    socket1.retire();CHECK(!a->alive()&&!book.control_lease(2));book.clear();
    using namespace companion_input;
    const BodyPose pose{{-1250,3500,100},-18000,999};
    const Packet frame{Op::feedback,{{77,9,1},2},7,{},pose};
    auto bytes=wire::encode(frame);auto parsed=wire::decode(bytes.data(),bytes.size());
    CHECK(bytes.size()==48&&parsed&&parsed->op==Op::feedback&&parsed->permit==frame.permit&&parsed->seq==7&&parsed->body==pose);
    for(std::size_t n=0;n<bytes.size();++n)CHECK(!wire::decode(bytes.data(),n));
    auto bad=frame;bad.body.health=0;CHECK(wire::encode(bad).empty());bad=frame;bad.body.position[0]=10000001;CHECK(wire::encode(bad).empty());
    bad=frame;bad.axes.forward=1;CHECK(wire::encode(bad).empty());bad=frame;bad.op=Op::move;CHECK(wire::encode(bad).empty());
    std::cout<<"resident body/socket lifetime and bounded host feedback codec\n";
}
