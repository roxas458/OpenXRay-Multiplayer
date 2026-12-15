#include "oxrmp/protocol.hpp"
using namespace oxrmp;
int main() {
    NativeItemRegistry registry;
    NativeItemMirror mirror;
    auto first=registry.observe(12,101,20,NativeLocation::host_inventory,900);
    if(!first || !mirror.apply(*first) || mirror.apply(*first)) return 1;
    if(registry.observe(12,101,20,NativeLocation::host_inventory,900)) return 2;
    auto drop=registry.observe(12,101,20,NativeLocation::ground,800);
    if(!drop || drop->token!=first->token || drop->revision!=2 || !mirror.apply(*drop)) return 3;
    if(registry.observe(12,102,20,NativeLocation::ground,800)) return 4;
    auto dead=registry.retire(12);
    if(!dead || dead->location!=NativeLocation::unavailable || !mirror.apply(*dead)) return 5;
    auto new_item=registry.observe(12,102,20,NativeLocation::ground,800);
    if(!new_item || new_item->token==first->token || new_item->revision!=1 || !mirror.apply(*new_item)) return 6;
    if(mirror.apply(*drop)) return 7;
    Message m{Kind::native_item,1}; m.native=*new_item;
    auto b=encode(m); auto d=decode(b.data(),b.size());
    if(b.size()!=43 || !d || d->native.condition!=800 || d->native.identity!=102) return 8;
    for(std::size_t n=0;n<b.size();++n) if(decode(b.data(),n)) return 9;
    b[40]=255; if(decode(b.data(),b.size())) return 10;
    m.id=2; if(!encode(m).empty()) return 11;
    for(unsigned n=0;n<126;++n) if(!registry.observe(static_cast<std::uint16_t>(100+n),1000+n,20,NativeLocation::ground,1000)) return 12;
    if(registry.observe(500,500,20,NativeLocation::ground,1000)) return 13;
    return 0;
}
