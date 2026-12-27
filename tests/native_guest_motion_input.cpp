#include "oxrmp/native_guest_motion_input.hpp"
#include "oxrmp/remote_native_motion.hpp"
#include "oxrmp/remote_native_scene.hpp"
#include <iostream>
using namespace oxrmp;
namespace nr=native_guest_role;namespace nm=native_guest_motion;
#define CHECK(x) do{if(!(x)){std::cerr<<"line "<<__LINE__<<": " #x "\n";return 1;}}while(false)
int main(){
    const bootstrap::Token token{44,71,2,7};
    nr::Scope s{token,16,5,3,4,{17,91,3,{5,17}}};
    nr::Frame grant{nr::Op::grant,s,7,{77,12}};
    nm::Wish move{{70,70,-18000,8900},nm::Pace::run,true,true,false};auto held=move;held.jump=true;
    const nm::Frame f{s,7,grant.solved,1,held};
    const auto bytes=nm::wire::encode(f);CHECK(bytes.size()==nm::wire::size&&nm::wire::prefix(bytes.data(),bytes.size()));
    const auto d=nm::wire::decode(bytes.data(),bytes.size());CHECK(d&&nm::exact_ack(*d,grant)&&d->ordinal==1&&d->wish==held);
    CHECK(!nr::wire::decode(bytes.data(),bytes.size())&&!nm::wire::decode(bytes.data(),bytes.size()-1));
    auto bad=f;bad.wish.axes.forward=100;CHECK(nm::wire::encode(bad).empty());
    bad=f;bad.solved.role++;CHECK(!nm::exact_ack(bad,grant));bad=f;bad.scope.identity.birth++;CHECK(!nm::exact_ack(bad,grant));
    bad=f;bad.ack_sequence++;CHECK(!nm::exact_ack(bad,grant));bad=f;bad.scope.game_sequence++;CHECK(!nm::exact_ack(bad,grant));
    auto malicious=bytes;malicious.back()=0x40;CHECK(!nm::wire::decode(malicious.data(),malicious.size()));
    CHECK(bytes.back()==15); // unchanged old run/crouch/precision/jump wire flags
    auto sprint=f;sprint.wish={{100,0,0,0},nm::Pace::sprint,false,false,false};
    const auto sprint_bytes=nm::wire::encode(sprint);CHECK(sprint_bytes.size()==bytes.size()&&sprint_bytes.back()==16);
    const auto sprint_decoded=nm::wire::decode(sprint_bytes.data(),sprint_bytes.size());
    CHECK(sprint_decoded&&sprint_decoded->wish==sprint.wish&&nm::exact_ack(*sprint_decoded,grant));
    malicious=sprint_bytes;malicious.back()=17;CHECK(!nm::wire::decode(malicious.data(),malicious.size())); // ambiguous pace denied
    malicious=sprint_bytes;malicious.back()=32;CHECK(!nm::wire::decode(malicious.data(),malicious.size()));
    auto old_walk=sprint;old_walk.wish.pace=nm::Pace::walk;CHECK(nm::wire::encode(old_walk).back()==0);
    nm::Buffer b;CHECK(b.push(f,100));CHECK(!b.push(f,120));
    auto fresh=f;fresh.ordinal=2;CHECK(b.push(fresh,120));
    fresh.ordinal=3;fresh.wish=move;CHECK(b.push(fresh,140));
    auto got=b.take(150);CHECK(got&&got->frame.ordinal==3&&got->received_at==140&&got->jump_at==100);
    CHECK(!b.take(151)); // one sample, one edge, actual original arrivals
    fresh.ordinal=4;fresh.wish=held;CHECK(b.push(fresh,160));got=b.take(160);CHECK(got&&got->jump_at==160);
    fresh.ordinal=5;CHECK(b.push(fresh,180));got=b.take(180);CHECK(got&&!got->jump_at);
    fresh.ordinal=6;fresh.wish=move;CHECK(b.push(fresh,200));fresh.ordinal=7;fresh.wish=held;CHECK(!b.push(fresh,201));
    CHECK(!b.push(fresh,260));fresh.ordinal=8;CHECK(b.push(fresh,260));got=b.take(260);CHECK(got&&!got->jump_at);
    fresh.ordinal=9;fresh.wish=move;CHECK(b.push(fresh,280));fresh.ordinal=10;fresh.wish=held;CHECK(b.push(fresh,300));
    fresh.ordinal=11;fresh.wish=move;CHECK(b.push(fresh,500));got=b.take(520);CHECK(got&&!got->jump_at&&got->received_at==500);
    fresh.ordinal=12;CHECK(!b.push(fresh,499));CHECK(b.push(fresh,540));CHECK(!b.take(760));
    fresh.ordinal=13;fresh.scope.identity.birth++;CHECK(!b.push(fresh,780));fresh.scope.identity.birth--;CHECK(b.push(fresh,780));
    b.retire();CHECK(!b.take(780)&&!b.push(fresh,800));
    // Actual channel-two movement can overtake its separately issued
    // reliable role ACK. No sample or edge is usable before the exact ACK.
    nm::Buffer crossing;
    CHECK(crossing.stage_before_ack(f,grant,0,100)&&!crossing.take(101));
    auto ack=grant;ack.op=nr::Op::acknowledge;
    auto older=ack;--older.sequence;CHECK(!crossing.confirm_ack(older,110)&&!crossing.take(111));
    CHECK(crossing.confirm_ack(ack,150));got=crossing.take(151);
    CHECK(got&&got->frame.ordinal==1&&got->received_at==100&&got->jump_at==100);
    CHECK(!crossing.confirm_ack(ack,152)&&!crossing.take(152));
    auto next_grant=grant;++next_grant.sequence;++next_grant.solved.step;
    auto next=f;next.ack_sequence=next_grant.sequence;next.solved=next_grant.solved;next.ordinal=2;
    CHECK(crossing.stage_before_ack(next,next_grant,grant.sequence,180)&&!crossing.take(181));
    CHECK(!crossing.stage_before_ack(next,next_grant,grant.sequence,190)); // no duplicate arrival refresh
    auto latest=next;latest.ordinal=3;latest.wish=move;
    CHECK(crossing.stage_before_ack(latest,next_grant,grant.sequence,200));
    auto ack_next=next_grant;ack_next.op=nr::Op::acknowledge;
    CHECK(crossing.confirm_ack(ack_next,230));got=crossing.take(231);
    CHECK(got&&got->frame.ordinal==3&&got->received_at==200&&!got->jump_at);
    auto newer_grant=next_grant;++newer_grant.sequence;++newer_grant.solved.step;
    auto stale=next;stale.ack_sequence=newer_grant.sequence;stale.solved=newer_grant.solved;stale.ordinal=4;
    CHECK(crossing.stage_before_ack(stale,newer_grant,ack_next.sequence,260));
    auto ack_newer=newer_grant;ack_newer.op=nr::Op::acknowledge;
    CHECK(!crossing.confirm_ack(ack_newer,260+companion_input::hold_ms)&&!crossing.take(500));
    CHECK(!crossing.confirm_ack(ack_newer,500)); // expired candidate cannot be revived
    nm::Buffer retired_pending;CHECK(retired_pending.stage_before_ack(f,grant,0,100));
    retired_pending.retire();CHECK(!retired_pending.confirm_ack(ack,110)&&!retired_pending.take(110));
    // A real sleep boundary retires all movement using a pre-terminal
    // grant, including a disposable packet already ahead of its ACK.
    // Same live role resumes only on an independently received newer ACK.
    nm::Buffer wake;
    CHECK(wake.push(f,100));wake.suspend_through(grant.sequence);
    CHECK(!wake.take(101));auto delayed=f;delayed.ordinal=2;
    CHECK(!wake.push(delayed,120));
    CHECK(wake.stage_before_ack(next,next_grant,grant.sequence,140));
    wake.suspend_through(next_grant.sequence);CHECK(!wake.confirm_ack(ack_next,150)&&!wake.take(150));
    CHECK(!wake.push(next,160)&&!wake.stage_before_ack(next,next_grant,grant.sequence,170));
    wake.suspend_through(grant.sequence); // the boundary can never lower its high-water
    CHECK(!wake.push(next,180));
    CHECK(wake.stage_before_ack(stale,newer_grant,next_grant.sequence,200)&&!wake.take(201));
    CHECK(wake.confirm_ack(ack_newer,250));got=wake.take(251);
    CHECK(got&&got->frame.ordinal==stale.ordinal&&got->received_at==200&&got->jump_at==200);
    CHECK(!wake.take(252)&&!wake.push(next,260));
    namespace rm=remote_native_motion;namespace ns=native_solved_body;
    const bootstrap::Token checkpoint{90,71,3,7};
    ns::Sample solved{{{120,0,350},0,1000},0,{.7f,1.6f,.7f},.35f,{0,0,0},12,.02f,.24,
        ns::Stance::standing,false,false,true,false,true};
    const rm::Feedback feedback{grant,ns::Frame{ns::Op::snapshot,s,grant.sequence,grant.solved,solved}};
    CHECK(rm::valid(feedback));
    rm::Frame outer{rm::Op::feedback,checkpoint,token,2,1};outer.feedback=feedback;outer.tag.fill(0x5a);
    const auto signed_body=rm::wire::encode(outer);const auto decoded_body=rm::wire::decode(signed_body.data(),signed_body.size());
    CHECK(decoded_body&&decoded_body->feedback&&rm::same(*decoded_body->feedback,feedback)&&rm::host_to_guest(decoded_body->op)&&rm::channel(decoded_body->op)==0);
    auto wrong_feedback=outer;wrong_feedback.feedback->body.solved.step++;CHECK(rm::wire::encode(wrong_feedback).empty());
    wrong_feedback=outer;wrong_feedback.checkpoint=token;CHECK(rm::wire::encode(wrong_feedback).empty());
    wrong_feedback=outer;wrong_feedback.wish=f;CHECK(rm::wire::encode(wrong_feedback).empty());
    rm::Frame subscription{rm::Op::subscribe,checkpoint,token,2,1};subscription.tag.fill(0x5a);
    auto native_bytes=rm::wire::encode(subscription);CHECK(rm::wire::decode(native_bytes.data(),native_bytes.size())&&!rm::host_to_guest(subscription.op));
    rm::Frame ack_packet{rm::Op::ack,checkpoint,token,2,2};ack_packet.ack=ack;ack_packet.tag.fill(0x5a);
    native_bytes=rm::wire::encode(ack_packet);CHECK(rm::wire::decode(native_bytes.data(),native_bytes.size())&&rm::channel(ack_packet.op)==0);
    rm::Frame wish_packet{rm::Op::wish,checkpoint,token,2,1};wish_packet.wish=f;wish_packet.tag.fill(0x5a);
    native_bytes=rm::wire::encode(wish_packet);
    const auto decoded_wish=rm::wire::decode(native_bytes.data(),native_bytes.size());
    CHECK(decoded_wish&&decoded_wish->wish&&nm::exact_ack(*decoded_wish->wish,grant)&&rm::channel(wish_packet.op)==2);
    CHECK(!rm::wire::decode(native_bytes.data(),native_bytes.size()-1));
    native_bytes[3]=9;CHECK(!rm::wire::decode(native_bytes.data(),native_bytes.size()));
    namespace rs=remote_live_scene;namespace ar=native_agent_roster;
    rs::Frame scene_request{rs::Op::subscribe,checkpoint,2,1,grant};scene_request.tag.fill(0x5a);
    const auto request_bytes=rs::wire::encode(scene_request);
    CHECK(rs::wire::decode(request_bytes.data(),request_bytes.size())&&rs::channel(scene_request.op)==0);
    rs::Frame scene{rs::Op::snapshot,checkpoint,2,1,grant};scene.tag.fill(0x5a);
    scene.roster=ar::Frame{ar::Op::snapshot,rs::scope(grant.scope),1,42,37,true,{}};
    for(std::uint64_t id=1;id<=max_campaign_agents;++id){
        scene.roster->rows.emplace_back(id,AgentLife::alive);
        if(id<=rs::max_living)scene.living.push_back({id,19,{int(id),2,3},0});
    }
    scene.host=npc_scene::HostActor{23,{1,2,3},0};
    const auto scene_bytes=rs::wire::encode(scene);
    CHECK(!scene_bytes.empty()&&scene_bytes.size()<=checkpoint_transfer::packet_limit&&rs::channel(scene.op)==1);
    const auto parsed_scene=rs::wire::decode(scene_bytes.data(),scene_bytes.size());
    CHECK(parsed_scene&&parsed_scene->living==scene.living&&parsed_scene->roster->rows==scene.roster->rows&&parsed_scene->host==scene.host);
    CHECK(!rs::wire::decode(scene_bytes.data(),scene_bytes.size()-1));
    auto bad_scene=scene;bad_scene.roster->scope.identity.birth++;CHECK(rs::wire::encode(bad_scene).empty());
    bad_scene=scene;bad_scene.roster->rows[0].second=AgentLife::retired;CHECK(rs::wire::encode(bad_scene).empty());
    bad_scene=scene;bad_scene.living[0].id=0;CHECK(rs::wire::encode(bad_scene).empty());
    bad_scene=scene_request;bad_scene.roster=scene.roster;CHECK(rs::wire::encode(bad_scene).empty());
    using namespace std::chrono;
    const auto receive=rs::Clock::time_point{}+seconds(20);
    rs::Mirror scene_mirror;
    CHECK(scene_mirror.apply(scene,42,receive)&&!scene_mirror.apply(scene,42,receive+milliseconds(50)));
    auto initial=scene_mirror.fresh(receive);CHECK(initial&&initial->received==receive&&initial->living->sequence==initial->roster->sequence);
    CHECK(scene_mirror.fresh(receive+milliseconds(ar::ttl_ms-38))&&!scene_mirror.fresh(receive+milliseconds(ar::ttl_ms-37)));
    const auto full=*scene.roster;
    // Withdraw immediately without forgetting any used lifetime.
    scene.serial=2;scene.roster->sequence=2;scene.roster->complete=false;scene.roster->source_age_ms=0;
    scene.roster->rows.clear();scene.living.clear();scene.host.reset();
    CHECK(scene_mirror.apply(scene,42,receive+milliseconds(100))&&!scene_mirror.fresh(receive+milliseconds(100)));
    scene.serial=4;scene.roster=full;scene.roster->sequence=4; // loss of seq3 is ordinary
    scene.roster->rows.erase(scene.roster->rows.begin());CHECK(!scene_mirror.apply(scene,42,receive+milliseconds(200)));
    scene.roster=full;scene.roster->sequence=4;scene.roster->rows[0].second=AgentLife::dead;
    CHECK(scene_mirror.apply(scene,42,receive+milliseconds(200))&&scene_mirror.fresh(receive+milliseconds(200)));
    scene.serial=5;scene.roster->sequence=5;scene.roster->rows[0].second=AgentLife::alive;
    CHECK(!scene_mirror.apply(scene,42,receive+milliseconds(300)));
    auto replaced=scene;replaced.roster->rows.erase(replaced.roster->rows.begin());
    replaced.roster->rows.emplace_back(1+max_campaign_agents,AgentLife::alive);
    CHECK(scene_mirror.apply(replaced,42,receive+milliseconds(300)));
    std::cout<<"typed exact OV4 input receipt, closed axes, bounded sample/edge lifetime and anti-replay\n";
}
