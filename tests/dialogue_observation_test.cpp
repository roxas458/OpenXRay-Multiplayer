#include "oxrmp/protocol.hpp"
#include <iostream>
using namespace oxrmp;
#define CHECK(v) do{if(!(v)){std::cerr<<"failed: "<<#v<<" line "<<__LINE__<<"\n";return 1;}}while(false)
int main(){
 Message m{Kind::dialogue_observation,2};m.observation={7,19,"Sultan","Who sent you?"};auto b=encode(m);
 auto d=decode(b.data(),b.size());CHECK(d&&d->id==2&&d->observation.sequence==7&&d->observation.label=="Who sent you?");
 for(std::size_t n=0;n<b.size();++n)CHECK(!decode(b.data(),n));
 b.push_back(1);CHECK(!decode(b.data(),b.size()));
 m.observation.level=0;CHECK(encode(m).empty());m.observation.level=1;
 m.observation.label="false\nlabel";CHECK(encode(m).empty());m.observation.label.assign(193,'a');CHECK(encode(m).empty());
 m.observation.label="answer";m.id=0;CHECK(encode(m).empty());
 return 0;
}
