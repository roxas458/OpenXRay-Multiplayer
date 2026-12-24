#include "prepared_guest_world_order.hpp"
#include <stdexcept>
#include <iostream>
#include <vector>
using namespace oxrmp::guest_world;
#define CHECK(x) do{if(!(x))throw std::runtime_error(std::string("world proof order line ")+std::to_string(__LINE__)+": " #x);}while(false)
struct Resources {std::vector<int> order;bool actor=true,game=true,world=false;};
struct Actor {Resources& state;void clear()noexcept{state.order.push_back(3);state.actor=false;}};
struct Game {Resources& state;void clear()noexcept{state.order.push_back(4);state.game=false;}};
struct World {Resources& state;bool allowed=true,valid=true;bool open(){state.order.push_back(1);return allowed&&(state.world=true);}bool current(){return state.world&&valid;}bool close()noexcept{state.order.push_back(5);bool closed=state.world&&!state.actor&&!state.game;state.world=false;return closed;}};
int main()try{
    auto verify=[](bool opened,bool exact,bool after,bool throws){
        Resources r;Actor actor{r};Game game{r};World world{r,opened,exact};
        r.order.reserve(5);
        const bool ok=prove(world,actor,game,[&]{r.order.push_back(2);if(throws)throw std::runtime_error("receipt lost");return after;});
        CHECK(ok==(opened&&exact&&after&&!throws));
        if(!opened){CHECK(r.order==std::vector<int>{1}&&r.actor&&r.game&&!r.world);return;}
        CHECK(!r.actor&&!r.game&&!r.world);
        CHECK(r.order==(exact?std::vector<int>{1,2,3,4,5}:std::vector<int>{1,3,4,5}));
    };
    verify(false,true,true,false);verify(true,true,true,false);verify(true,false,true,false);
    verify(true,true,false,false);verify(true,true,true,true);
    std::cout<<"quiescent world one-shot order: receipt checked while actual lease held, actor then Game then world on success/failure\n";
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
