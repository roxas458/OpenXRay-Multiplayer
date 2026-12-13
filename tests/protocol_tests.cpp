#include "oxrmp/protocol.hpp"
#include <iostream>
using namespace oxrmp;
int main() {
    Profile p{Game::call_of_pripyat,"openxray16","test",1};
    auto b=encode({Kind::hello,0,p});
    auto m=decode(b.data(),b.size());
    if(!m || m->profile.adapter!=p.adapter || m->profile.manifest!=p.manifest || m->profile.game!=p.game) return 1;
    for(std::size_t i=0;i<b.size();++i) if(decode(b.data(),i)) return 2;
    b.push_back(0); if(decode(b.data(),b.size())) return 3;
    b=encode({Kind::ready,0x1020304050607080ULL});
    m=decode(b.data(),b.size()); if(!m || m->id!=0x1020304050607080ULL) return 4;
    b[2]=0; if(decode(b.data(),b.size())) return 5;
    p.adapter=std::string(129,'x'); if(!encode({Kind::hello,0,p}).empty()) return 6;
    if(!encode({Kind::ready,0}).empty()) return 7;
    return 0;
}
