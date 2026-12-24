#pragma once
#include <cstdlib>

namespace oxrmp::guest_world {
// This synchronous local owner transaction is deliberately one-shot. No
// actor/Game becomes installed, no frame or body activation, no later owner
// inherits the native solver. The actual native wrapper validates map/lease.
// A successful open must ALWAYS close actor and Game resources first, even
// when the fresh host or local map proof disappears during initialization.
// There must not be a fall-through into stock world cleanup with a foreign
// or nonempty native solver; failure to close exact owned world is fatal.
template<class World,class Actor,class Game,class Verify>
bool prove(World& world,Actor& actor,Game& game,Verify&& verify){
    if(!world.open())return false;
    bool passed=false;
    try{passed=world.current()&&verify()&&world.current();}catch(...){passed=false;}
    actor.clear();
    game.clear();
    if(!world.close())std::abort();
    return passed;
}
}
