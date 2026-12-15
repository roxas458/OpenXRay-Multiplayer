#include "oxrmp/world_binding.hpp"
using namespace oxrmp;
int main() {
    auto b=parse_bindings("zaton|door|test_door|physic_object|models/test;zaton|container|test_box|inventory_box|models/box");
    if(b.size()!=2 || !binding_id(b[0]) || binding_id(b[0])==binding_id(b[1])) return 1;
    auto c=b[0]; c.level="jupiter"; if(binding_id(c)==binding_id(b[0])) return 2;
    c=b[0]; c.reverse=true; if(binding_id(c)==binding_id(b[0])) return 3;
    if(!parse_bindings("zaton|door|x|s|v;zaton|container|x|s|v").empty()) return 4;
    if(!parse_bindings("zaton|door|x|s").empty() || !parse_bindings("zaton|bad|x|s|v").empty()) return 5;
    AppliedWorldRevision applied;
    if(!applied.needs(1,10,1)) return 6;
    applied.applied(1,10,1);
    if(applied.needs(1,10,1) || !applied.needs(1,10,2) || !applied.needs(1,11,1) || !applied.needs(2,10,1)) return 7;
    applied.clear(); if(!applied.needs(1,10,1)) return 8;
    return 0;
}
