#include "oxrmp/actor_bounds.hpp"
#include "oxrmp/equipment.hpp"
#include <limits>
using namespace oxrmp;
int main() {
    auto a=bounds_for({0,0,0},Motion::idle);
    auto b=bounds_for({0.5f,0,0},Motion::idle);
    if(!a.overlaps(b)||!b.overlaps(a)) return 1;
    b.feet[0]=0.8f; if(a.overlaps(b)) return 2;
    b.feet={0,1.3f,0}; if(!a.overlaps(b)) return 3;
    a=bounds_for({0,0,0},Motion::crouch_idle);
    if(a.overlaps(b)) return 4;
    b.feet[0]=std::numeric_limits<float>::quiet_NaN();
    if(a.overlaps(b)) return 5;
    if(!section_id("example_outfit") || section_id("Example_Outfit")!=section_id("example_outfit")
       || section_id("../x") || section_id("") || section_id("a b")) return 6;
    return 0;
}
