#include "prepared_guest_world_order.hpp"
#include <stdexcept>
#include <string>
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
    auto body_order=[](bool opened,bool exact,bool throws){
        Resources r;Actor actor{r};Game game{r};World world{r,true,true};
        bool body=false;
        r.order.reserve(9);
        const bool ok=prove(world,actor,game,[&]{
            return prove_body([&]{r.order.push_back(6);body=opened;return opened;},
                              [&]{r.order.push_back(7);CHECK(body&&r.actor&&r.game&&r.world);if(throws)throw std::runtime_error("host moved");return exact;},
                              [&]{r.order.push_back(8);const bool held=body&&r.actor&&r.game&&r.world;body=false;return held;});
        });
        CHECK(ok==(opened&&exact&&!throws)&&!body&&!r.actor&&!r.game&&!r.world);
        CHECK(r.order==(opened?std::vector<int>{1,6,7,8,3,4,5}:std::vector<int>{1,6,3,4,5}));
    };
    body_order(true,true,false);body_order(true,false,false);body_order(true,true,true);body_order(false,true,false);
    std::cout<<"quiescent world one-shot order: receipt checked while actual lease held, actor then Game then world on success/failure\n";
    return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}
