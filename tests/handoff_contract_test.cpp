#include "oxrmp/handoff.hpp"
#include <cstddef>
using namespace oxrmp::handoff;
#define CHECK(x) do{if(!(x))return __LINE__;}while(false)
int main(){
    auto f=Facts{Section::medkit,true,true,true,false,false,false,false};
    Proof p{{16,1,1,Section::medkit,0x3f123456u,1,2,3},f,true,true};
    Contact c{7,18,1,2,true,true,true,true}; Ticket t{7,1,11,2};
    CHECK(proven(p) && can_meet(c) && section("supplies_bandage")==Section::unknown);
    for(int k=0;k<15;++k){auto b=p;switch(k){case 0:b.facts.quest=true;break;case 1:b.facts.script=true;break;
        case 2:b.facts.metadata_complete=false;break;case 3:b.facts.story=true;break;case 4:b.facts.special=true;break;
        case 5:b.facts.in_own_ruck=false;break;case 6:b.facts.type=Section::unknown;break;case 7:b.authoritative_instance=false;break;
        case 8:b.script_external_refs_audited=false;break;case 9:b.item.units=2;break;case 10:b.item.condition_bits=0x7fc00000;break;
        case 11:b.item.remaining_uses=4;break;case 12:b.item.token=0;break;case 13:b.item.type=Section::bandage;break;case 14:b.facts.trading_allowed=false;break;}
        Offers offers(7);CHECK(!offers.reserve(t,b,c,0));}
    Offers o(7);CHECK(o.reserve(t,p,c,100));CHECK(!o.reserve(t,p,c,100));
    auto t2=t;t2.sequence=12;CHECK(!o.reserve(t2,p,c,200));CHECK(!o.respond(t,3,true,p,c,300));
    CHECK(o.respond(t,2,true,p,c,300));CHECK(!o.respond(t,2,true,p,c,301));CHECK(!o.cancel(t,3));
    CHECK(o.cancel(t,1));CHECK(!o.reserve(t,p,c,400));CHECK(o.reserve(t2,p,c,400));
    for(unsigned i=0;i<10;++i){Offers x(7);CHECK(x.reserve(t,p,c,0));auto q=p;auto d=c;
        switch(i){case 0:q.item.condition_bits++;break;case 1:q.item.token++;break;case 2:q.item.revision++;break;
            case 3:q.item.remaining_uses--;break;case 4:d.fresh_poses=false;break;case 5:d.same_level=false;break;
            case 6:d.within_3m=false;break;case 7:d.level++;break;case 8:d.epoch++;break;case 9:q.facts.script=true;break;}
        CHECK(!x.respond(t,2,true,q,d,250) && !x.active());}
    o.expire(5500);CHECK(!o.active() && !o.respond(t2,2,true,p,c,5500));
    auto t3=t;t3.sequence=13;CHECK(o.reserve(t3,p,c,5600));o.leave(2);CHECK(!o.active() && !o.reserve(t3,p,c,5601));
    Offers reconnect(8);CHECK(!reconnect.reserve(t,p,c,0));
    Offers reject(7);CHECK(reject.reserve(t,p,c,0));CHECK(!reject.respond(t,2,false,p,c,100)&&!reject.active());
}
