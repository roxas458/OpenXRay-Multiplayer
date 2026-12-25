#include "oxrmp/scene_motion.hpp"
#include <chrono>
#include <cstdio>

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "NPC scene lifetime line %d: %s\n", __LINE__, #x); return 1; } } while (false)

int main() {
    using namespace oxrmp;
    using namespace npc_scene;
    const bootstrap::Token token{44,71,2,7};
    const Row old{1,2,{0,0,0},0}, born{1+max_campaign_agents,2,{100,0,0},0};
    Mirror mirror;
    CHECK(mirror.apply(token,{token,1,1,0,{old}}));
    CHECK(mirror.apply(token,{token,2,1,0,{born}}));
    CHECK(mirror.apply(token,{token,3,0,0,{}}));
    CHECK(!mirror.apply(token,{token,4,1,0,{old}}));
    CHECK(mirror.view()->sequence==3 && mirror.view()->rows.empty());
    // Invalid first fragment cannot consume its generation or poison the next scan.
    CHECK(mirror.apply(token,{token,4,1,0,{born}}));
    // A dense snapshot's last page cannot create a fresh 1400ms display
    // window. Commit atomically, recording age from first arrival instead.
    using namespace std::chrono;
    const auto t=Clock::time_point{}+seconds(10);
    Mirror paged;
    Page start{token,1,page_size+1,0,{}};
    for(unsigned n=1;n<=page_size;++n)start.rows.push_back({n,2,{0,0,0},0});
    Page end{token,1,page_size+1,page_size,{{page_size+1,2,{0,0,0},0}}};
    CHECK(paged.apply(token,start,t) && !paged.fresh(t));
    CHECK(paged.apply(token,end,t+milliseconds(1250)));
    CHECK(paged.fresh(t+milliseconds(1399)) && !paged.fresh(t+milliseconds(1400)));
    start.sequence=end.sequence=2;
    CHECK(paged.apply(token,start,t+seconds(2)) && !paged.fresh(t+seconds(2)));
    CHECK(paged.apply(token,end,t+seconds(4)) && !paged.fresh(t+seconds(4)));
    CHECK(paged.apply(token,{token,3,1,0,{born}},t+seconds(4)) && paged.fresh(t+seconds(4)));
    // A replacement in an abandoned prefix was never published. It must not
    // retire the currently committed incarnation or poison later snapshots.
    start.sequence=4;
    for(auto& row:start.rows)row.id+=max_campaign_agents*2;
    CHECK(paged.apply(token,start,t+seconds(5)));
    CHECK(paged.apply(token,{token,5,1,0,{born}},t+seconds(5)));

    // Animation is relative to actual host facing, not a local input guess.
    const auto step=[&](float x,float z,float yaw,Direction direction){
        Track walk;npc_scene::Pose first{{0,0,0},yaw,0},second{{x,0,z},yaw,0};
        return walk.accept(1,first,t) && walk.accept(2,second,t+milliseconds(100))
            && walk.moving(t+milliseconds(150)) && walk.direction(t+milliseconds(150))==direction;
    };
    CHECK(step(0,-1,0,Direction::backward) && step(-1,0,0,Direction::left));
    CHECK(step(1,0,0,Direction::right) && step(0,1,0,Direction::forward));
    CHECK(step(0,-1,tau/4,Direction::right) && step(1,0,tau/4,Direction::forward));
    Track walk;
    CHECK(walk.accept(1,{{0,0,0},0,0},t));
    CHECK(walk.accept(2,{{0,1,0},0,0},t+milliseconds(100)) && !walk.moving(t+milliseconds(101)));
    CHECK(walk.accept(3,{{0,1,1},0,0},t+milliseconds(200)));
    CHECK(walk.accept(4,{{0,1,1},0,0},t+milliseconds(202)) && !walk.moving(t+milliseconds(203)));
    CHECK(walk.accept(5,{{2,1,1},0,0},t+seconds(1)));
    CHECK(walk.sample(t+seconds(1)).metres[0]==2 && !walk.moving(t+seconds(1)));
    CHECK(!walk.accept(6,{{0,1,1},0,0},t));
    return 0;
}
