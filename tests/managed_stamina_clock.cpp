#include "managed_stamina.hpp"
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include <cmath>
int main(){
    oxrmp::managed_stamina::Clock clock;
    assert(!clock.advance(1,1000,10,false));
    assert(!clock.advance(2,1100,10,true)); // pre-ACK interval not banked
    auto dt=clock.advance(3,1200,10,true);assert(dt&&std::abs(*dt-.1f)<.00001f);
    assert(!clock.advance(3,1300,10,true)); // duplicate physical step does not reset or add time
    dt=clock.advance(4,1400,10,true);assert(dt&&std::abs(*dt-.2f)<.00001f);
    assert(!clock.advance(5,1500,10,false));assert(!clock.advance(6,1600,10,true));
    assert(!clock.advance(7,40000,10,true)); // no catch-up from sleep/travel
    dt=clock.advance(8,40100,10,true);assert(dt&&std::abs(*dt-.1f)<.00001f);
    assert(!clock.advance(9,39000,10,true));assert(!clock.advance(10,39000,10,true));
    assert(!clock.advance(11,40000,0.f,true));
    assert(!clock.advance(12,40100,10.f,true)); // no carry from invalid prior factor
    dt=clock.advance(13,40200,10.f,true);assert(dt);
    clock.gap(); // no new physics step during gap; still discard banked time
    assert(!clock.advance(13,40250,10.f,true));
    assert(!clock.advance(14,40300,10.f,true));
    dt=clock.advance(15,40400,10.f,true);assert(dt&&std::abs(*dt-.1f)<.00001f);
}
