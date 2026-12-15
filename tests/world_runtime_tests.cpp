#include "oxrmp/world_runtime.hpp"
using namespace oxrmp;
int main() {
    WorldRuntime host;
    if(!host.add(42,ObjectKind::door,{0,0,0}) || host.add(42,ObjectKind::container,{0,0,0})) return 1;
    Pose pose; pose.sequence=1; pose.look={0,0,1000}; pose.position={301,0,0};
    Interaction req{1,42,1,ObjectAction::open};
    if(host.apply(req,pose)!=InteractionResult::invalid) return 2;
    pose.position={300,0,0};
    if(host.apply(req,pose)!=InteractionResult::applied || host.apply(req,pose)!=InteractionResult::stale) return 3;
    WorldMirror mirror; auto snapshot=host.snapshot(42);
    if(!snapshot || !mirror.apply(*snapshot) || mirror.apply(*snapshot)) return 4;
    if(mirror.get(42)->revision!=2 || !mirror.get(42)->open) return 5;
    req.revision=2; req.action=ObjectAction::close; pose.health=0;
    if(host.apply(req,pose)!=InteractionResult::invalid) return 6;
    pose.health=1000;
    if(host.apply(req,pose)!=InteractionResult::applied || !mirror.apply(*host.snapshot(42)) || mirror.apply(*snapshot)) return 7;
    if(mirror.get(42)->open || mirror.get(42)->revision!=3) return 8;
    if(!host.add(43,ObjectKind::container,{0,0,0},false,true,false)) return 9;
    req={2,43,1,ObjectAction::open};
    if(host.apply(req,pose)!=InteractionResult::invalid || host.snapshot(43)->state.revision!=1) return 10;
    if(host.observe(43,true,false)!=InteractionResult::applied || host.observe(43,true,false)!=InteractionResult::unchanged) return 11;
    if(host.snapshot(43)->state.revision!=2 || !host.snapshot(43)->state.open || host.snapshot(43)->state.locked) return 12;
    if(host.observe(42,true,false)!=InteractionResult::invalid) return 13;
    return 0;
}
