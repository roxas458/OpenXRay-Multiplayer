#include "oxrmp/replica.hpp"
#include <iostream>
using namespace oxrmp;
#define CHECK(v) do{if(!(v)){std::cerr<<"v15 failure "<<__LINE__<<'\n';return 1;}}while(false)
int main(){
 CHECK(wire_version==15);
 Message m{Kind::identity_request,2};m.identity={"\xd0\xa2\xd0\xb8\xd0\xbc\xd1\x83\xd1\x80_1",42};auto b=encode(m);auto z=decode(b.data(),b.size());
 CHECK(z&&z->identity.nickname==m.identity.nickname&&z->identity.faction==42);
 for(std::size_t n=0;n<b.size();++n)CHECK(!decode(b.data(),n));
 for(const auto& v:{" P3","P3","p78","a  b","A%c[1]","N\n","\xc0\xaf","\xe2\x80\xae","\xd0\x98\xd0\xb2\xd0\xb0\xd0\xbd!"})CHECK(!valid_nickname(v));
 CHECK(valid_nickname("\xd0\x81\xd0\xb6-\xd0\xaf")&&valid_nickname("")&&!valid_nickname(std::string(25,'a')));
 m.kind=Kind::pose;m.pose.sequence=1;m.pose.look={0,0,1000};m.pose.equipment[0]=42;m.pose.equipment[3]=43;
 m.pose.detail={OutfitState::equipped,2,true,44,true,true,45};
 b=encode(m);z=decode(b.data(),b.size());CHECK(z&&z->pose.detail==m.pose.detail);
 auto bad=b;bad[85]|=0x80;CHECK(!decode(bad.data(),bad.size()));bad=b;bad[86]|=0x80;CHECK(!decode(bad.data(),bad.size()));
 Replicas r;r.apply({Kind::joined,2},1.);r.apply({Kind::ready,2},1.);
 CHECK(r.apply(m,1.)&&r.sample(2,1.)->detail==m.pose.detail);
 m.pose.sequence++;m.pose.capture_ms=50;m.pose.equipment[0]=m.pose.equipment[3]=0;m.pose.detail={OutfitState::unequipped,0,false,0,false,false};
 CHECK(r.apply(m,1.05)&&r.sample(2,1.05)->detail==m.pose.detail);
 m.pose.detail.detector_active=true;CHECK(encode(m).empty());m.pose.detail.detector_active=false;
 m.pose.detail.outfit=OutfitState::equipped;CHECK(encode(m).empty());m.pose.detail.outfit=OutfitState::unknown;
 m.pose.detail.addons=2;CHECK(encode(m).empty());
 std::cout<<"v15 cosmetic state tri-state, attachments, detector, light, nickname codec passed\n";
}
