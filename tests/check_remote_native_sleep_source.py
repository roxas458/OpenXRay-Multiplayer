"""Static stock shared sleep integration: no compiler, network or game."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]
def read(p):return (root/p).read_text(encoding="utf-8-sig")
def ordered(s,*tokens):
    i=0
    for token in tokens:
        assert token in s[i:], token
        i=s.index(token,i)+len(token)
a="adapters/openxray16/"
h=read("core/include/oxrmp/remote_native_sleep.hpp")
ordered(h,"native_guest_role","struct Frame","wire::codec::token_ok","f.checkpoint==f.native","f.ack.op==nr::Op::acknowledge",
        "f.op==Op::answer","Vote::consented","Vote::declined","inline bool advances","next.ticket>old.ticket",
        "namespace wire","d[0]=='O'&&d[1]=='S'&&d[2]==1","Bytes b{'O','S',1","checkpoint_digest::valid(f.tag)",
        "canonical=payload(f)")
state=read("net/src/checkpoint_native_sleep_state.inc");assert "CheckpointLoadVoteMember" in state and "native_party_sleep::Ballot" in state
n=read("net/src/checkpoint_native_sleep_impl.inc")
ordered(n,"checkpoint_sleep_active()","ballots[n].blocked()","checkpoint_sleep_member","same_lifetime(lane.lease)","checkpoint_transfer::same",
        "member.owner.same(row.native.owner)","checkpoint_sleep_roster_current","checkpoint_load_vote_cohort(now,require_fresh)","actual->size()!=sleep.members.size()",
        "a.lease.same_lifetime(b.lease)","a.owner.same(b.owner)")
ordered(n,"checkpoint_sleep_answer_current","remote_native_load_vote::confirmed_answer(row.control.lane->confirmed_acks,answer,current,now)","service_checkpoint_sleep","event.channelID!=0",
        "grant->verify","packet->serial!=peer.received+1","checkpoint_sleep_answer_current","packet->state.ticket<sleep.ticket","sleep.ballots[*member].answer",
        "grant->verify","packet->serial!=vote.received+1","rs::advances","submitted!=ns::Vote::consented","vote.last=*packet")
# A delayed reply to a cancelled offer cannot disconnect its original owner
# merely because the sender's motion ACK has aged out. Do not waive freshness
# for a pending ballot or a packet outside the original advertised interval.
server=n.split("if(server){",1)[1].split("if(event.peer!=remote",1)[0]
ordered(server,"checkpoint_host_grant(row)","packet->checkpoint==row.selected->offer.token",
        "packet->request!=row.native.request_serial","grant->verify","packet->serial!=peer.received+1",
        "checkpoint_sleep_refresh(now)","checkpoint_sleep_member(row,sleep)",
        "ns::Vote::cancelled","peer.first_pending","checkpoint_dialogue_host_ack(row,now,false)",
        "rs::cancelled_reply(*peer.first_pending,*packet,sleep.ballots[*member].state(),*retained)","peer.received=packet->serial;return true;",
        "checkpoint_dialogue_host_ack(row,now)","checkpoint_sleep_answer_current","sleep.ballots[*member].answer")
ordered(h,"bool cancelled_reply","valid(answer)","answer.op==Op::answer","closed.vote==Vote::cancelled",
        "closed.ticket==answer.state.ticket","closed.hours==answer.state.hours","prompt.ticket==closed.ticket",
        "follows_ack(prompt.ack,answer.ack)","follows_ack(answer.ack,current)")
late=server.split("ns::Vote::cancelled",1)[1].split("const auto ack=checkpoint_dialogue_host_ack(row,now)",1)[0]
assert ".answer(" not in late and ".finish(" not in late and ".begin(" not in late
ordered(n[n.index("bool flush_checkpoint_sleep"):],"checkpoint_sleep_send(","if(sent)","state.vote==ns::Vote::pending",
        "transport.first_pending->ticket!=state.ticket","state.ticket,*ack","transport.last=state")
ep=read("net/src/checkpoint_native_sleep_endpoint.inc")
ordered(ep,"request_checkpoint_native_sleep","checkpoint_sleep_active()","checkpoint_native_load_vote_active()","checkpoint_load_vote_controls_clear",
        "checkpoint_load_vote_cohort(now)","expected.size()!=cohort->size()","sleep.ballots[n].request","motion.suspend_through",
        "begin_checkpoint_native_sleep","checkpoint_sleep_roster_current","sleep->ballots[*member].current(now)!=ns::Vote::consented",
        "ns::transition_party","ballot.begin","finish_checkpoint_native_sleep","ns::Vote::executing","ballot.finish(ticket,true)")
ordered(ep,"checkpoint_native_sleep_view","checkpoint_native_guest_receipt","owner.scene.same(receipt->install_lifetime())","rs::follows_ack",
        "answer_checkpoint_native_sleep","checkpoint_native_sleep_view(owner)","state.submitted!=ns::Vote::pending",
        "checkpoint_sleep_send","state.submitted=answer.vote")
transport=read("net/src/checkpoint_transfer_impl.inc")
ordered(transport,"#include \"checkpoint_native_sleep_impl.inc\"","checkpoint_sleep_blocks(row)","motion.suspend_through",
        "if(checkpoint_sleep_active()){enet_peer_disconnect_now","remote_native_sleep::wire::prefix","service_checkpoint_sleep","flush_checkpoint_sleep")
assert "checkpoint_sleep_active()||!ticket" in read("net/src/checkpoint_native_load_vote_endpoint.inc")
for p in ("checkpoint_native_inventory_impl.inc","checkpoint_native_inventory_endpoint.inc","checkpoint_native_dialogue_impl.inc",
          "checkpoint_native_dialogue_endpoint.inc","native_guest_role_endpoint.inc","checkpoint_native_motion_endpoint.inc"):
    assert "checkpoint_sleep_blocks" in read("net/src/"+p)
owner=read(a+"remote_native_registry_owner.hpp")
ordered(owner,"sleep_condition_frame","condition_borrow_=true","condition_cohort_current()","owner_.frame","visit_sleep_party","visit_remote_sleep_party",
        "with_sleep_party","with_remote_sleep_party","cancel_sleep_plan","sleep_cancel_prepared","cancel_sleep_vote")
zone=read(a+"managed_sleep_zone.hpp")
ordered(zone,"const auto inspect=","same_solved_position","detail::prove","detail::inside","detail::watch",
        "remote_manual_load_required()","runtime().idle()","visit_sleep_party(inspect)","visit_managed_sensory_party(inspect)")
reg=read(a+"managed_sleep_registry.inc")
conditions=read(a+"remote_inventory_registry.inc")
ordered(conditions,"remote_condition_members","checkpoint_native_condition_party","rows_.begin()","remote_inventory_world","remote_inventory_receipt","acknowledged_motion",
        "remote_condition_row","solved_body_observation","verified_managed_motion_scope","living_health","sample->solved.step")
ordered(reg,"remote_sleep_members(){return remote_condition_members();}","remote_sleep_row","remote_condition_row(lease)",
        "stationary&&","remote_pending_mode_)return remote_sleep_row(lease,true)","sleep_inventory","remote_inventory_capture","complete_supply_scene(r)","r.managed->ruck->capture","managed_checkpoint_state(*state)")
ordered(reg,"with_remote_sleep_party","frame_active_=true","remote_sleep_party_current(expected)&&cb(*this,expected)&&remote_sleep_party_current(expected)",
        "visit_remote_sleep_party","remote_sleep_members","remote_sleep_row(member.lease,true)")
ordered(reg,"sleep_prepare(","sleep_inventory(*row,step)","bag->wounds->rows.empty()","bag->metabolism->radiation_bits","prepare_sleep",
        "sleep_commit(","commit_sleep(","set_health(","sleep_inventory(*row,step)","*actual==expected",
        "sleep_post_clock_current","sleep_wake_current","remote_sleep_row(lease,false)","solved->step<=settled_step","sleep_inventory(*row,step)",
        "sleep_cancel_prepared","request_checkpoint_native_sleep","checkpoint_native_sleep_vote","begin_checkpoint_native_sleep","finish_checkpoint_native_sleep")
native=read(a+"managed_sleep_native.hpp")
ordered(native,"bool callback2_seen_{}","row.remote","sleep_vote(row.lease,row.ticket)","owner.cancel_sleep_plan",
        "owner.cancel_sleep_vote","with_sleep_party(leases","remote_!=native_guest_host_runtime::remote_manual_load_required()",
        "remote_=native_guest_host_runtime::remote_manual_load_required()","native_remote_sleep_preflight_blocked",
        "sleep_prepare","sleep_request","gate.propose","sleep_begin","gate.begin","gate.authorize","gate.prepare_clock",
        "sleep_commit","sleep_post_clock_current","gate.applied","gate.end_clock","callback2_seen_=true","sleep_wake_current","sleep_finish","gate.finish")
assert "native_checkpoint_inputs_blocked(true,true)" in read(a+"party_rollback_runtime.inc")
scene=read(a+"remote_checkpoint_scene_owner.inc")
ordered(scene,"sleep_vote_=source_.socket->checkpoint_native_sleep_view(*own)","journal_.visible()","answer_checkpoint_native_sleep",
        "sleep_vote_sent_","close_bag=close_bag","SDL_SCANCODE_F6||key==SDL_SCANCODE_F7","conflicting active summaries",
        "sleep_vote_intent_=std::pair","SHARED SLEEP: F6 agree / F7 refuse")
assert "change_game_time" not in h+n+ep+scene
# Later OP1 guest-to-guest mutation must obey both sleep and load ballots.
for path in ('checkpoint_native_gift_endpoint.inc','checkpoint_native_gift_impl.inc'):
    body=(root/'net/src'/path).read_text()
    assert 'checkpoint_sleep_blocks' in body and 'native_party_sleep_ticket' not in body
print("REMOTE_NATIVE_SHARED_SLEEP_SOURCE_OK OS1 signed independent consent, complete active Handoff cohort, original single stock clock and per-owner wake/readback, no guessed clock or network mutation")

# No stale vote may reach the positive ballot-answer call.
stale=server.split('if(!ack||!checkpoint_sleep_answer_current',1)[1].split('if(offered.vote==ns::Vote::pending&&!checkpoint_sleep_cancel(offered.ticket))return false;',1)[0]
assert 'checkpoint_ordered_ack(row,packet->ack,ack,now)!=remote_native_motion::AckDisposition::stale' in stale
assert 'rs::matches_prompt(*peer.first_pending,*packet,offered)' in stale and '.answer(' not in stale
assert 'checkpoint_dialogue_guest_ack(now,false,false)' in n

# Never cancel a clean pre-clock proposal solely because a real existing
# member's ACK crossed the short TTL. The native stock execution/wake path
# and a stale received decision keep the original strict fences.
ordered(n,'checkpoint_sleep_refresh(', 'Vote::executing)executing=true',
        'checkpoint_sleep_roster_current(sleep,now,false)','executing&&exact&&checkpoint_sleep_roster_current(sleep,now)',
        'cohort_continuity(exact,fresh,executing)','checkpoint_load_vote_controls_clear(now,false)',
        'vote.expire(now,current)','checkpoint_sleep_cancel(sleep.ticket)')
ordered(ep,'checkpoint_native_sleep_vote(', 'checkpoint_sleep_refresh(now)', 'lease.same_lifetime(lease)',
        'sleep->ballots[n].current(now)', 'Vote::consented&&!p_->checkpoint_sleep_roster_current(*sleep,now)', 'vote=native_party_sleep::Vote::pending;',
        'begin_checkpoint_native_sleep','checkpoint_sleep_roster_current(*sleep,now)','sleep->ballots[*member].current(now)!=ns::Vote::consented',
        'ballot.begin','finish_checkpoint_native_sleep','checkpoint_sleep_roster_current(*sleep,now)','Vote::executing','ballot.finish(ticket,true)')
assert 'cohort_continuity' not in stale
print('REMOTE_NATIVE_SLEEP_ACK_GAP_SOURCE_OK pre-clock proposal retains only exact cohort, host readiness pending until every fresh ACK; executing clock remains strict')
