#pragma once
#include <cstdlib>

namespace oxrmp::guest_world {
// This synchronous local owner transaction is deliberately one-shot. No
// actor/Game becomes installed, no native solver frame, no later owner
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

// Nested synchronous body ownership while the actual world is held. A
// successful body acquisition always retires that body before its CActor,
// Game and solver owner, even if the exact host receipt changes or throws.
template<class Open,class Verify,class Close>
bool prove_body(Open&& open,Verify&& verify,Close&& close){
    if(!open())return false;
    bool passed=false;
    try{passed=verify();}catch(...){passed=false;}
    if(!close())std::abort();
    return passed;
}
}
