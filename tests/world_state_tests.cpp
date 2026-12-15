#include "oxrmp/world_state.hpp"
using namespace oxrmp;
int main() {
    WorldState world;
    if(world.add(0,ObjectKind::door) || !world.add(1,ObjectKind::door) || world.add(1,ObjectKind::container)) return 1;
    if(world.apply(1,1,ObjectAction::open)!=InteractionResult::applied) return 2;
    auto door=world.get(1); if(!door || !door->open || door->revision!=2) return 3;
    if(world.apply(1,1,ObjectAction::close)!=InteractionResult::stale) return 4;
    if(world.apply(1,2,ObjectAction::open)!=InteractionResult::unchanged) return 5;
    if(world.apply(1,2,ObjectAction::close)!=InteractionResult::applied) return 6;
    if(!world.add(2,ObjectKind::container,false,true) || world.apply(2,1,ObjectAction::open)!=InteractionResult::locked) return 7;
    if(world.apply(99,1,ObjectAction::open)!=InteractionResult::unknown) return 8;
    if(world.apply(1,3,static_cast<ObjectAction>(255))!=InteractionResult::invalid) return 9;
    world.clear(); if(world.get(1) || world.get(2)) return 10;
    return 0;
}
