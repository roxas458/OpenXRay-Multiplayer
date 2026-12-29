#include "oxrmp/remote_live_weather.hpp"
#include "oxrmp/native_guest_motion_input.hpp"
#include "oxrmp/remote_native_motion.hpp"
#include "oxrmp/remote_native_scene.hpp"
#include "oxrmp/remote_native_scene_detail.hpp"
#include "oxrmp/remote_native_scene_death.hpp"
#include "oxrmp/remote_native_party.hpp"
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
    // Two 50ms-spaced guest datagrams can be dispatched in the same native
    // poll. Keep the latest axes/release in the already admitted unconsumed
    // slot, with no second rate admission or regenerated jump edge.
    nm::Buffer burst_release;
    auto pressed=f;pressed.wish=move;pressed.wish.axes.forward=100;pressed.wish.axes.side=0;
    auto neutral=pressed;neutral.ordinal=2;neutral.wish.axes.forward=0;neutral.wish.axes.yaw=1500;
    CHECK(burst_release.push(pressed,100));CHECK(!burst_release.push(neutral,101));
    got=burst_release.take(102);
    CHECK(got&&got->frame.ordinal==neutral.ordinal&&got->frame.wish.axes.forward==0&&
          got->frame.wish.axes.yaw==1500&&got->received_at==101&&!got->jump_at);
    CHECK(!burst_release.take(103));
    auto already_consumed=neutral;already_consumed.ordinal=3;already_consumed.wish.axes.forward=100;
    CHECK(!burst_release.push(already_consumed,103)&&!burst_release.take(104));
    // A rate-rejected jump changes the real held-button history only. It
    // cannot fire when the new continuous release/axes use the first slot,
    // or when the still-held key reaches the next allowed rate interval.
    nm::Buffer burst_rejected_jump;
    auto burst_press=pressed;burst_press.ordinal=1;
    auto burst_jump=burst_press;burst_jump.ordinal=2;burst_jump.wish.jump=true;
    CHECK(burst_rejected_jump.push(burst_press,200));CHECK(!burst_rejected_jump.push(burst_jump,201));
    got=burst_rejected_jump.take(202);CHECK(got&&got->frame.ordinal==2&&!got->jump_at);
    ++burst_jump.ordinal;CHECK(burst_rejected_jump.push(burst_jump,220));
    got=burst_rejected_jump.take(221);CHECK(got&&!got->jump_at);
    // Conversely a previously ACCEPTED pulse keeps its exact original
    // arrival even if a coalesced packet reports the already released key.
    nm::Buffer accepted_edge;
    CHECK(accepted_edge.push(f,300));auto edge_release=f;edge_release.ordinal=2;edge_release.wish=move;
    CHECK(!accepted_edge.push(edge_release,301));got=accepted_edge.take(302);
    CHECK(got&&got->frame.ordinal==2&&got->jump_at==300&&got->received_at==301&&!accepted_edge.take(303));
    accepted_edge.suspend_through(grant.sequence);++edge_release.ordinal;
    CHECK(!accepted_edge.push(edge_release,304)&&!accepted_edge.take(305));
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
    // A held movement datagram and its release can cross a later ordered
    // role ACK. Only the exact previously confirmed grant is valid; a
    // merely issued, expired, wrong-role or suspended old grant is not.
    const auto crossed_at=rm::Clock::time_point{}+std::chrono::seconds(5);
    // An asymmetric retransmission may deliver a pending role intent
    // after 750ms even while the actual host's actor/game owner advanced.
    // It may be recognised as intent only, never as a role ACK or body.
    const nr::Frame interest{nr::Op::request,s,0,{}};
    auto current_intent=s;current_intent.actor_sequence+=4;current_intent.game_sequence+=4;
    const auto fresh_intent_at=crossed_at+std::chrono::milliseconds(850);
    const auto delayed_intent_at=crossed_at+std::chrono::milliseconds(1050);
    CHECK(rm::pending_role_interest(interest,s,crossed_at,current_intent,fresh_intent_at,delayed_intent_at));
    CHECK(!rm::ack_fresh(delayed_intent_at,crossed_at,delayed_intent_at));
    const auto intent_expiry=crossed_at+std::chrono::milliseconds(checkpoint_transfer::proof_ms);
    CHECK(!rm::pending_role_interest(interest,s,crossed_at,current_intent,intent_expiry-std::chrono::milliseconds(100),intent_expiry));
    CHECK(!rm::pending_role_interest(interest,s,crossed_at,current_intent,crossed_at,delayed_intent_at));
    CHECK(!rm::pending_role_interest(interest,s,crossed_at,current_intent,fresh_intent_at,fresh_intent_at-std::chrono::milliseconds(1)));
    auto foreign_intent=interest;++foreign_intent.scope.identity.member[0];
    CHECK(!rm::pending_role_interest(foreign_intent,s,crossed_at,current_intent,fresh_intent_at,delayed_intent_at));
    foreign_intent=interest;++foreign_intent.scope.identity.birth;
    CHECK(!rm::pending_role_interest(foreign_intent,s,crossed_at,current_intent,fresh_intent_at,delayed_intent_at));
    foreign_intent=interest;++foreign_intent.scope.actor_sequence;
    CHECK(!rm::pending_role_interest(foreign_intent,s,crossed_at,current_intent,fresh_intent_at,delayed_intent_at));
    auto other_owner=current_intent;++other_owner.identity.native_client;
    CHECK(!rm::pending_role_interest(interest,s,crossed_at,other_owner,fresh_intent_at,delayed_intent_at));
    CHECK(!rm::pending_role_interest(grant,s,crossed_at,current_intent,fresh_intent_at,delayed_intent_at));
    CHECK(!rm::pending_role_interest(interest,s,crossed_at,current_intent,crossed_at-std::chrono::milliseconds(1),delayed_intent_at));
    rm::ConfirmedAcks retained_ack{};
    auto old_wish=f;old_wish.ordinal=10;old_wish.wish=move;
    old_wish.wish.axes.forward=old_wish.wish.axes.side=0;
    CHECK(!rm::confirmed_wish(retained_ack,old_wish,crossed_at+std::chrono::milliseconds(100)));
    retained_ack[ack.sequence%retained_ack.size()]=rm::ConfirmedAck{ack,crossed_at,crossed_at+std::chrono::milliseconds(120)};
    retained_ack[ack_next.sequence%retained_ack.size()]=rm::ConfirmedAck{ack_next,crossed_at+std::chrono::milliseconds(100),
        crossed_at+std::chrono::milliseconds(220)};
    CHECK(rm::confirmed_wish(retained_ack,old_wish,crossed_at+std::chrono::milliseconds(230)));
    auto unconfirmed=old_wish;unconfirmed.ack_sequence=ack_newer.sequence;unconfirmed.solved=ack_newer.solved;
    CHECK(!rm::confirmed_wish(retained_ack,unconfirmed,crossed_at+std::chrono::milliseconds(230)));
    auto mismatched_wish=old_wish;++mismatched_wish.scope.identity.birth;
    CHECK(!rm::confirmed_wish(retained_ack,mismatched_wish,crossed_at+std::chrono::milliseconds(230)));
    CHECK(!rm::confirmed_wish(retained_ack,old_wish,crossed_at+rm::source_ttl));
    CHECK(!rm::confirmed_wish(retained_ack,old_wish,crossed_at+std::chrono::milliseconds(119)));
    nm::Buffer crossing_release;
    auto prior_walk=old_wish;prior_walk.ordinal=9;prior_walk.wish.axes.forward=100;
    CHECK(crossing_release.push(prior_walk,5000));
    CHECK(crossing_release.push(old_wish,5050));
    const auto released=crossing_release.take(5051);
    CHECK(released&&released->frame.ordinal==10&&released->frame.wish.axes.forward==0&&released->received_at==5050);
    CHECK(!crossing_release.push(prior_walk,5070));
    crossing_release.suspend_through(ack_next.sequence);
    ++old_wish.ordinal;CHECK(!crossing_release.push(old_wish,5100));
    // Deterministic receipt retention budget at the active send cadence:
    // a 200ms RTT overlaps later grants; every issued sample still inside
    // the unchanged 750ms source TTL must survive modulo ring wrap.
    std::array<unsigned,rm::active_feedback_receipts> receipts{};
    for(unsigned sequence=1;sequence<=4*receipts.size();++sequence){
        receipts[sequence%receipts.size()]=sequence;
        for(unsigned prior=sequence;prior>=1;--prior){
            if((sequence-prior)*rm::active_feedback_period>=rm::source_ttl)break;
            CHECK(receipts[prior%receipts.size()]==prior);
        }
        if(sequence>2)CHECK(receipts[(sequence-2)%receipts.size()]==sequence-2);
    }
    CHECK(rm::active_feedback_period==std::chrono::milliseconds(100)&&rm::feedback_period==std::chrono::milliseconds(250));
    CHECK(rm::descriptor_period(false,false)==std::chrono::milliseconds(250)&&rm::descriptor_period(false,true)==std::chrono::milliseconds(50)&&
          rm::descriptor_period(true,true)==std::chrono::milliseconds(100));
    // Deterministic host clock: brief reliable HOL stalls can deliver an
    // exact old ACK after the source TTL even while newer feedback keeps
    // arriving. Such a signed ordinal is no-effect stale, not a fatal
    // disconnect and never a fresh receipt or a staged movement confirmation.
    struct Issued{nr::Frame frame;rm::Clock::time_point at;};
    std::array<std::optional<Issued>,rm::active_feedback_receipts> retained{};
    const auto ack_epoch=rm::Clock::time_point{}+std::chrono::seconds(2);
    nr::Frame generated=grant;generated.sequence=101;
    for(unsigned i=0;i<retained.size();++i){auto issued=generated;issued.sequence+=i;issued.solved.step+=i;
        issued.scope.actor_sequence+=i;issued.scope.game_sequence+=i;retained[issued.sequence%retained.size()]=Issued{issued,ack_epoch+i*rm::active_feedback_period};}
    auto latest_issue=*retained[110%retained.size()];auto actual_ack=retained[103%retained.size()]->frame;actual_ack.op=nr::Op::acknowledge;
    const auto ack_receive=ack_epoch+std::chrono::milliseconds(950);
    auto decision=rm::classify_ack(actual_ack,latest_issue.frame.scope,latest_issue.frame.solved,101,110,0,retained,ack_receive);
    CHECK(decision.kind==rm::AckDisposition::stale); // exact 750ms old, no refresh
    actual_ack=retained[105%retained.size()]->frame;actual_ack.op=nr::Op::acknowledge;
    decision=rm::classify_ack(actual_ack,latest_issue.frame.scope,latest_issue.frame.solved,101,110,0,retained,ack_receive);
    CHECK(decision.kind==rm::AckDisposition::fresh&&decision.slot==105%retained.size());
    CHECK(rm::classify_ack(actual_ack,latest_issue.frame.scope,latest_issue.frame.solved,101,110,105,retained,ack_receive).kind==rm::AckDisposition::stale);
    auto forged_ack=actual_ack;++forged_ack.solved.step;CHECK(rm::classify_ack(forged_ack,latest_issue.frame.scope,latest_issue.frame.solved,101,110,0,retained,ack_receive).kind==rm::AckDisposition::invalid);
    forged_ack=actual_ack;++forged_ack.scope.identity.birth;CHECK(rm::classify_ack(forged_ack,latest_issue.frame.scope,latest_issue.frame.solved,101,110,0,retained,ack_receive).kind==rm::AckDisposition::invalid);
    // Ordered OH/OI/OL/OP traffic shares the actual post-OR proof.
    // Test independently issued histories for three guests; one owner's
    // expired, unconfirmed or foreign proof cannot affect the other two.
    for(const int rtt : {180,200})for(unsigned guest=0;guest<3;++guest){
        auto ring=retained;
        for(auto& slot:ring)if(slot)slot->frame.scope.identity.member[0]+=guest;
        const auto top=ring[110%ring.size()]->frame;
        auto stale=ring[103%ring.size()]->frame;stale.op=nr::Op::acknowledge;
        auto next=ring[109%ring.size()]->frame;next.op=nr::Op::acknowledge;
        const auto now=ack_epoch+std::chrono::milliseconds(700+rtt/2+200);
        const auto admit=[&](const nr::Frame& wanted,const std::optional<nr::Frame>& confirmed,std::uint32_t floor){
            return rm::ordered_ack(wanted,confirmed,top.scope,top.solved,101,110,floor,ring,now);
        };
        CHECK(admit(stale,{},0)==rm::AckDisposition::stale);
        CHECK(admit(stale,stale,stale.sequence)==rm::AckDisposition::stale);
        CHECK(admit(next,{},0)==rm::AckDisposition::invalid); // issued-only, not an actual role ACK
        CHECK(admit(next,next,next.sequence)==rm::AckDisposition::fresh);
        CHECK(admit(stale,next,next.sequence)==rm::AckDisposition::stale); // settle without re-execution
        auto bad=stale;++bad.scope.identity.member[0];CHECK(admit(bad,next,next.sequence)==rm::AckDisposition::invalid);
        bad=stale;bad.scope.world+=2;CHECK(admit(bad,next,next.sequence)==rm::AckDisposition::invalid);
        bad=stale;++bad.solved.step;CHECK(admit(bad,next,next.sequence)==rm::AckDisposition::invalid);
        bad=next;++bad.sequence;++bad.sequence;CHECK(admit(bad,next,next.sequence)==rm::AckDisposition::invalid);
    }
    auto overwritten=retained[101%retained.size()]->frame;overwritten.op=nr::Op::acknowledge;
    ++latest_issue.frame.sequence;++latest_issue.frame.solved.step;++latest_issue.frame.scope.actor_sequence;++latest_issue.frame.scope.game_sequence;
    latest_issue.at=ack_epoch+std::chrono::milliseconds(1000);retained[111%retained.size()]=latest_issue;
    CHECK(rm::classify_ack(overwritten,latest_issue.frame.scope,latest_issue.frame.solved,101,111,105,retained,latest_issue.at).kind==rm::AckDisposition::stale);
    auto future=overwritten;future.sequence=112;CHECK(rm::classify_ack(future,latest_issue.frame.scope,latest_issue.frame.solved,101,111,105,retained,latest_issue.at).kind==rm::AckDisposition::invalid);
    CHECK(!rm::ack_fresh(ack_receive,ack_epoch,ack_receive)&&rm::ack_fresh(ack_receive,ack_epoch+std::chrono::milliseconds(400),ack_receive)&&
          !rm::ack_fresh(ack_receive,ack_receive,ack_epoch));
    // Long active native HOST socket only: a real confirmed receipt may
    // survive one bounded asymmetric reliable HOL gap after the immutable
    // reader's generic timeout. It must NOT become fresh move/action proof.
    const auto old_issue=ack_epoch+std::chrono::seconds(3),old_arrival=old_issue+std::chrono::milliseconds(100);
    auto old_grant=grant;auto old_ack=old_grant;old_ack.op=nr::Op::acknowledge;
    const rm::ConfirmedAck old_confirmed{old_ack,old_issue,old_arrival};
    const auto gap=old_issue+std::chrono::milliseconds(900),expiry=old_issue+std::chrono::milliseconds(checkpoint_transfer::proof_ms);
    CHECK(rm::retain_confirmed_transport(old_confirmed,old_grant,old_issue,old_arrival,gap)&&
          !rm::ack_fresh(gap,old_issue,old_arrival));
    CHECK(rm::retain_confirmed_transport(old_confirmed,old_grant,old_issue,old_arrival,expiry-std::chrono::milliseconds(1))&&
          !rm::retain_confirmed_transport(old_confirmed,old_grant,old_issue,old_arrival,expiry));
    CHECK(!rm::retain_confirmed_transport(old_confirmed,old_grant,old_issue,old_arrival,old_issue));
    CHECK(!rm::retain_confirmed_transport(old_confirmed,old_grant,old_issue,old_arrival+std::chrono::milliseconds(1),gap));
    auto wrong_retained=old_confirmed;++wrong_retained.ack.scope.identity.birth;
    CHECK(!rm::retain_confirmed_transport(wrong_retained,old_grant,old_issue,old_arrival,gap));
    wrong_retained=old_confirmed;++wrong_retained.ack.solved.role;
    CHECK(!rm::retain_confirmed_transport(wrong_retained,old_grant,old_issue,old_arrival,gap));
    wrong_retained=old_confirmed;++wrong_retained.ack.scope.identity.member[0];
    CHECK(!rm::retain_confirmed_transport(wrong_retained,old_grant,old_issue,old_arrival,gap));
    wrong_retained=old_confirmed;wrong_retained.received=old_issue+rm::source_ttl;
    CHECK(!rm::retain_confirmed_transport(wrong_retained,old_grant,old_issue,wrong_retained.received,gap));


    const bootstrap::Token checkpoint{90,71,3,7};
    ns::Sample solved{{{120,0,350},0,1000},0,{.7f,1.6f,.7f},.35f,{0,0,0},12,.02f,.24,
        ns::Stance::standing,false,false,true,false,true};
    const rm::Feedback feedback{grant,ns::Frame{ns::Op::snapshot,s,grant.sequence,grant.solved,solved}};
    CHECK(rm::valid(feedback));
    // Admission may now be far older than the 750ms interval. Its original
    // identity remains immutable; only a newer installed OR receipt and
    // currently received OR feedback provide freshness. No synthetic time.
    const auto at=ack_epoch+std::chrono::seconds(4),installed_at=at-std::chrono::milliseconds(200);
    auto active=feedback;++active.grant.sequence;++active.grant.scope.actor_sequence;++active.grant.scope.game_sequence;++active.grant.solved.step;
    active.body.scope=active.grant.scope;active.body.sequence=active.grant.sequence;active.body.solved=active.grant.solved;
    ++active.body.sample->body_step;active.body.sample->elapsed_seconds+=.02f;
    CHECK(rm::valid(active)&&rm::installed_role_fresh(feedback,active,active,at,installed_at,at));
    CHECK(!rm::installed_role_fresh(feedback,feedback,active,at,installed_at,at));
    CHECK(!rm::installed_role_fresh(feedback,active,active,at,at-rm::source_ttl,at));
    CHECK(!rm::installed_role_fresh(feedback,active,active,at,installed_at,at-rm::source_ttl));
    auto other_role=active;++other_role.grant.scope.identity.birth;other_role.body.scope=other_role.grant.scope;
    CHECK(!rm::installed_role_fresh(feedback,other_role,other_role,at,installed_at,at));
    auto mismatched_active=active;++mismatched_active.grant.solved.role;mismatched_active.body.solved=mismatched_active.grant.solved;
    CHECK(!rm::installed_role_fresh(feedback,active,mismatched_active,at,installed_at,at));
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
    // Check the production capped prefix against the old complete sort,
    // including distance ties across all 512 rows, widely separated party
    // centers and coordinate extrema. The complete input must not change.
    {
        npc_scene::Rows dense;
        for(std::uint64_t id=1;id<=max_campaign_agents;++id)
            dense.push_back({id,19,{id%2?100:-100,int(id%17)*10,id%3?100:-100},0});
        const auto unmodified=dense;
        for(const auto center:std::array<corpse_pose::Position,3>{{{0,0,0},{100000000,-100000000,100000000},{-100000000,100000000,-100000000}}}){
            auto reference=dense;
            const auto distance=[&](const npc_scene::Row& r){return corpse_pose::distance_cm2(center,r.cm);};
            std::sort(reference.begin(),reference.end(),[&](const auto& a,const auto& b){
                const auto x=distance(a),y=distance(b);return x==y?a.id<b.id:x<y;});
            reference.resize(rs::max_living);
            std::sort(reference.begin(),reference.end(),[](const auto& a,const auto& b){return a.id<b.id;});
            CHECK(rs::nearest_living(dense,center)==reference&&dense==unmodified);
        }
        CHECK(rs::nearest_living({},{}).empty());
        const npc_scene::Rows few{{17,19,{1,2,3},0},{19,19,{4,5,6},0}};
        CHECK(rs::nearest_living(few,{1,2,3})==few);
    }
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
    // Complete 512-slot scene, including unchanged retired/dead high-water
    // history, is now much smaller without omitting any observation.
    CHECK(scene_bytes[2]==4&&scene_bytes[rs::wire::header]==0);
    const auto fixed_roster=ar::wire::encode(*scene.roster);
    const auto packed_roster=ar::wire::encode_compact(*scene.roster);
    CHECK(fixed_roster.size()==ar::wire::header+4*max_campaign_agents);
    CHECK(packed_roster.size()==ar::wire::header+max_campaign_agents);
    const auto full_size=scene_bytes.size()+fixed_roster.size()-packed_roster.size()-1;
    CHECK(full_size<=checkpoint_transfer::packet_limit);
    for(const std::size_t mtu:{576u,1400u}){
        const auto fragments=[mtu](std::size_t n){return (n+mtu-65)/(mtu-64);};
        CHECK(fragments(scene_bytes.size())<fragments(full_size));
    }
    const auto unpacked_roster=ar::wire::decode_compact(packed_roster.data(),packed_roster.size());
    CHECK(unpacked_roster&&unpacked_roster->rows==scene.roster->rows&&unpacked_roster->source_age_ms==37);
    CHECK(!ar::wire::decode(packed_roster.data(),packed_roster.size())); // ordinary OV18 never accepts compact bytes
    const auto reject_compact=[&](const Bytes& bytes){return !ar::wire::decode_compact(bytes.data(),bytes.size());};
    auto malformed=packed_roster;malformed[ar::wire::header]=1;CHECK(reject_compact(malformed)); // zero token delta
    malformed=packed_roster;malformed[ar::wire::header]=4;CHECK(reject_compact(malformed)); // zero life
    malformed=packed_roster;malformed[ar::wire::header]|=128u;
    malformed.insert(malformed.begin()+ar::wire::header+1,0);CHECK(reject_compact(malformed)); // overlong gap
    malformed=packed_roster;malformed.pop_back();CHECK(reject_compact(malformed)); // missing final life row
    malformed=packed_roster;malformed.push_back(5);CHECK(reject_compact(malformed)); // trailing gap
    malformed=packed_roster;std::fill_n(malformed.begin()+ar::wire::header,5,std::uint8_t(255));CHECK(reject_compact(malformed)); // overflow
    auto mixed=*scene.roster;mixed.rows.clear();
    mixed.rows={{max_campaign_agent_token-1,AgentLife::dead},{max_campaign_agent_token,AgentLife::retired}};
    auto edge=ar::wire::encode_compact(mixed);
    CHECK(!edge.empty());
    auto parsed_edge=ar::wire::decode_compact(edge.data(),edge.size());
    CHECK(parsed_edge&&parsed_edge->rows==mixed.rows);
    malformed=edge;malformed.back()=11;CHECK(reject_compact(malformed)); // positive delta two crosses exact 30-bit ceiling
    // Colliding lifetime slots cannot sneak through the new representation.
    malformed=edge;malformed.resize(ar::wire::header);
    ar::wire::put_gap(malformed,5);ar::wire::put_gap(malformed,std::uint32_t(max_campaign_agents*4+1));
    CHECK(reject_compact(malformed));
    auto sparse=scene;sparse.roster->rows.clear();sparse.living.clear();
    for(std::uint64_t id=1;id<=3;++id)sparse.roster->rows.emplace_back(id*(UINT64_C(1)<<27)+id,AgentLife::alive);
    sparse.living.push_back({sparse.roster->rows.front().first,19,{1,2,3},0});
    CHECK(ar::wire::encode_compact(*sparse.roster).empty()); // sparse long gaps would expand
    const auto sparse_bytes=rs::wire::encode(sparse);
    CHECK(!sparse_bytes.empty()&&sparse_bytes[2]==1);
    auto sparse_round=rs::wire::decode(sparse_bytes.data(),sparse_bytes.size());
    CHECK(sparse_round&&sparse_round->roster->rows==sparse.roster->rows&&sparse_round->living==sparse.living);
    auto malformed_scene=scene_bytes;malformed_scene[rs::wire::header]=2; // impossible gadget without animation block
    CHECK(!rs::wire::decode(malformed_scene.data(),malformed_scene.size()));
    malformed_scene=scene_bytes;malformed_scene[rs::wire::header]=128;CHECK(!rs::wire::decode(malformed_scene.data(),malformed_scene.size()));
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
    // A genuinely decoded complete OY4 can skip a lost generation without
    // introducing a hole: life state, current membership and real source
    // age still belong to ONE signed image. Older/replayed life cannot win.
    rs::Mirror packed_loss;
    CHECK(packed_loss.apply(*parsed_scene,42,receive));
    auto newer_scene=scene;newer_scene.serial=3;newer_scene.roster->sequence=3;
    newer_scene.roster->source_age_ms=125;newer_scene.roster->rows.front().second=AgentLife::dead;
    newer_scene.living.erase(newer_scene.living.begin());
    const auto newer_wire=rs::wire::encode(newer_scene);
    auto newer_image=rs::wire::decode(newer_wire.data(),newer_wire.size());
    CHECK(newer_image&&packed_loss.apply(*newer_image,42,receive+milliseconds(400)));
    CHECK(!packed_loss.apply(*parsed_scene,42,receive+milliseconds(450)));
    auto recovered=packed_loss.fresh(receive+milliseconds(450));
    CHECK(recovered&&recovered->roster->rows.size()==max_campaign_agents&&
          ar::life(recovered->roster,1)==AgentLife::dead&&recovered->roster->source_age_ms==125);
    CHECK(!packed_loss.fresh(receive+milliseconds(400+ar::ttl_ms-125)));
    auto revived=newer_scene;revived.serial=4;revived.roster->sequence=4;revived.roster->rows.front().second=AgentLife::alive;
    const auto revived_bytes=rs::wire::encode(revived);
    const auto revived_frame=rs::wire::decode(revived_bytes.data(),revived_bytes.size());
    CHECK(revived_frame&&!packed_loss.apply(*revived_frame,42,receive+milliseconds(500)));
    CHECK(scene_mirror.fresh(receive+milliseconds(ar::ttl_ms-38))&&!scene_mirror.fresh(receive+milliseconds(ar::ttl_ms-37)));
    // Genuine original actor stock loops attached to this exact singleton
    // OY parent, never a forged canonical NPC or independently guessed pose.
    using HostGait=party_gait::Gait;using HostHold=party_gait::Hold;
    auto animated_host=scene;
    animated_host.host_animation={HostGait::crouch_low_idle,Direction::forward,{HostHold::empty,0,true}};
    CHECK(rs::valid(animated_host)&&party_gait::cycle_name(HostGait::crouch_low_idle,Direction::forward)=="cr_idle_1");
    CHECK(party_gait::cycle_name(HostGait::sprint_left,Direction::left)=="norm_escape_ls_00");
    const auto animated_host_bytes=rs::wire::encode(animated_host);
    CHECK(animated_host_bytes[2]==4&&animated_host_bytes[rs::wire::header]==1&&animated_host_bytes.size()==scene_bytes.size()+20&&animated_host_bytes.size()<=checkpoint_transfer::packet_limit);
    const auto parsed_animation=rs::wire::decode(animated_host_bytes.data(),animated_host_bytes.size());
    CHECK(parsed_animation&&parsed_animation->host==scene.host&&parsed_animation->host_animation==animated_host.host_animation);
    auto wrong_animation=animated_host;wrong_animation.host.reset();CHECK(!rs::valid(wrong_animation));
    wrong_animation=animated_host;wrong_animation.host_animation.torso.crouch=false;CHECK(!rs::valid(wrong_animation));
    wrong_animation=animated_host;wrong_animation.host_animation.held=12;CHECK(!rs::valid(wrong_animation));
    wrong_animation=animated_host;wrong_animation.host_animation.gait=HostGait::sprint_left;CHECK(!rs::valid(wrong_animation));
    auto armed_animation=animated_host;
    armed_animation.host_animation={HostGait::standing_run,Direction::forward,{HostHold::run,1,false},65,77,3};
    CHECK(rs::valid(armed_animation)&&party_gait::valid(armed_animation.host_animation));
    armed_animation.host_animation.held_model=0;CHECK(!rs::valid(armed_animation));
    auto gadget_scene=animated_host;
    gadget_scene.host_gadgets.detector={section_id("detector_simple"),91,92,93,4};
    gadget_scene.host_gadgets.torch={{section_id("device_torch"),81,92,83,5},true,{0,0,10000}};
    const auto gadget_scene_bytes=rs::wire::encode(gadget_scene);
    CHECK(rs::valid(gadget_scene)&&gadget_scene_bytes[2]==4&&gadget_scene_bytes[rs::wire::header]==3&&gadget_scene_bytes.size()==animated_host_bytes.size()+party_gadget::wire::host_width);
    sparse.host_animation=animated_host.host_animation;
    const auto sparse_animated=rs::wire::encode(sparse);
    CHECK(sparse_animated[2]==2&&rs::wire::decode(sparse_animated.data(),sparse_animated.size()));
    sparse.host_gadgets=gadget_scene.host_gadgets;
    const auto sparse_gadgets=rs::wire::encode(sparse);
    CHECK(sparse_gadgets[2]==3&&rs::wire::decode(sparse_gadgets.data(),sparse_gadgets.size()));
    const auto gadget_read=rs::wire::decode(gadget_scene_bytes.data(),gadget_scene_bytes.size());
    CHECK(gadget_read&&gadget_read->host_gadgets==gadget_scene.host_gadgets);
    // Every original host tier fits the same authenticated OY byte layout.
    // Private guests remain Echo-only; no inventory or permission expands.
    for(const auto& type:std::array<std::pair<const char*,const char*>,4>{{{"detector_simple","DET_SIMP"},
        {"detector_advanced","DET_ADVA"},{"detector_elite","DET_ELIT"},{"detector_scientific","DET_SCIE"}}}){
        auto tier=gadget_scene;tier.host_gadgets.detector.section=section_id(type.first);
        CHECK(party_gadget::host_detector_class(tier.host_gadgets.detector.section,type.second));
        CHECK(rs::valid(tier)&&party_gadget::host_detector(tier.host_gadgets.detector));
        CHECK(party_gadget::detector(tier.host_gadgets.detector)==(tier.host_gadgets.detector.section==section_id("detector_simple")));
        const auto tier_bytes=rs::wire::encode(tier);CHECK(tier_bytes.size()==gadget_scene_bytes.size());
        const auto tier_read=rs::wire::decode(tier_bytes.data(),tier_bytes.size());
        CHECK(tier_read&&tier_read->host_gadgets==tier.host_gadgets);
    }
    CHECK(party_gadget::host_detector_class(section_id("detector_elite"),"D_ELITE ")&&
        !party_gadget::host_detector_class(section_id("detector_elite"),"DET_ADVA")&&
        !party_gadget::host_detector_class(section_id("custom_detector"),"DET_ELIT"));
    auto foreign_detector=gadget_scene;foreign_detector.host_gadgets.detector.section=section_id("custom_detector");CHECK(!rs::valid(foreign_detector));

    auto wrong_gadget=gadget_scene;wrong_gadget.host.reset();CHECK(!rs::valid(wrong_gadget));
    wrong_gadget=gadget_scene;wrong_gadget.host_gadgets.torch.on=false;CHECK(!rs::valid(wrong_gadget));
    wrong_gadget=gadget_scene;wrong_gadget.host_gadgets.torch.beam[2]=0; // on but exact dynamic beam unavailable
    CHECK(rs::valid(wrong_gadget)&&!wrong_gadget.host_gadgets.torch.has_beam());
    CHECK(party_gadget::capture_beam({0.f,0.f,1.f})&&!party_gadget::capture_beam({0.f,0.f,.1f}));
    rs::Mirror gadget_scene_mirror;CHECK(gadget_scene_mirror.apply(gadget_scene,42,receive));
    CHECK(gadget_scene_mirror.fresh(receive)->host->gadgets==gadget_scene.host_gadgets);
    rs::Mirror host_animation_mirror;CHECK(host_animation_mirror.apply(animated_host,42,receive));
    CHECK(host_animation_mirror.fresh(receive)->host->animation==animated_host.host_animation);
    auto withdrawn_animation=scene;withdrawn_animation.serial=2;withdrawn_animation.roster->sequence=2;
    CHECK(rs::wire::encode(withdrawn_animation)[2]==1);
    CHECK(host_animation_mirror.apply(withdrawn_animation,42,receive+milliseconds(200)));
    CHECK(!host_animation_mirror.fresh(receive+milliseconds(200))->host->animation.known());
    namespace rd=remote_live_scene::detail;namespace ni=native_npc_identity;
    namespace nc=native_combat;namespace np=native_npc_perception;namespace vo=visual_overlay;
    rd::Frame detail_request{rd::Op::subscribe,checkpoint,2,1,1,grant};detail_request.tag.fill(0x5a);
    const auto detail_request_bytes=rd::wire::encode(detail_request);
    CHECK(rd::wire::decode(detail_request_bytes.data(),detail_request_bytes.size())&&rd::channel(detail_request.op,detail_request.serial)==0);
    rd::Frame detail{rd::Op::snapshot,checkpoint,2,1,1,grant};detail.host_model=23;detail.tag.fill(0x5a);
    detail.identity=ni::Page{ni::Op::snapshot_community,rs::scope(grant.scope),1,1,0,{{1,19,29,AgentKind::stalker,UINT32_MAX,"Actual name",section_id("stalker")}}};
    nc::Row host_gear{nc::Domain::host,0,0,0,0,23,65,{vo::Kind::idle,0,77,1000,false},3,{1,2,3},0};
    nc::Row npc_gear{nc::Domain::npc,1,0,0,0,19,65,{vo::Kind::reload,81,77,1000,false},2,{1,2,3},0};
    host_gear.stock.weapon_mount=vo::WeaponMount{22,33,1,2,false}; // real original host-only attachment
    npc_gear.stock.reload_phase=vo::ReloadPhase{100,1000,1000,1};
    npc_gear.stock.weapon_mount=vo::WeaponMount{22,33,1,2,true};
    detail.gear=nc::Frame{nc::Op::weapon_mount_snapshot,rs::scope(grant.scope),1,{host_gear,npc_gear},{0,0}};
    detail.motion=np::Frame{np::Op::sight_snapshot,rs::scope(grant.scope),1,80,
        {{1,19,np::Engagement::unknown,false,np::CreatureCycle{81,100,1000,1000,false,1,false},{},{}}}};
    CHECK(rd::valid(detail));
    const auto detail_bytes=rd::wire::encode(detail);
    const auto decoded_detail=rd::wire::decode(detail_bytes.data(),detail_bytes.size());
    CHECK(decoded_detail&&decoded_detail->identity->rows==detail.identity->rows&&decoded_detail->gear->rows==detail.gear->rows&&
        decoded_detail->motion->rows==detail.motion->rows&&rd::channel(detail.op,detail.serial)==checkpoint_transfer::detail_channel);
    CHECK(!rd::wire::decode(detail_bytes.data(),detail_bytes.size()-1));
    auto wrong_detail=detail;wrong_detail.identity->rows[0].kind=AgentKind::mutant;CHECK(!rd::valid(wrong_detail));
    wrong_detail=detail;wrong_detail.identity->op=ni::Op::snapshot;CHECK(!rd::valid(wrong_detail));
    wrong_detail=detail;wrong_detail.motion->rows[0].engagement=np::Engagement::self;CHECK(!rd::valid(wrong_detail));
    wrong_detail=detail;wrong_detail.gear->rows[1].model++;CHECK(!rd::valid(wrong_detail));
    rd::Mirror details;CHECK(details.apply(detail,*initial,receive));
    CHECK(!details.apply(detail,*initial,receive+milliseconds(50)));
    auto projection=details.fresh(*initial,receive+milliseconds(100));
    CHECK(projection&&projection->names->rows[0].name=="Actual name"&&projection->names->rows[0].community==section_id("stalker")&&projection->combat.count(0)&&projection->combat.count(1)&&
        projection->cycles.at(1).age_ms==180);
    const auto* stock_host_mount=nc::match(projection->combat.at(0),nc::Domain::host,0,23);
    CHECK(stock_host_mount&&stock_host_mount->stock.weapon_mount==host_gear.stock.weapon_mount);
    const auto gear=projection->combat.at(1);const auto* row=nc::match(gear,nc::Domain::npc,1,19);
    CHECK(row&&row->addons==2&&row->stock.held_model==77&&nc::reload_phase_age(gear,row)==100);
    auto late=details.fresh(*initial,receive+milliseconds(500));
    CHECK(late&&late->combat.empty()&&late->cycles.empty()&&late->names->rows.size()==1);
    // A detail packet on the independent channel may arrive before its OY
    // parent. Do not display it or restart its age when the parent arrives.
    auto scene_after=scene;scene_after.serial=2;scene_after.roster->sequence=2;
    rs::Mirror parents;CHECK(parents.apply(scene,42,receive));
    rd::Mirror crossed;
    detail.serial=2;detail.scene=2;detail.identity->sequence=detail.gear->sequence=detail.motion->sequence=2;
    CHECK(crossed.receive(detail,parents.fresh(receive),1,receive+milliseconds(100)));
    auto not_yet=crossed.fresh(*initial,receive+milliseconds(100));CHECK(not_yet&&not_yet->names->rows.empty());
    CHECK(parents.apply(scene_after,42,receive+milliseconds(200)));
    auto parent=parents.fresh(receive+milliseconds(200));CHECK(parent&&crossed.on_scene(parent,2,receive+milliseconds(200)));
    // Independent OD can arrive ahead of two overlapping OY generations.
    // A newer page must not erase the other already-received exact future
    // parent's detail; install each only on its own complete parent and age
    // it from the real OD receipt, never the later OY arrival.
    auto future2=detail;future2.serial=21;
    future2.identity->sequence=future2.gear->sequence=future2.motion->sequence=21;
    future2.identity->rows[0].name="Second image";
    auto future3=future2;future3.scene=3;future3.serial=22;
    future3.identity->sequence=future3.gear->sequence=future3.motion->sequence=22;
    future3.identity->rows[0].name="Third image";future3.identity->rows[0].community=section_id("freedom");
    auto future_scene3=scene_after;future_scene3.serial=3;future_scene3.roster->sequence=3;
    rs::Mirror future_parents;CHECK(future_parents.apply(scene,42,receive));
    rd::Mirror overlapping;
    CHECK(overlapping.receive(future2,future_parents.fresh(receive),1,receive+milliseconds(100)));
    CHECK(overlapping.receive(future3,future_parents.fresh(receive),1,receive+milliseconds(150)));
    CHECK(overlapping.fresh(*initial,receive+milliseconds(151))->names->rows.empty());
    CHECK(future_parents.apply(scene_after,42,receive+milliseconds(200)));
    auto future_parent2=future_parents.fresh(receive+milliseconds(200));
    CHECK(future_parent2&&overlapping.on_scene(future_parent2,2,receive+milliseconds(200)));
    const auto second_projection=overlapping.fresh(*future_parent2,receive+milliseconds(210));
    CHECK(second_projection&&second_projection->names->rows[0].name=="Second image"&&
          second_projection->cycles.at(1).age_ms==190);
    CHECK(future_parents.apply(future_scene3,42,receive+milliseconds(400)));
    auto future_parent3=future_parents.fresh(receive+milliseconds(400));
    CHECK(future_parent3&&overlapping.on_scene(future_parent3,3,receive+milliseconds(400)));
    const auto third_projection=overlapping.fresh(*future_parent3,receive+milliseconds(410));
    CHECK(third_projection&&third_projection->names->rows[0].name=="Third image"&&third_projection->names->rows[0].community==section_id("freedom")&&
          third_projection->cycles.at(1).age_ms==340);
    // Explicit incomplete canonical census withdraws the staged evidence,
    // including pages for a future generation; no old page can revive it.
    rd::Mirror incomplete_future;
    CHECK(incomplete_future.receive(future2,*initial,1,receive+milliseconds(100)));
    CHECK(incomplete_future.receive(future3,*initial,1,receive+milliseconds(150)));
    CHECK(incomplete_future.on_scene({},2,receive+milliseconds(200)));
    CHECK(incomplete_future.on_scene(future_parent3,3,receive+milliseconds(400)));
    CHECK(incomplete_future.fresh(*future_parent3,receive+milliseconds(410))->names->rows.empty());
    // If the actual parent jumps over a generation, only the matching
    // newer bank may install; the skipped older one never supplies a row.
    rd::Mirror skipped_future;
    CHECK(skipped_future.receive(future2,*initial,1,receive+milliseconds(100)));
    CHECK(skipped_future.receive(future3,*initial,1,receive+milliseconds(150)));
    CHECK(skipped_future.on_scene(future_parent3,3,receive+milliseconds(400)));
    CHECK(skipped_future.fresh(*future_parent3,receive+milliseconds(410))->names->rows[0].name=="Third image");
    auto future4=future3;future4.scene=4;future4.serial=23;
    future4.identity->sequence=future4.gear->sequence=future4.motion->sequence=23;
    rd::Mirror bounded_future;
    CHECK(bounded_future.receive(future2,*initial,1,receive+milliseconds(100)));
    CHECK(bounded_future.receive(future3,*initial,1,receive+milliseconds(150)));
    CHECK(bounded_future.receive(future4,*initial,1,receive+milliseconds(160)));
    CHECK(bounded_future.on_scene(future_parent2,2,receive+milliseconds(200)));
    CHECK(bounded_future.fresh(*future_parent2,receive+milliseconds(210))->names->rows.empty());
    CHECK(bounded_future.on_scene(future_parent3,3,receive+milliseconds(400)));
    CHECK(bounded_future.fresh(*future_parent3,receive+milliseconds(410))->names->rows[0].name=="Third image");
    // Two disjoint pages of the same actual OY image arrive in reverse
    // order, even while the parent is not yet available. Their authenticated
    // ordinals occupy distinct ENet lanes and both retain original age.
    auto earlier_detail=detail;earlier_detail.serial=11;
    earlier_detail.identity->sequence=earlier_detail.gear->sequence=earlier_detail.motion->sequence=11;
    auto later_detail=earlier_detail;later_detail.serial=12;
    later_detail.identity->sequence=later_detail.gear->sequence=later_detail.motion->sequence=12;
    later_detail.host_model=0;later_detail.identity->rows[0].id=2;later_detail.identity->rows[0].name="Second native NPC";
    later_detail.gear->rows.clear();later_detail.gear->source_age_ms.clear();later_detail.motion->rows.clear();
    CHECK(rd::channel(earlier_detail.op,earlier_detail.serial)!=rd::channel(later_detail.op,later_detail.serial));
    static_assert(rd::max_pages==6&&checkpoint_transfer::detail_channels==6&&checkpoint_transfer::channel_count==12,
        "48 living NPCs fit six independent detail pages");
    for(std::size_t n=1;n<=rd::max_pages;++n){
        const auto channel=rd::channel(rd::Op::snapshot,n);
        CHECK(channel==checkpoint_transfer::detail_channel+n-1&&
            channel==rd::channel(rd::Op::snapshot,n+rd::max_pages)&&channel<checkpoint_transfer::death_channel);
        for(std::size_t j=n+1;j<=rd::max_pages;++j)CHECK(channel!=rd::channel(rd::Op::snapshot,j));
    }
    CHECK(rd::page_rank(0,5,6)==0&&rd::page_rank(1,5,6)==5&&rd::page_rank(2,5,6)==1&&rd::page_rank(5,5,6)==4);
    CHECK(rd::page_rank(0,4,5)==0&&rd::page_rank(1,4,5)==4&&rd::page_rank(2,4,5)==1&&rd::page_rank(4,4,5)==3);
    rd::Mirror reordered;
    CHECK(reordered.receive(later_detail,*initial,1,receive+milliseconds(100)));
    CHECK(reordered.receive(earlier_detail,*initial,1,receive+milliseconds(150)));
    CHECK(reordered.sequence()==12);
    CHECK(reordered.on_scene(parent,2,receive+milliseconds(200)));
    const auto both=reordered.fresh(*parent,receive+milliseconds(220));
    CHECK(both&&both->names->rows.size()==2&&both->names->rows[0].id==1&&both->names->rows[1].id==2&&
        both->cycles.at(1).age_ms==150&&both->combat.count(1));
    CHECK(!reordered.receive(earlier_detail,*parent,2,receive+milliseconds(230)));
    auto delayed_same_row=earlier_detail;delayed_same_row.serial=10;
    delayed_same_row.identity->sequence=delayed_same_row.gear->sequence=delayed_same_row.motion->sequence=10;
    delayed_same_row.identity->rows[0].name="older name";
    delayed_same_row.gear->rows.clear();delayed_same_row.gear->source_age_ms.clear();delayed_same_row.motion->rows.clear();
    CHECK(reordered.receive(delayed_same_row,*parent,2,receive+milliseconds(230)));
    const auto unchanged=reordered.fresh(*parent,receive+milliseconds(240));
    CHECK(unchanged&&unchanged->names->rows[0].name==earlier_detail.identity->rows[0].name&&
        unchanged->cycles.at(1).age_ms==170&&unchanged->combat.count(1));
    auto obsolete_parent=earlier_detail;obsolete_parent.scene=1;obsolete_parent.serial=13;
    obsolete_parent.identity->sequence=obsolete_parent.gear->sequence=obsolete_parent.motion->sequence=13;
    obsolete_parent.identity->rows[0].name="obsolete parent";
    CHECK(reordered.receive(obsolete_parent,*parent,2,receive+milliseconds(250)));
    const auto no_revival=reordered.fresh(*parent,receive+milliseconds(260));
    CHECK(no_revival&&no_revival->names->rows[0].name==earlier_detail.identity->rows[0].name&&
        no_revival->cycles.at(1).age_ms==190);
    projection=crossed.fresh(*parent,receive+milliseconds(220));
    CHECK(projection&&projection->cycles.at(1).age_ms==200);
    wrong_detail=detail;wrong_detail.serial=3;wrong_detail.identity->sequence=wrong_detail.gear->sequence=wrong_detail.motion->sequence=3;
    wrong_detail.gear->rows[1].cm[0]++;CHECK(!crossed.apply(wrong_detail,*parent,receive+milliseconds(230)));
    detail.serial=3;detail.identity->sequence=detail.gear->sequence=detail.motion->sequence=3;
    detail.gear->rows.clear();detail.gear->source_age_ms.clear();detail.motion->rows.clear();detail.motion->source_age_ms=0;
    CHECK(crossed.apply(detail,*parent,receive+milliseconds(240)));
    projection=crossed.fresh(*parent,receive+milliseconds(240));
    CHECK(projection&&projection->combat.empty()&&projection->cycles.empty()&&!projection->names->rows.empty());
    CHECK(crossed.on_scene({},3,receive+milliseconds(250)));
    projection=crossed.fresh(*parent,receive+milliseconds(250));CHECK(projection&&projection->names->rows.empty());
    namespace dd=remote_live_scene::death;namespace cp=corpse_pose;
    // The actual finite native death clip cannot be displayed until the
    // complete authoritative roster of that exact incarnation is dead.
    auto dead_scene=scene_after;dead_scene.serial=3;dead_scene.roster->sequence=3;
    dead_scene.roster->rows[0].second=AgentLife::dead;dead_scene.living.erase(dead_scene.living.begin());
    rs::Mirror death_parent;CHECK(death_parent.apply(scene_after,42,receive));
    dd::Frame death_request{dd::Op::subscribe,checkpoint,2,1,2,grant};death_request.tag.fill(0x5a);
    const auto death_request_bytes=dd::wire::encode(death_request);
    CHECK(dd::wire::decode(death_request_bytes.data(),death_request_bytes.size())&&dd::channel(death_request.op)==0);
    const auto death_clip=vo::clip_id("stand_death_0",vo::Kind::death);CHECK(death_clip);
    const nc::Row dying_row{nc::Domain::npc,1,0,0,0,19,0,{vo::Kind::death,death_clip,0,0,false},0,{1,2,3},0};
    dd::Frame death_frame{dd::Op::snapshot,checkpoint,2,1,3,grant};death_frame.tag.fill(0x5a);
    death_frame.dying=nc::Frame{nc::Op::timed_snapshot,rs::scope(grant.scope),1,{dying_row},{20}};
    death_frame.phases.push_back({np::CreatureCycle{death_clip,100,1000,1000,true,0,false},1});
    CHECK(dd::valid(death_frame));
    const auto death_bytes=dd::wire::encode(death_frame);const auto parsed_death=dd::wire::decode(death_bytes.data(),death_bytes.size());
    CHECK(parsed_death&&parsed_death->dying->rows==death_frame.dying->rows&&parsed_death->phases==death_frame.phases&&dd::channel(death_frame.op)==checkpoint_transfer::death_channel);
    CHECK(!dd::wire::decode(death_bytes.data(),death_bytes.size()-1));
    auto bad_death=death_frame;bad_death.phases[0].cycle.stop=false;CHECK(dd::wire::encode(bad_death).empty());
    bad_death=death_frame;bad_death.phases[0].cycle.clip++;CHECK(dd::wire::encode(bad_death).empty());
    dd::Mirror death_mirror;CHECK(death_mirror.receive(death_frame,death_parent.fresh(receive),2,receive+milliseconds(100)));
    CHECK(!death_mirror.fresh(*death_parent.fresh(receive),receive+milliseconds(100)));
    CHECK(death_parent.apply(dead_scene,42,receive+milliseconds(200)));
    auto death_image=death_parent.fresh(receive+milliseconds(200));
    CHECK(death_image&&death_mirror.on_scene(death_image,3,receive+milliseconds(200)));
    auto death_projection=death_mirror.fresh(*death_image,receive+milliseconds(220));
    CHECK(death_projection&&death_projection->dying->rows.size()==1&&death_projection->phases.at(1).age_ms==140);
    auto stale_death=death_mirror.fresh(*death_image,receive+milliseconds(580));
    CHECK(stale_death&&stale_death->dying->rows.empty());
    // An actual settled physical rig replaces the finite animation forever
    // for this incarnation, even if a later signed old clip is observed.
    const cp::Q identity_q{0,0,0,32767};
    const cp::Snapshot corpse{1,19,31,1,{1,2,3},identity_q,1,0,{{{0,0,0},identity_q}}};
    CHECK(cp::valid(corpse));
    bad_death=death_frame;bad_death.corpses={corpse};CHECK(!dd::valid(bad_death));
    auto corpse_frame=death_frame;corpse_frame.serial=2;corpse_frame.dying->sequence=2;
    corpse_frame.dying->rows.clear();corpse_frame.dying->source_age_ms.clear();corpse_frame.phases.clear();corpse_frame.corpses={corpse};
    const auto corpse_bytes=dd::wire::encode(corpse_frame);const auto parsed_corpse=dd::wire::decode(corpse_bytes.data(),corpse_bytes.size());
    CHECK(parsed_corpse&&parsed_corpse->corpses==corpse_frame.corpses&&death_mirror.receive(corpse_frame,death_image,3,receive+milliseconds(300)));
    death_projection=death_mirror.fresh(*death_image,receive+milliseconds(300));
    CHECK(death_projection&&death_projection->corpses->rows==corpse_frame.corpses&&death_projection->dying->rows.empty());
    // OF N and N+1 can both arrive before their separate OY lane.
    // Preserve the actual finite death for its parent until the actual
    // settled corpse's OWN complete parent arrives. No early death/corpse.
    auto next_dead_scene=dead_scene;next_dead_scene.serial=4;next_dead_scene.roster->sequence=4;
    auto future_corpse=corpse_frame;future_corpse.scene=4;
    rs::Mirror death_parents;CHECK(death_parents.apply(scene_after,42,receive));
    dd::Mirror overlapping_death;
    CHECK(overlapping_death.receive(death_frame,death_parents.fresh(receive),2,receive+milliseconds(100)));
    CHECK(overlapping_death.receive(future_corpse,death_parents.fresh(receive),2,receive+milliseconds(150)));
    CHECK(!overlapping_death.fresh(*death_parents.fresh(receive),receive+milliseconds(151)));
    CHECK(death_parents.apply(dead_scene,42,receive+milliseconds(200)));
    auto exact_dead3=death_parents.fresh(receive+milliseconds(200));
    CHECK(exact_dead3&&overlapping_death.on_scene(exact_dead3,3,receive+milliseconds(200)));
    const auto exact_death=overlapping_death.fresh(*exact_dead3,receive+milliseconds(220));
    CHECK(exact_death&&exact_death->dying->rows.size()==1&&exact_death->corpses->rows.empty()&&
          exact_death->phases.at(1).age_ms==140);
    CHECK(death_parents.apply(next_dead_scene,42,receive+milliseconds(400)));
    auto exact_dead4=death_parents.fresh(receive+milliseconds(400));
    CHECK(exact_dead4&&overlapping_death.on_scene(exact_dead4,4,receive+milliseconds(400)));
    const auto exact_corpse=overlapping_death.fresh(*exact_dead4,receive+milliseconds(420));
    CHECK(exact_corpse&&exact_corpse->corpses->rows==future_corpse.corpses&&exact_corpse->dying->rows.empty());
    auto old_revival=death_frame;old_revival.scene=4;old_revival.serial=3;old_revival.dying->sequence=3;
    CHECK(overlapping_death.receive(old_revival,exact_dead4,4,receive+milliseconds(430)));
    CHECK(overlapping_death.fresh(*exact_dead4,receive+milliseconds(430))->dying->rows.empty());
    dd::Mirror incomplete_death;
    CHECK(incomplete_death.receive(death_frame,*parent,2,receive+milliseconds(100)));
    CHECK(incomplete_death.receive(future_corpse,*parent,2,receive+milliseconds(150)));
    CHECK(incomplete_death.on_scene({},3,receive+milliseconds(200)));
    CHECK(incomplete_death.on_scene(exact_dead4,4,receive+milliseconds(400)));
    CHECK(!incomplete_death.fresh(*exact_dead4,receive+milliseconds(420)));
    dd::Mirror skipped_death;
    CHECK(skipped_death.receive(death_frame,*parent,2,receive+milliseconds(100)));
    CHECK(skipped_death.receive(future_corpse,*parent,2,receive+milliseconds(150)));
    CHECK(skipped_death.on_scene(exact_dead4,4,receive+milliseconds(400)));
    CHECK(skipped_death.fresh(*exact_dead4,receive+milliseconds(420))->corpses->rows==future_corpse.corpses);
    death_frame.serial=3;death_frame.dying->sequence=3;
    CHECK(death_mirror.receive(death_frame,death_image,3,receive+milliseconds(350)));
    death_projection=death_mirror.fresh(*death_image,receive+milliseconds(350));
    CHECK(death_projection&&death_projection->dying->rows.empty()&&death_projection->corpses->rows.empty());
    CHECK(death_mirror.on_scene({},4,receive+milliseconds(400))&&!death_mirror.fresh(*death_image,receive+milliseconds(400)));
    namespace rp=remote_live_scene::party;namespace pn=native_player_names;namespace os=observer_scene;
    rp::Frame party_request{rp::Op::subscribe,checkpoint,2,1,grant};party_request.tag.fill(0x5a);
    party_request.names=pn::Frame{ack,pn::Op::subscribe,1,0,"Actual Guest",{}};
    const auto party_request_bytes=rp::wire::encode(party_request);
    CHECK(rp::wire::decode(party_request_bytes.data(),party_request_bytes.size())&&rp::channel(party_request.op)==0);
    rp::Frame party_frame{rp::Op::snapshot,checkpoint,2,1,grant};party_frame.tag.fill(0x5a);
    party_frame.complete=true;party_frame.source_age_ms=20;
    party_frame.poses=os::Frame{token,grant.scope.grant,1,{{21,19,{10,20,30},9000,true,Direction::left},{22,23,{20,30,40},0,false,Direction::forward}}};
    party_frame.stamps={{3,55,88,10},{4,66,99,20}};
    const nc::Row other_gear{nc::Domain::companion,21,55,88,10,19,65,{vo::Kind::idle,0,77,1000,false},3,{10,20,30},9000};
    party_frame.gear=nc::Frame{nc::Op::timed_snapshot,rs::scope(grant.scope),1,{other_gear},{15}};
    party_frame.names=pn::Frame{ack,pn::Op::snapshot,1,1,"Actual Guest",{{0,23,"Actual Host"},{21,19,"Other One"},{22,23,"Other Two"}}};
    CHECK(rp::valid(party_frame));
    const auto party_bytes=rp::wire::encode(party_frame);const auto parsed_party=rp::wire::decode(party_bytes.data(),party_bytes.size());
    // Actual host + three guests: the two other guests' poses, equipment
    // and names form one full snapshot. This can't use the 576-MTU fast path.
    CHECK(party_bytes.size()>576u-64u&&party_bytes.size()<=rp::wire::limit);
    CHECK(parsed_party&&parsed_party->poses->rows==party_frame.poses->rows&&parsed_party->stamps==party_frame.stamps&&
        parsed_party->gear->rows==party_frame.gear->rows&&parsed_party->names->rows==party_frame.names->rows&&rp::channel(party_frame.op)==2);
    auto community_party=party_frame;community_party.names->op=pn::Op::snapshot_community;
    community_party.names->rows[0].community=section_id("stalker");community_party.names->rows[1].community=section_id("freedom");
    // Host and one guest are known; the other guest must not inherit their faction.
    const auto community_bytes=rp::wire::encode(community_party);
    CHECK(community_bytes.size()==party_bytes.size()+8*community_party.names->rows.size());
    const auto community_read=rp::wire::decode(community_bytes.data(),community_bytes.size());
    CHECK(community_read&&community_read->names->rows==community_party.names->rows);
    community_party.names->rows[1].nickname.clear();CHECK(rp::valid(community_party));
    community_party.names->op=pn::Op::snapshot;CHECK(!rp::valid(community_party));
    // Genuine already paid PM presentation, bound to actual subject
    // held model and own current recipient. No self mesh or remote hit.
    namespace pa=native_pm_presentation;
    auto paid=party_frame;paid.gear->rows[0].held=section_id("wpn_pm");paid.gear->rows[0].addons=0;
    paid.gear->rows[0].stock.kind=vo::Kind::fire;paid.gear->rows[0].stock.clip=vo::clip_id("norm_torso_1_attack_1",vo::Kind::fire);
    paid.stamps[0].action={4,77,pa::Kind::fire,40,false};paid.own_action={8,77,pa::Kind::reload,20,true};
    CHECK(rp::valid(paid));const auto paid_bytes=rp::wire::encode(paid);
    const auto paid_wire=rp::wire::decode(paid_bytes.data(),paid_bytes.size());
    CHECK(paid_wire&&paid_wire->stamps[0].action==paid.stamps[0].action&&paid_wire->own_action==paid.own_action);
    auto wrong_paid=paid;wrong_paid.stamps[0].action.held_model++;CHECK(!rp::valid(wrong_paid));
    wrong_paid=paid;wrong_paid.own_action.empty_reload=true;wrong_paid.own_action.kind=pa::Kind::fire;CHECK(!rp::valid(wrong_paid));
    rp::Mirror paid_mirror;CHECK(paid_mirror.apply(paid,receive));
    wrong_paid=paid;wrong_paid.serial=2;wrong_paid.poses->sequence=wrong_paid.gear->sequence=wrong_paid.names->sequence=2;
    wrong_paid.stamps[0].action.age_ms--;CHECK(!paid_mirror.apply(wrong_paid,receive+milliseconds(100)));
    wrong_paid.stamps[0].action=paid.stamps[0].action;wrong_paid.own_action.serial--;CHECK(!paid_mirror.apply(wrong_paid,receive+milliseconds(100)));
    wrong_paid.own_action=paid.own_action;wrong_paid.own_action.age_ms++;wrong_paid.stamps[0].action.age_ms++;
    CHECK(paid_mirror.apply(wrong_paid,receive+milliseconds(100)));
    auto fort=paid;fort.gear->rows[0].held=section_id("wpn_fort");fort.stamps[0].action.section=native_weapon::Section::fort;
    fort.own_action.section=native_weapon::Section::fort;
    CHECK(rp::valid(fort));const auto fort_bytes=rp::wire::encode(fort);CHECK(fort_bytes[2]==3&&paid_bytes[2]==2&&fort_bytes.size()==paid_bytes.size()+2*(fort.stamps.size()+1));
    const auto fort_read=rp::wire::decode(fort_bytes.data(),fort_bytes.size());CHECK(fort_read&&fort_read->stamps[0].action==fort.stamps[0].action&&fort_read->own_action==fort.own_action);
    // Raw native inventory remains unattached, while a true authored
    // original scope is visible on the held game model. This must not
    // withdraw a live paid companion or reject its genuine audio/animation.
    for(auto section:{native_weapon::Section::svd,native_weapon::Section::svu,native_weapon::Section::g36,native_weapon::Section::l85}){
        auto scoped=paid;scoped.stamps[0].action.section=section;scoped.own_action.section=section;
        scoped.gear->rows[0].held=pa::held_section(scoped.stamps[0].action);scoped.gear->rows[0].addons=1;
        CHECK(pa::matches_visual_addons(scoped.stamps[0].action,1)&&rp::valid(scoped));
        const auto scoped_bytes=rp::wire::encode(scoped);CHECK(scoped_bytes[2]==3);
        const auto scoped_read=rp::wire::decode(scoped_bytes.data(),scoped_bytes.size());
        CHECK(scoped_read&&scoped_read->gear->rows[0].addons==1&&scoped_read->stamps[0].action==scoped.stamps[0].action);
        auto forged_scope=scoped;forged_scope.gear->rows[0].addons=0;CHECK(!rp::valid(forged_scope));
        forged_scope.gear->rows[0].addons=3;CHECK(!rp::valid(forged_scope));
    }
    // An ordinary attachable scope slot is not an authored permanent scope.
    auto abakan=paid;abakan.stamps[0].action.section=native_weapon::Section::abakan;
    abakan.gear->rows[0].held=pa::held_section(abakan.stamps[0].action);abakan.gear->rows[0].addons=0;
    CHECK(pa::matches_visual_addons(abakan.stamps[0].action,0)&&rp::valid(abakan));
    abakan.gear->rows[0].addons=1;CHECK(!rp::valid(abakan));
    auto invented_pm_scope=paid;invented_pm_scope.gear->rows[0].addons=1;CHECK(!rp::valid(invented_pm_scope));
    // Genuine stock leg observation is an optional presentation field,
    // independent of the paid stock action on the other authored part.
    using Gait=party_gait::Gait;
    auto gait_frame=fort;
    gait_frame.stamps[0].gait=Gait::crouch_run;gait_frame.stamps[1].gait=Gait::standing_air;
    CHECK(rp::valid(gait_frame)&&party_gait::cycle_name(Gait::crouch_run,Direction::left)=="cr_run_ls_0");
    CHECK(party_gait::cycle_name(Gait::sprint,Direction::forward)=="norm_escape_00");
    CHECK(party_gait::cycle_name(Gait::standing_air,Direction::forward)=="norm_jump_idle");
    CHECK(!party_gait::matches(Gait::crouch_run,true,Direction::left,true,true,true,false));
    CHECK(!party_gait::matches(Gait::standing_air,true,Direction::forward,false,false,true,false));
    const auto gait_bytes=rp::wire::encode(gait_frame);
    CHECK(gait_bytes[2]==4&&gait_bytes.size()==fort_bytes.size()+gait_frame.stamps.size());
    const auto gait_read=rp::wire::decode(gait_bytes.data(),gait_bytes.size());
    CHECK(gait_read&&gait_read->stamps==gait_frame.stamps&&gait_read->own_action==fort.own_action);
    auto wrong_gait=gait_frame;wrong_gait.stamps[0].gait=Gait::sprint;
    CHECK(!rp::valid(wrong_gait)); // cannot sprint sideways
    wrong_gait=gait_frame;wrong_gait.stamps[0].gait=Gait(255);CHECK(!rp::valid(wrong_gait));
    rp::Mirror gait_mirror;CHECK(gait_mirror.apply(gait_frame,receive));
    CHECK(gait_mirror.fresh(receive)->stamps.at(21).gait==Gait::crouch_run);
    auto withdrawn_gait=gait_frame;
    withdrawn_gait.serial=2;withdrawn_gait.poses->sequence=withdrawn_gait.gear->sequence=withdrawn_gait.names->sequence=2;
    withdrawn_gait.stamps[0].gait=withdrawn_gait.stamps[1].gait=Gait::unknown;
    const auto withdrawn_bytes=rp::wire::encode(withdrawn_gait);CHECK(withdrawn_bytes[2]==3);
    CHECK(gait_mirror.apply(withdrawn_gait,receive+milliseconds(100)));
    CHECK(gait_mirror.fresh(receive+milliseconds(100))->stamps.at(21).gait==Gait::unknown);
    // Genuine stock ordinary torso hold independently follows the
    // actual same-row gear, not a received stance or a requested action.
    using Hold=party_gait::Hold;
    auto torso_frame=gait_frame;
    torso_frame.gear->rows[0].stock.kind=nc::Kind::idle;torso_frame.gear->rows[0].stock.clip=0;
    torso_frame.stamps[0].action={};
    torso_frame.stamps[0].torso={Hold::run,1,true};
    torso_frame.gear->rows.push_back({nc::Domain::companion,22,66,99,20,23,0,{vo::Kind::idle,0,0,1000,false},0,{20,30,40},0});
    torso_frame.gear->source_age_ms.push_back(20);
    torso_frame.stamps[1].torso={Hold::empty,0,false};
    CHECK(rp::valid(torso_frame));
    CHECK(party_gait::torso_name(torso_frame.stamps[0].torso)=="cr_torso_1_aim_3");
    CHECK(party_gait::torso_name(torso_frame.stamps[1].torso)=="norm_torso_0_aim_0");
    const auto torso_token=party_gait::unpack(party_gait::pack(torso_frame.stamps[0].torso));
    CHECK(!party_gait::unpack(255)&&torso_token&&*torso_token==torso_frame.stamps[0].torso);
    const auto torso_bytes=rp::wire::encode(torso_frame);
    CHECK(torso_bytes[2]==5&&torso_bytes.size()<=rp::wire::limit);
    const auto torso_read=rp::wire::decode(torso_bytes.data(),torso_bytes.size());
    CHECK(torso_read&&torso_read->stamps==torso_frame.stamps&&torso_read->own_action==gait_frame.own_action);
    auto wrong_torso=torso_frame;wrong_torso.stamps[0].torso={Hold::empty,0,true};
    CHECK(!rp::valid(wrong_torso)); // held row cannot claim empty hand
    wrong_torso=torso_frame;wrong_torso.stamps[0].torso={Hold::run,1,false};CHECK(!rp::valid(wrong_torso));
    wrong_torso=torso_frame;wrong_torso.gear->rows[0].stock.kind=nc::Kind::reload;
    CHECK(!rp::valid(wrong_torso)); // cannot overwrite paid/actual action
    rp::Mirror torso_mirror;CHECK(torso_mirror.apply(torso_frame,receive));
    CHECK(torso_mirror.fresh(receive)->stamps.at(21).torso==torso_frame.stamps[0].torso);
    const auto aged_hold=torso_mirror.fresh(receive+milliseconds(nc::view_ttl_ms));
    CHECK(aged_hold&&aged_hold->poses&&aged_hold->stamps.at(21).torso.hold==Hold::unknown);
    auto withdrawn_torso=torso_frame;
    withdrawn_torso.serial=2;withdrawn_torso.poses->sequence=withdrawn_torso.gear->sequence=withdrawn_torso.names->sequence=2;
    withdrawn_torso.stamps[0].torso=withdrawn_torso.stamps[1].torso={};
    const auto withdrawn_torso_bytes=rp::wire::encode(withdrawn_torso);CHECK(withdrawn_torso_bytes[2]==4);
    CHECK(torso_mirror.apply(withdrawn_torso,receive+milliseconds(nc::view_ttl_ms+10)));
    CHECK(torso_mirror.fresh(receive+milliseconds(nc::view_ttl_ms+10))->stamps.at(21).torso.hold==Hold::unknown);
    auto detector_frame=torso_frame;
    detector_frame.stamps[1].detector={section_id("detector_simple"),91,92,93,4};
    const auto detector_bytes=rp::wire::encode(detector_frame);
    CHECK(rp::valid(detector_frame)&&detector_bytes[2]==6&&detector_bytes.size()==torso_bytes.size()+detector_frame.stamps.size()*party_gadget::wire::mount_width);
    const auto detector_read=rp::wire::decode(detector_bytes.data(),detector_bytes.size());
    CHECK(detector_read&&detector_read->stamps==detector_frame.stamps);
    auto wrong_detector=detector_frame;wrong_detector.stamps[0].detector=detector_frame.stamps[1].detector;CHECK(!rp::valid(wrong_detector));
    wrong_detector=detector_frame;wrong_detector.stamps[1].detector.section=section_id("device_torch");CHECK(!rp::valid(wrong_detector));
    wrong_detector=detector_frame;wrong_detector.stamps[1].detector.section=section_id("detector_elite");CHECK(!rp::valid(wrong_detector));
    rp::Mirror detector_mirror;CHECK(detector_mirror.apply(detector_frame,receive));
    CHECK(detector_mirror.fresh(receive)->stamps.at(22).detector.present());
    CHECK(!detector_mirror.fresh(receive+milliseconds(nc::view_ttl_ms))->stamps.at(22).detector.present());
    // An actual managed paid reload phase is carried only by the exact
    // signed OG companion stamp. Ordinary OV9 still refuses this phase on
    // a companion, and a late local renderer cannot reset its native clip.
    {
        auto phased=detector_frame;
        phased.stamps[0].torso={};
        phased.stamps[0].action={9,77,pa::Kind::reload,40,false,native_weapon::Section::fort};
        phased.gear->rows[0].stock.kind=nc::Kind::reload;
        phased.gear->rows[0].stock.clip=vo::clip_id("cr_torso_1_reload_0",vo::Kind::reload);
        phased.stamps[0].reload_phase=vo::ReloadPhase{150,2200,1000,2};
        std::string max_name;for(unsigned i=0;i<24;++i)max_name+="\xd0\x90";
        phased.names->op=pn::Op::snapshot_community;phased.names->nickname=max_name;
        for(auto& row:phased.names->rows){row.nickname=max_name;row.community=section_id("stalker");}
        CHECK(rp::valid(phased));
        const auto phase_bytes=rp::wire::encode(phased);CHECK(!phase_bytes.empty()&&phase_bytes.size()<=rp::wire::limit&&phase_bytes[2]==7);
        const auto phase_read=rp::wire::decode(phase_bytes.data(),phase_bytes.size());
        CHECK(phase_read&&phase_read->stamps==phased.stamps&&!phase_read->gear->rows[0].stock.reload_phase&&phase_read->names->rows==phased.names->rows);
        auto legacy=phased.gear->rows[0];legacy.stock.reload_phase=phased.stamps[0].reload_phase;CHECK(!nc::valid(legacy));
        auto wrong=phased;wrong.stamps[0].action={};CHECK(!rp::valid(wrong));
        wrong=phased;wrong.stamps[0].reload_phase->part=5;CHECK(!rp::valid(wrong));
        wrong=phased;wrong.stamps[0].reload_phase->total_ms=4000;CHECK(!rp::valid(wrong));
        wrong=phased;wrong.gear->rows[0].stock.clip=0;CHECK(!rp::valid(wrong));
        wrong=phased;wrong.stamps[1].reload_phase=wrong.stamps[0].reload_phase;CHECK(!rp::valid(wrong));
        wrong=phased;wrong.stamps[0].reload_phase.reset();const auto old_phase_bytes=rp::wire::encode(wrong);CHECK(!old_phase_bytes.empty()&&old_phase_bytes[2]==6);
        rp::Mirror phase_mirror;CHECK(phase_mirror.apply(phased,receive));
        const auto phase_view=phase_mirror.fresh(receive+milliseconds(90));
        CHECK(phase_view&&phase_view->reload_phase_age_ms.at(21)==105);
        const auto* exact=nc::match(phase_view->gear,nc::Domain::companion,21,19);CHECK(exact);
        const auto local=rp::companion_overlay(*phase_view,exact);
        CHECK(local&&local->actual&&local->actual->reload_phase==phased.stamps[0].reload_phase&&
              local->reload_phase_sequence==1&&local->reload_phase_age_ms==105);
        const auto detached=*exact;CHECK(!rp::companion_overlay(*phase_view,&detached));
        const auto retired=phase_mirror.fresh(receive+milliseconds(nc::view_ttl_ms));
        CHECK(retired&&retired->reload_phase_age_ms.empty()&&!retired->stamps.at(21).reload_phase);
        auto advance=phased;advance.serial=2;advance.poses->sequence=advance.gear->sequence=advance.names->sequence=2;
        advance.stamps[0].action.age_ms+=100;advance.stamps[0].reload_phase->at_ms+=100;
        CHECK(phase_mirror.apply(advance,receive+milliseconds(100)));
        auto backwards=advance;backwards.serial=3;backwards.poses->sequence=backwards.gear->sequence=backwards.names->sequence=3;
        ++backwards.stamps[0].action.age_ms;--backwards.stamps[0].reload_phase->at_ms;
        CHECK(!phase_mirror.apply(backwards,receive+milliseconds(110)));
        backwards=advance;backwards.serial=3;backwards.poses->sequence=backwards.gear->sequence=backwards.names->sequence=3;
        ++backwards.stamps[0].action.age_ms;backwards.stamps[0].reload_phase->part=3;
        CHECK(!phase_mirror.apply(backwards,receive+milliseconds(120)));
        auto withdrawn=advance;withdrawn.serial=3;withdrawn.poses->sequence=withdrawn.gear->sequence=withdrawn.names->sequence=3;
        ++withdrawn.stamps[0].action.age_ms;withdrawn.stamps[0].reload_phase.reset();
        withdrawn.gear->rows[0].stock.kind=nc::Kind::idle;withdrawn.gear->rows[0].stock.clip=0;
        CHECK(phase_mirror.apply(withdrawn,receive+milliseconds(130)));
        backwards=phased;backwards.serial=4;backwards.poses->sequence=backwards.gear->sequence=backwards.names->sequence=4;
        backwards.stamps[0].action.age_ms=withdrawn.stamps[0].action.age_ms+1;
        CHECK(!phase_mirror.apply(backwards,receive+milliseconds(140))); // withdrawal did not erase high water
        ++backwards.stamps[0].action.serial;backwards.stamps[0].action.age_ms=1;
        CHECK(phase_mirror.apply(backwards,receive+milliseconds(150))); // only a new settled action may restart
    }

    auto wrong_section=fort;wrong_section.gear->rows[0].held=section_id("wpn_pm");CHECK(!rp::valid(wrong_section));
    wrong_section=fort;wrong_section.own_action.section=native_weapon::Section::ak74u_snag;CHECK(!rp::valid(wrong_section));
    auto changed_type=fort;changed_type.serial=3;changed_type.poses->sequence=changed_type.gear->sequence=changed_type.names->sequence=3;
    changed_type.stamps[0].action.age_ms+=2;changed_type.own_action.age_ms+=2;
    CHECK(!paid_mirror.apply(changed_type,receive+milliseconds(200))); // old serial cannot change stock section
    ++changed_type.stamps[0].action.serial;++changed_type.own_action.serial;
    CHECK(paid_mirror.apply(changed_type,receive+milliseconds(200)));
    CHECK(!rp::wire::decode(party_bytes.data(),party_bytes.size()-1));
    auto bad_party=party_frame;bad_party.poses->rows[0].visual=grant.scope.grant;CHECK(!rp::valid(bad_party));
    bad_party=party_frame;bad_party.stamps[1].slot=bad_party.stamps[0].slot;CHECK(!rp::valid(bad_party));
    bad_party=party_frame;bad_party.gear->rows[0].cm[0]++;CHECK(!rp::valid(bad_party));
    bad_party=party_frame;bad_party.names->rows[1].model++;CHECK(!rp::valid(bad_party));
    rp::Mirror party_mirror;
    CHECK(party_mirror.apply(party_frame,receive)&&!party_mirror.apply(party_frame,receive+milliseconds(100)));
    auto party_view=party_mirror.fresh(receive+milliseconds(90));
    CHECK(party_view&&party_view->poses->frame.rows.size()==2&&party_view->slots.at(21)==3&&party_view->stamps.at(21).role==88&&
        party_view->poses->received==receive&&party_view->poses->source_age_ms==20&&party_view->poses->nominal==rp::period&&
        pn::match(party_view->names,0,23)->nickname=="Actual Host"&&pn::match(party_view->names,21,19)->nickname=="Other One"&&
        nc::match(party_view->gear,nc::Domain::companion,21,19)->stock.held_model==77);
    CHECK(!party_mirror.fresh(receive+milliseconds(rp::view_ttl_ms-20)));
    // A real role disappears (or shared rollback withdraws it): do not
    // retain its mesh, name, or gun in the complete newer party projection.
    auto absent=party_frame;absent.serial=2;absent.poses->sequence=absent.gear->sequence=absent.names->sequence=2;
    absent.poses->rows.erase(absent.poses->rows.begin());absent.stamps.erase(absent.stamps.begin());
    absent.gear->rows.clear();absent.gear->source_age_ms.clear();absent.names->rows.erase(absent.names->rows.begin()+1);
    CHECK(party_mirror.apply(absent,receive+milliseconds(100)));
    party_view=party_mirror.fresh(receive+milliseconds(100));
    CHECK(party_view&&party_view->poses->frame.rows.size()==1&&!party_view->slots.count(21)&&!pn::match(party_view->names,21,19));
    // Same durable authenticated display slot, different real incarnation
    // after a reconnect; the old grant / body / role cannot reappear.
    auto rejoined=party_frame;rejoined.serial=3;rejoined.poses->sequence=rejoined.gear->sequence=rejoined.names->sequence=3;
    rejoined.poses->rows.erase(rejoined.poses->rows.begin());
    rejoined.poses->rows.push_back({31,19,{10,20,30},9000,false,Direction::forward});
    rejoined.stamps={{4,66,99,21},{3,75,105,1}};
    rejoined.gear->rows.clear();rejoined.gear->source_age_ms.clear();
    rejoined.names->rows.erase(rejoined.names->rows.begin()+1);rejoined.names->rows.push_back({31,19,"Other One"});
    CHECK(party_mirror.apply(rejoined,receive+milliseconds(200)));
    party_view=party_mirror.fresh(receive+milliseconds(200));CHECK(party_view&&party_view->slots.at(31)==3&&!party_view->slots.count(21));
    party_frame.serial=4;party_frame.poses->sequence=party_frame.gear->sequence=party_frame.names->sequence=4;
    CHECK(!party_mirror.apply(party_frame,receive+milliseconds(220)));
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
    namespace rw=remote_live_weather;
    rw::Frame env_request{rw::Op::subscribe,checkpoint,2,1,grant};env_request.tag.fill(0x5a);
    const auto env_request_bytes=rw::wire::encode(env_request);
    CHECK(rw::wire::decode(env_request_bytes.data(),env_request_bytes.size())&&rw::channel(env_request.op)==0);
    EnvironmentState sky;sky.level=42;sky.revision=7;sky.sky_ms=environment_day-100;sky.clock_ms=environment_day-150;
    sky.factor_milli=2500;sky.clock_factor_milli=3000;sky.remaining_ms=600;sky.frame_key={1,2};sky.frame_ms={environment_day-200,400};
    sky.cycle="clear";sky.effect="fx_surge_day_3";
    rw::Frame env_sample{rw::Op::snapshot,checkpoint,2,1,grant,sky,40};env_sample.tag.fill(0x5a);
    auto env_bytes=rw::wire::encode(env_sample);const auto loaded_sky=rw::wire::decode(env_bytes.data(),env_bytes.size());
    CHECK(loaded_sky&&loaded_sky->sky&&*loaded_sky->sky==sky&&rw::channel(env_sample.op)==checkpoint_transfer::weather_channel);
    CHECK(!rw::wire::decode(env_bytes.data(),env_bytes.size()-1));
    auto invalid_env=env_request;invalid_env.sky=sky;CHECK(rw::wire::encode(invalid_env).empty());
    invalid_env=env_sample;invalid_env.source_age=rw::max_source_age+1;CHECK(rw::wire::encode(invalid_env).empty());
    rw::Mirror env_mirror;CHECK(!env_mirror.apply(env_sample,41,receive));
    CHECK(env_mirror.apply(env_sample,42,receive)&&!env_mirror.apply(env_sample,42,receive+milliseconds(10)));
    auto projected=env_mirror.fresh(receive+milliseconds(40));
    CHECK(projected&&projected->timing.sky_ms==100&&projected->timing.clock_ms==90&&projected->timing.remaining_ms==400);
    CHECK(!environment_visual_current(sky,env_mirror.fresh(receive+milliseconds(300))->timing));
    CHECK(!env_mirror.fresh(receive+rw::ttl-milliseconds(40)));
    ++env_sample.serial;CHECK(!env_mirror.apply(env_sample,42,receive+milliseconds(500))); // duplicate host source not fresh
    ++env_sample.sky->revision;env_sample.sky->effect.clear();env_sample.sky->remaining_ms=0;
    CHECK(env_mirror.apply(env_sample,42,receive+milliseconds(500))&&env_mirror.fresh(receive+milliseconds(500)));
    // Legacy v1 remains byte-identical; v2 adds only exact stock phase and
    // recipient-specific settled outcome. Expiry never extends from sky renewal.
    env_request.stage_protocol=true;auto phase_req=rw::wire::encode(env_request);
    CHECK(phase_req[2]==2&&rw::wire::decode(phase_req.data(),phase_req.size())->stage_protocol);
    auto phase_frame=env_sample;phase_frame.stage_protocol=true;phase_frame.sky=sky;phase_frame.sky->revision=11;phase_frame.serial=11;
    phase_frame.stage=rw::Stage{147,200,15};phase_frame.outcome=rw::Outcome{22,grant.solved.step,rw::OutcomeKind::covered,1650};
    const auto phase_bytes=rw::wire::encode(phase_frame);auto decoded_phase=rw::wire::decode(phase_bytes.data(),phase_bytes.size());
    CHECK(decoded_phase&&decoded_phase->stage&&decoded_phase->stage->phase==147&&decoded_phase->outcome&&decoded_phase->outcome->kind==rw::OutcomeKind::covered);
    auto invalid_phase=phase_frame;invalid_phase.stage_protocol=false;CHECK(rw::wire::encode(invalid_phase).empty());
    invalid_phase=phase_frame;invalid_phase.outcome->step++;CHECK(rw::wire::encode(invalid_phase).empty());
    invalid_phase=phase_frame;invalid_phase.stage->phase=190;CHECK(rw::wire::encode(invalid_phase).empty());
    rw::HostExtras extras;const auto& ownid=grant.scope.identity;
    extras.outcomes[0]=rw::HostOutcome{ownid.member,ownid.birth,ownid.native_client,ownid.id,*phase_frame.outcome};
    CHECK(rw::personal(extras,grant));auto wrong_owner=grant;wrong_owner.scope.identity.birth++;CHECK(!rw::personal(extras,wrong_owner));
    rw::Mirror phase_mirror;CHECK(phase_mirror.apply(phase_frame,42,receive));
    CHECK(phase_mirror.fresh(receive)->outcome&&phase_mirror.fresh(receive)->stage);
    CHECK(!phase_mirror.fresh(receive+milliseconds(100))->outcome&&phase_mirror.fresh(receive+milliseconds(100))->stage);
    // v3 preserves the actual original rumble setter branch, v2 cannot
    // claim a scalar it never carried.
    auto av_frame=phase_frame;av_frame.av_protocol=true;av_frame.stage->rumble=rw::RumbleGain::initial;
    auto av_bytes=rw::wire::encode(av_frame);auto decoded_av=rw::wire::decode(av_bytes.data(),av_bytes.size());
    CHECK(decoded_av&&decoded_av->av_protocol&&rw::rumble_gain(*decoded_av->stage)==std::optional<float>(.25f));
    av_frame.stage->rumble=rw::RumbleGain::phase;CHECK(rw::rumble_gain(*av_frame.stage)==std::optional<float>(float(147./180.)));
    av_frame.av_protocol=false;CHECK(rw::wire::encode(av_frame).empty());
    av_frame.stage->rumble=rw::RumbleGain::unknown;CHECK(!rw::rumble_gain(*av_frame.stage)&&!rw::wire::encode(av_frame).empty());
    std::cout<<"typed exact OV4 input receipt, closed axes, bounded sample/edge lifetime and anti-replay\n";
}
