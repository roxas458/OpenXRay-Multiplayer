#include <limits>
#include "oxrmp/scene_motion.hpp"
#include "oxrmp/npc_scene_pacing.hpp"
#include "oxrmp/companion_scene_motion.hpp"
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
    const auto npc_paged_late=paged.presentation(t+milliseconds(1250));
    CHECK(npc_paged_late&&npc_paged_late->first==t&&npc_paged_late->view->sequence==1);
    CHECK(!paged.presentation(t+milliseconds(1400)));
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

    // OV18 complete/incomplete and expiry: exact canonical life is needed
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
    // Actual canonical paged ON scenes use the first receipt, not the
    // renderer or final-page residence, for independently paced NPC legs.
    using NpcTrack=npc_scene::presentation::Track;
    NpcTrack npc_burst;
    Row n0{1,2,{0,0,0},17900},n1{1,2,{60,0,0},-17900},n2{1,2,{120,0,0},-17800};
    CHECK(npc_burst.accept(1,n0,t,t));
    CHECK(npc_burst.accept(2,n1,t+milliseconds(120),t+milliseconds(120)));
    const auto npc_mid=npc_burst.sample(t+milliseconds(180));
    CHECK(npc_mid&&npc_mid->moving&&std::abs(npc_mid->pose.metres[0]-.3f)<.001f&&std::abs(npc_mid->pose.yaw)>3.f);
    CHECK(npc_burst.accept(3,n2,t+milliseconds(122),t+milliseconds(180)));
    CHECK(npc_burst.sample(t+milliseconds(180))->pose.metres==npc_mid->pose.metres);
    CHECK(npc_burst.accept(4,n2,t+milliseconds(123),t+milliseconds(190)));
    CHECK(npc_burst.accept(4,n2,t+milliseconds(123),t+milliseconds(200)));
    CHECK(!npc_burst.accept(4,n2,t+milliseconds(124),t+milliseconds(200)));
    CHECK(!npc_burst.accept(2,n1,t+milliseconds(124),t+milliseconds(200)));
    CHECK(npc_burst.sample(t+milliseconds(300))->moving&&std::abs(npc_burst.sample(t+milliseconds(300))->pose.metres[0]-.9f)<.001f);
    CHECK(!npc_burst.sample(t+milliseconds(361))->moving&&std::abs(npc_burst.sample(t+milliseconds(361))->pose.metres[0]-1.2f)<.001f);
    // Delayed final page cannot create a fresh playout: same live incarnation
    // endpoint may be shown, but never a backlog long after the first page.
    NpcTrack late_path;CHECK(late_path.accept(1,n0,t,t));
    CHECK(late_path.accept(2,n1,t+milliseconds(200),t+milliseconds(650)));
    CHECK(!late_path.sample(t+milliseconds(650))->moving&&std::abs(late_path.sample(t+milliseconds(650))->pose.metres[0]-.6f)<.001f);
    CHECK(!late_path.sample(t+milliseconds(1600)));
    // The owner map must create a new Track for changed model/incarnation.
    auto wrong_npc=n2;wrong_npc.id+=max_campaign_agents;
    CHECK(!npc_burst.accept(5,wrong_npc,t+milliseconds(400),t+milliseconds(400)));
    wrong_npc=n2;wrong_npc.model=3;CHECK(!npc_burst.accept(5,wrong_npc,t+milliseconds(400),t+milliseconds(400)));
    Row moved_far=n2;moved_far.cm={1200,0,0};
    CHECK(npc_burst.accept(5,moved_far,t+milliseconds(400),t+milliseconds(400)));
    CHECK(!npc_burst.sample(t+milliseconds(400))->moving&&npc_burst.sample(t+milliseconds(400))->pose.metres[0]==12.f);
    // Actual signed OY living NPC stream: a 200ms publisher must not
    // finish a 120ms leg and stutter to idle while waiting for the next
    // snapshot. Congested arrival bursts cannot start a second active leg.
    NpcTrack npc_remote;
    CHECK(npc_remote.accept(1,n0,t,t,milliseconds(200),0));
    CHECK(npc_remote.accept(2,n1,t+milliseconds(200),t+milliseconds(200),milliseconds(200),10));
    const auto remote_mid=npc_remote.sample(t+milliseconds(300));
    CHECK(remote_mid&&remote_mid->moving&&std::abs(remote_mid->pose.metres[0]-.3f)<.001f);
    CHECK(npc_remote.sample(t+milliseconds(350))->moving);
    CHECK(npc_remote.accept(3,n2,t+milliseconds(202),t+milliseconds(300),milliseconds(200),10));
    CHECK(npc_remote.sample(t+milliseconds(300))->pose.metres==remote_mid->pose.metres);
    CHECK(npc_remote.accept(3,n2,t+milliseconds(202),t+milliseconds(310),milliseconds(200),10));
    CHECK(!npc_remote.accept(3,n2,t+milliseconds(202),t+milliseconds(310),milliseconds(200),11));
    CHECK(!npc_remote.accept(4,n2,t+milliseconds(320),t+milliseconds(320),milliseconds(120))); // route change
    CHECK(std::abs(npc_remote.sample(t+milliseconds(500))->pose.metres[0]-.9f)<.001f);
    // A real source timestamp older than the playout horizon cannot
    // start a backlog on arrival. It remains at the newest exact endpoint
    // and expires against the immutable source age, not future getters.
    NpcTrack npc_remote_age;
    CHECK(npc_remote_age.accept(1,n0,t,t,milliseconds(200),0));
    CHECK(npc_remote_age.accept(2,n1,t+milliseconds(200),t+milliseconds(220),milliseconds(200),370));
    const auto aged=npc_remote_age.sample(t+milliseconds(220));
    CHECK(aged&&!aged->moving&&std::abs(aged->pose.metres[0]-.6f)<.001f);
    CHECK(npc_remote_age.sample(t+milliseconds(1229)));
    CHECK(!npc_remote_age.sample(t+milliseconds(1230)));
    CHECK(!npc_remote_age.accept(2,n1,t+milliseconds(200),t+milliseconds(1230),milliseconds(200),370));
    CHECK(!npc_remote_age.accept(3,n2,t+milliseconds(1240),t+milliseconds(1240),milliseconds(200),1400));
    NpcTrack npc_legacy_age;
    CHECK(!npc_legacy_age.accept(1,n0,t,t,milliseconds(120),20)); // no false source-age witness on ON
    // Actual host body: independent singleton identity and immutable local
    // receive clock. The OY 200ms cadence is not shortened by delivery bursts
    // or hidden renderer updates. The original host-preview 70ms path keeps
    // its own receipt cadence and never acquires an NPC incarnation ID.
    using HostTrack=npc_scene::presentation::HostTrack;
    const HostActor host0{2,{0,0,0},17900},host1{2,{100,0,0},-17900},host2{2,{200,0,0},-17800};
    HostTrack host_burst;
    CHECK(host_burst.accept(1,host0,t,t,milliseconds(200)));
    CHECK(host_burst.accept(2,host1,t+milliseconds(200),t+milliseconds(200),milliseconds(200)));
    const auto host_mid=host_burst.sample(t+milliseconds(250));
    CHECK(host_mid&&host_mid->moving&&std::abs(host_mid->pose.metres[0]-.25f)<.001f&&std::abs(host_mid->pose.yaw)>3.f);
    CHECK(host_burst.accept(3,host2,t+milliseconds(202),t+milliseconds(250),milliseconds(200)));
    CHECK(host_burst.sample(t+milliseconds(250))->pose.metres==host_mid->pose.metres);
    CHECK(host_burst.accept(3,host2,t+milliseconds(202),t+milliseconds(260),milliseconds(200)));
    CHECK(!host_burst.accept(3,host2,t+milliseconds(260),t+milliseconds(260),milliseconds(200)));
    CHECK(!host_burst.accept(2,host1,t+milliseconds(260),t+milliseconds(260),milliseconds(200)));
    CHECK(std::abs(host_burst.sample(t+milliseconds(500))->pose.metres[0]-1.5f)<.001f);
    CHECK(!host_burst.sample(t+milliseconds(601))->moving&&host_burst.sample(t+milliseconds(601))->pose.metres[0]==2.f);
    CHECK(!host_burst.sample(t+milliseconds(952))); // same receipt's 750ms lifetime, not repeated getters
    auto other_host=host2;other_host.model=19;
    CHECK(!host_burst.accept(4,other_host,t+milliseconds(1000),t+milliseconds(1000),milliseconds(200)));
    HostTrack host_late;
    CHECK(host_late.accept(1,host0,t,t,milliseconds(200)));
    CHECK(host_late.accept(2,host1,t+milliseconds(200),t+milliseconds(650),milliseconds(200)));
    CHECK(!host_late.sample(t+milliseconds(650))->moving&&host_late.sample(t+milliseconds(650))->pose.metres[0]==1.f);
    HostTrack host_preview;
    CHECK(host_preview.accept(1,host0,t,t,host_preview_period));
    CHECK(host_preview.accept(2,host1,t+milliseconds(70),t+milliseconds(70),host_preview_period));
    CHECK(std::abs(host_preview.sample(t+milliseconds(105))->pose.metres[0]-.5f)<.001f);
    CHECK(!host_preview.accept(3,host2,t+milliseconds(140),t+milliseconds(140),milliseconds(200))); // source route did not change
    // Actual independent companion presentation: received packets can arrive
    // in the same native render frame after jitter; play the active real leg
    // and pace later endpoints instead of restarting or accelerating it.
    using CompanionTrack=observer_scene::presentation::Track;
    auto companion_row=[](int x,int yaw,bool moving,Direction d){
        return observer_scene::Row{88,2,{x,0,0},std::int16_t(yaw),moving,d};};
    const auto c0=companion_row(0,17900,false,Direction::forward);
    const auto c1=companion_row(40,-17900,true,Direction::left);
    const auto c2=companion_row(80,-17800,true,Direction::right);
    CompanionTrack companion_burst;
    CHECK(companion_burst.accept(1,c0,t,t));
    CHECK(companion_burst.accept(2,c1,t+milliseconds(80),t+milliseconds(80)));
    const auto actual_gait=companion_burst.sample(t+milliseconds(100));
    CHECK(actual_gait&&actual_gait->moving&&actual_gait->direction==Direction::left&&
          std::abs(actual_gait->pose.metres[0]-.1f)<.001f&&std::abs(actual_gait->pose.yaw)>3.f);
    CHECK(companion_burst.accept(3,c2,t+milliseconds(82),t+milliseconds(100)));
    CHECK(companion_burst.sample(t+milliseconds(100))->pose.metres==actual_gait->pose.metres);
    auto idle2=c2;idle2.moving=false;
    CHECK(companion_burst.accept(4,idle2,t+milliseconds(101),t+milliseconds(101)));
    CHECK(companion_burst.accept(4,idle2,t+milliseconds(101),t+milliseconds(103)));
    CHECK(!companion_burst.accept(4,c2,t+milliseconds(101),t+milliseconds(103))&&
          !companion_burst.accept(4,idle2,t+milliseconds(103),t+milliseconds(103)));
    const auto second_leg=companion_burst.sample(t+milliseconds(170));
    CHECK(second_leg&&second_leg->moving&&second_leg->direction==Direction::right&&
          std::abs(second_leg->pose.metres[0]-.45f)<.001f);
    CHECK(!companion_burst.sample(t+milliseconds(241))->moving&&
          std::abs(companion_burst.sample(t+milliseconds(241))->pose.metres[0]-.8f)<.001f);
    // Missing ON4 sequences stretch the actual segment, not extrapolated
    // motion. Different players keep independent samples and lifetime.
    CompanionTrack companion_gap;
    CHECK(companion_gap.accept(1,c0,t,t));
    CHECK(companion_gap.accept(3,c2,t+milliseconds(200),t+milliseconds(200)));
    const auto gap_mid=companion_gap.sample(t+milliseconds(280));
    CHECK(gap_mid&&gap_mid->moving&&std::abs(gap_mid->pose.metres[0]-.4f)<.001f&&
          !companion_burst.sample(t+milliseconds(280))->moving);
    CHECK(!companion_gap.accept(2,c1,t+milliseconds(210),t+milliseconds(210)));
    // A higher sequence still cannot substitute another native body/model.
    auto wrong=c2;wrong.visual=89;CHECK(!companion_gap.accept(4,wrong,t+milliseconds(210),t+milliseconds(210)));
    wrong=c2;wrong.model=3;CHECK(!companion_gap.accept(4,wrong,t+milliseconds(210),t+milliseconds(210)));
    // Same physical yaw with signed 180-degree encoding is a heartbeat,
    // not a fabricated turn leg. Actual source idle displacement is not gait.
    CompanionTrack angles_native;
    auto half=companion_row(0,-18000,false,Direction::forward);
    CHECK(angles_native.accept(1,half,t,t));half.yaw=18000;
    CHECK(angles_native.accept(2,half,t+milliseconds(80),t+milliseconds(80)));
    const auto slide=companion_row(10,18000,false,Direction::forward);
    CHECK(angles_native.accept(3,slide,t+milliseconds(160),t+milliseconds(160)));
    CHECK(!angles_native.sample(t+milliseconds(200))->moving&&angles_native.sample(t+milliseconds(200))->pose.metres[0]>.04f);
    // Many queued real poses still cannot exceed the finite playout horizon.
    CompanionTrack bounded;
    CHECK(bounded.accept(1,c0,t,t)&&bounded.accept(2,c1,t+milliseconds(80),t+milliseconds(80)));
    const auto anchored=bounded.sample(t+milliseconds(100));
    for(std::uint32_t i=3;i<21;++i){
        const auto row=companion_row(int(40+(i-2)*4),-17900,true,Direction::left);
        CHECK(bounded.accept(i,row,t+milliseconds(82),t+milliseconds(100)));
        CHECK(bounded.sample(t+milliseconds(100))->pose.metres==anchored->pose.metres);
    }
    CHECK(!bounded.sample(t+milliseconds(421))->moving&&std::abs(bounded.sample(t+milliseconds(421))->pose.metres[0]-1.12f)<.001f);
    const auto companion_teleport=companion_row(1500,0,true,Direction::left);
    CHECK(bounded.accept(21,companion_teleport,t+milliseconds(430),t+milliseconds(430)));
    CHECK(bounded.sample(t+milliseconds(430))->pose.metres[0]==15.f&&!bounded.sample(t+milliseconds(430))->moving);
    CHECK(!bounded.sample(t+milliseconds(1180))); // unchanged source expiry: local presentation is gone
    const auto companion_withdraw=companion_row(1,0,false,Direction::forward);
    bounded.clear();CHECK(!bounded.sample(t+milliseconds(1181))&&bounded.accept(1,companion_withdraw,t+milliseconds(1181),t+milliseconds(1181)));
    // Signed OG poses carry older actual source residence and the exact
    // publisher's 100ms cadence, not ON4's 80ms floor or a new getter clock.
    CompanionTrack party_age;
    CHECK(party_age.accept(1,c0,t,t,90,milliseconds(100)));
    CHECK(party_age.accept(2,c1,t+milliseconds(100),t+milliseconds(100),120,milliseconds(100)));
    const auto paced_party=party_age.sample(t+milliseconds(150));
    CHECK(paced_party&&paced_party->moving&&std::abs(paced_party->pose.metres[0]-.2f)<.001f);
    CHECK(party_age.accept(2,c1,t+milliseconds(100),t+milliseconds(160),120,milliseconds(100)));
    CHECK(!party_age.accept(2,c1,t+milliseconds(100),t+milliseconds(161),0,milliseconds(100)));
    CHECK(party_age.sample(t+milliseconds(729))&&!party_age.sample(t+milliseconds(730)));
    // Signed OG at 10Hz. Lose one update after the previous visible leg
    // completes; the next ordinary samples should not remain 100ms behind
    // just because we held that endpoint while waiting for the lost packet.
    CompanionTrack party_loss_recovery;
    const auto c3=companion_row(120,-17700,true,Direction::right);
    const auto c4=companion_row(160,-17600,true,Direction::right);
    CHECK(party_loss_recovery.accept(1,c0,t,t,0,milliseconds(100)));
    CHECK(party_loss_recovery.accept(2,c1,t+milliseconds(100),t+milliseconds(100),0,milliseconds(100)));
    CHECK(!party_loss_recovery.sample(t+milliseconds(250))->moving);
    CHECK(party_loss_recovery.accept(4,c3,t+milliseconds(300),t+milliseconds(300),0,milliseconds(100)));
    CHECK(std::abs(party_loss_recovery.sample(t+milliseconds(350))->pose.metres[0]-.8f)<.001f);
    CHECK(!party_loss_recovery.accept(3,c2,t+milliseconds(360),t+milliseconds(360),0,milliseconds(100)));
    CHECK(party_loss_recovery.accept(5,c4,t+milliseconds(400),t+milliseconds(400),0,milliseconds(100)));
    CHECK(std::abs(party_loss_recovery.sample(t+milliseconds(450))->pose.metres[0]-1.4f)<.001f);
    CHECK(!party_loss_recovery.sample(t+milliseconds(501))->moving);
    // A burst arrives before the current leg finishes. Do not spend idle
    // credit on an active leg: keep the exact live endpoint and phase.
    CompanionTrack party_loss_queued;
    CHECK(party_loss_queued.accept(1,c0,t,t,0,milliseconds(100)));
    CHECK(party_loss_queued.accept(2,c1,t+milliseconds(100),t+milliseconds(100),0,milliseconds(100)));
    const auto before_loss=party_loss_queued.sample(t+milliseconds(150));
    CHECK(party_loss_queued.accept(4,c3,t+milliseconds(150),t+milliseconds(150),0,milliseconds(100)));
    CHECK(party_loss_queued.sample(t+milliseconds(150))->pose.metres==before_loss->pose.metres);
    CHECK(std::abs(party_loss_queued.sample(t+milliseconds(300))->pose.metres[0]-.8f)<.001f);
    // A second independent guest and prior OG track have not been retimed.
    CHECK(std::abs(party_age.sample(t+milliseconds(300))->pose.metres[0]-.4f)<.001f);
    // Already aged actual source can snap to its true still-fresh endpoint,
    // but must not build another interpolation horizon on top of that age.
    CompanionTrack aged_snap;
    CHECK(aged_snap.accept(1,c0,t,t,0,milliseconds(100)));
    CHECK(aged_snap.accept(2,c1,t+milliseconds(100),t+milliseconds(120),350,milliseconds(100)));
    CHECK(aged_snap.sample(t+milliseconds(120))&&!aged_snap.sample(t+milliseconds(120))->moving&&
          std::abs(aged_snap.sample(t+milliseconds(120))->pose.metres[0]-.4f)<.001f);
    CHECK(!aged_snap.sample(t+milliseconds(500)));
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
