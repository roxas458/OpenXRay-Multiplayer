#include "dropin_lineage.hpp"
#include <vector>
#include <iostream>
using namespace oxrmp::dropin_lineage;
using Bytes=std::vector<std::uint8_t>;
void put(Bytes& b,std::uint32_t n){for(int i=0;i<4;++i){b.push_back(static_cast<std::uint8_t>(n));n>>=8;}}
void tlv(Bytes& b,std::uint32_t t,Payload data){put(b,t);put(b,static_cast<std::uint32_t>(data.size()));b.insert(b.end(),data.begin(),data.end());}
#define CHECK(x) do{if(!(x)){std::cerr<<"lineage failure "<<__LINE__<<'\n';return 1;}}while(false)
int main(){
    Guid a{11,22},b{11,23};Bytes naked;
    put(naked,0);put(naked,4);put(naked,7);
    State unknown{};CHECK(!bind(unknown,a,true,[]{return true;}));
    auto plain=inspect(naked.data(),naked.size());CHECK(plain.kind==Kind::unmarked);
    bool claimed=false;auto claim=[&]{if(claimed)return false;claimed=true;return true;};
    CHECK(!bind(plain,a,false,claim)&&!claimed);
    CHECK(bind(plain,a,true,claim)==a&&claimed);CHECK(bind(plain,a,false,claim)==a);
    CHECK(!bind(plain,b,true,claim));auto other_world=inspect(naked.data(),naked.size());
    CHECK(!bind(other_world,a,true,claim)); // same install, even same map, different unmarked save
    Bytes tagged=naked;tlv(tagged,tag,encode(a));auto restored=inspect(tagged.data(),tagged.size());
    CHECK(restored.kind==Kind::marked&&restored.id==a&&bind(restored,a,false,claim)==a);
    auto bad=tagged;tlv(bad,tag,encode(a));CHECK(inspect(bad.data(),bad.size()).kind==Kind::broken);
    bad=tagged;bad.pop_back();CHECK(inspect(bad.data(),bad.size()).kind==Kind::broken);
    bad=naked;tlv(bad,tag|0x80000000u,encode(a));CHECK(inspect(bad.data(),bad.size()).kind==Kind::broken);
    bad=naked;tlv(bad,tag,encode({}));CHECK(inspect(bad.data(),bad.size()).kind==Kind::broken);
    std::cout<<"immutable campaign lineage: one-time enrollment, stock TLV + strict reload and mismatch isolation\n";
}
