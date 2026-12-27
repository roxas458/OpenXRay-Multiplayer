#include <limits>
#include "oxrmp/scene_motion.hpp"
#include "oxrmp/scene_render_schedule.hpp"
#include <chrono>
#include <cstdio>

#define CHECK(x) do { if (!(x)) { std::fprintf(stderr, "NPC scene lifetime line %d: %s\n", __LINE__, #x); return 1; } } while (false)

int main() {
    using namespace oxrmp;
    using namespace npc_scene;
    const bootstrap::Token token{44,71,2,7};
    const Row old{1,2,{0,0,0},0}, born{1+max_campaign_agents,2,{100,0,0},0};
    // Hide/show is actual render membership, not death. Movement only
    // keeps the frozen cursor, while absence, a new lifetime or a model
    // replacement cancels an older incomplete page before it can finish.
    Rows source{old}, movement{old};movement[0].cm[0]=10;
    CHECK(same_membership(source,movement)&&!removed_or_replaced(source,movement));
    CHECK(!same_membership(source,Rows{})&&removed_or_replaced(source,Rows{}));
    CHECK(removed_or_replaced(source,Rows{born}));
    auto different=old;different.model=3;CHECK(removed_or_replaced(source,Rows{different}));
    CHECK(!removed_or_replaced(source,Rows{old,Row{2,3,{0,0,0},0}}));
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

    // Lifetime order, not transport arrival order, across independently
    // refreshed living, dying/OV9, corpse and exact roster observations.
    LifeFence life;
    const auto recycled=old.id+max_campaign_agents;
    CHECK(!life.observe(0,LifePhase::living)&&!life.permits(0,LifePhase::living));
    CHECK(life.observe(old.id,LifePhase::living)&&life.permits(old.id,LifePhase::living));
    // Visibility reentry of the same living NPC is valid.
    CHECK(life.observe(old.id,LifePhase::living)&&life.permits(old.id,LifePhase::living));
    CHECK(life.observe(old.id,LifePhase::dying)&&!life.permits(old.id,LifePhase::living));
    CHECK(!life.observe(old.id,LifePhase::living)&&life.permits(old.id,LifePhase::dying));
    CHECK(life.observe(old.id,LifePhase::corpse)&&!life.permits(old.id,LifePhase::dying));
    // An expired/withdrawn corpse image does not allow an older death
    // animation or alive heartbeat to come back, however much time passed.
    CHECK(!life.observe(old.id,LifePhase::dying)&&!life.observe(old.id,LifePhase::living));
    CHECK(life.permits(old.id,LifePhase::corpse));
    CHECK(life.observe(recycled,LifePhase::living)&&!life.permits(old.id,LifePhase::corpse));
    CHECK(!life.observe(old.id,LifePhase::corpse)&&!life.observe(old.id,LifePhase::dying));
    CHECK(life.permits(recycled,LifePhase::living));
    // A newer death can arrive first and retire an older still-live mesh.
    CHECK(life.observe(2,LifePhase::living)&&life.observe(2+max_campaign_agents,LifePhase::corpse));
    CHECK(!life.permits(2,LifePhase::living)&&!life.observe(2,LifePhase::living));
    CHECK(life.observe(recycled,LifePhase::retired)&&!life.observe(recycled,LifePhase::corpse));
    CHECK(!life.permits(recycled,LifePhase::living)&&life.permits(recycled,LifePhase::retired));
    CHECK(life.observe(recycled+max_campaign_agents,LifePhase::living));
    // Only a new native map/link owner resets the lifetime book.
    life={};CHECK(life.observe(old.id,LifePhase::living));

    // OV12 complete/incomplete and expiry: exact canonical life is needed
    // after negotiation, but legacy peers still have the shared local fence.
    CHECK(life.visible(old.id,LifePhase::living,false,{}));
    CHECK(!life.visible(old.id,LifePhase::living,true,{})); // absent or incomplete
    CHECK(!life.visible(old.id,LifePhase::living,true,AgentLife::dead));
    CHECK(life.visible(old.id,LifePhase::living,true,AgentLife::alive));
    CHECK(life.observe(old.id,LifePhase::dying));
    CHECK(!life.visible(old.id,LifePhase::living,true,AgentLife::alive)); // older roster
    CHECK(!life.visible(old.id,LifePhase::dying,true,AgentLife::alive));
    CHECK(life.visible(old.id,LifePhase::dying,true,AgentLife::dead));
    CHECK(life.observe(old.id,LifePhase::corpse));
    CHECK(!life.visible(old.id,LifePhase::corpse,true,{}));
    CHECK(life.visible(old.id,LifePhase::corpse,true,AgentLife::dead));
    CHECK(life.observe(recycled,LifePhase::living));
    CHECK(!life.visible(old.id,LifePhase::corpse,true,AgentLife::dead)); // newer birth
    CHECK(!life.visible(recycled,LifePhase::living,true,{})); // exact ID not yet current
    CHECK(life.visible(recycled,LifePhase::living,true,AgentLife::alive));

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
    // A genuine unchanged newer heartbeat in a receive burst must not
    // cancel the in-progress actual segment or compress it into 60 ms.
    const auto before=walk.sample(t+milliseconds(202));
    CHECK(walk.accept(4,{{0,1,1},0,0},t+milliseconds(202)) && walk.moving(t+milliseconds(203)));
    CHECK(walk.sample(t+milliseconds(202)).metres==before.metres);
    CHECK(walk.moving(t+milliseconds(250))&&std::abs(walk.sample(t+milliseconds(250)).metres[2]-.5f)<.001f);
    CHECK(!walk.moving(t+milliseconds(300))&&walk.sample(t+milliseconds(300)).metres[2]==1.f);
    CHECK(walk.accept(5,{{2,1,1},0,0},t+seconds(1)));
    CHECK(walk.sample(t+seconds(1)).metres[0]==2 && !walk.moving(t+seconds(1)));
    CHECK(!walk.accept(6,{{0,1,1},0,0},t));
    Track burst;
    CHECK(burst.accept(1,{{0,0,0},0,0},t));
    CHECK(burst.accept(2,{{1,0,0},0,0},t+milliseconds(100)));
    CHECK(burst.accept(3,{{1,0,0},0,0},t+milliseconds(102))); // duplicate target, newer sequence
    CHECK(burst.sequence()==3&&burst.moving(t+milliseconds(150))&&std::abs(burst.sample(t+milliseconds(150)).metres[0]-.5f)<.001f);
    CHECK(!burst.accept(4,{{2,0,0},0,0},t+milliseconds(101))); // receipt clock, not old blend clock
    CHECK(burst.accept(4,{{2,0,0},0,0},t+milliseconds(103)));
    CHECK(std::abs(burst.sample(t+milliseconds(153)).metres[0]-1.015f)<.001f); // retains 100 ms cadence, not 60 ms
    CHECK(burst.accept(5,{{2,0,0},tau/4,0},t+milliseconds(154))&&burst.moving(t+milliseconds(155))); // yaw-only new target still settling displacement
    CHECK(burst.accept(6,{{10,0,0},0,0},t+milliseconds(156))&&!burst.moving(t+milliseconds(157))); // actual teleport snaps
    CHECK(burst.sample(t+milliseconds(157)).metres[0]==10.f);
    // Invalid local transforms cannot poison the last good render track.
    Track angles;
    CHECK(angles.accept(1,{{0,0,0},0,0},t));
    const auto nan=std::numeric_limits<float>::quiet_NaN();
    CHECK(!angles.accept(2,{{nan,0,0},0,0},t+milliseconds(100)));
    CHECK(!angles.accept(2,{{0,0,0},0,nan},t+milliseconds(100)));
    CHECK(!angles.accept(2,{{0,0,0},0,0},t+milliseconds(100),nan));
    CHECK(angles.sequence()==1&&angles.accept(2,{{0,0,0},-tau*.5f,0},t+milliseconds(100)));
    CHECK(std::abs(angles.sample(t+milliseconds(150)).yaw-tau*.25f)<.001f);
    // Actual renderer lanes all have high demand. Each gets the first two
    // real allocation opportunities in turn, not starvation behind props.
    RenderSchedule schedule;std::array<unsigned,render_lanes.size()> allocations{};
    for(std::uint32_t frame=1;frame<=render_lanes.size();++frame){
        const auto order=schedule.frame(frame);std::array<bool,render_lanes.size()> visited{};
        CHECK(order.front()==render_lanes[frame-1]&&schedule.created()==0);
        for(const auto lane:order){const auto index=std::size_t(lane);CHECK(!visited[index]);visited[index]=true;
            while(schedule.created()<2){++schedule.created();++allocations[index];}}
        CHECK(schedule.created()==2&&schedule.frame(frame)==order&&schedule.created()==2);
    }
    for(const auto count:allocations)CHECK(count==2);
    schedule.reset();CHECK(schedule.frame(std::uint32_t(render_lanes.size())).front()==RenderLane::living&&schedule.created()==2);
    CHECK(schedule.frame(std::uint32_t(render_lanes.size()+1)).front()==RenderLane::host&&schedule.created()==0);
    // Unknown root/partial asset listing may not publish its prefix or
    // permanently poison the same canonical model's bounded retries.
    LocalModelCatalog catalog;unsigned scans=0;bool monsters_available=false,additional=false;
    const auto actor_model=model_id("actors/fixture_npc"),mutant_model=model_id("monsters/fixture_mutant"),later_model=model_id("monsters/later");
    const auto scan=[&](const char* root,const auto& offer){++scans;
        if(std::string_view(root)=="actors\\")return offer("fixture_npc.OGF")&&offer("../not_a_model.ogf");
        if(!monsters_available)return false;
        return offer("fixture_mutant.ogf")&&(!additional||offer("later.ogf"));};
    CHECK(catalog.get(actor_model,t,scan).empty()&&!catalog.built()&&scans==2);
    monsters_available=true;CHECK(catalog.get(actor_model,t+seconds(1),scan).empty()&&scans==2);
    CHECK(catalog.get(actor_model,t+seconds(2),scan)=="actors\\fixture_npc"&&catalog.built()&&scans==4);
    CHECK(catalog.get(mutant_model,t+seconds(2),scan)=="monsters\\fixture_mutant"&&scans==4);
    CHECK(catalog.get(later_model,t+seconds(3),scan).empty()&&scans==4);
    additional=true;CHECK(catalog.get(later_model,t+seconds(12),scan)=="monsters\\later"&&scans==6);
    catalog.clear();const auto overflow=[&](const char*,const auto& offer){
        for(std::size_t i=0;i<=LocalModelCatalog::max_entries_per_root;++i)if(!offer("fixture_npc.ogf"))return false;
        return true;};
    CHECK(catalog.get(actor_model,t+seconds(20),overflow).empty()&&!catalog.built());
    CHECK(catalog.get(actor_model,t+seconds(22),scan)=="actors\\fixture_npc"&&catalog.built());
    return 0;
}
