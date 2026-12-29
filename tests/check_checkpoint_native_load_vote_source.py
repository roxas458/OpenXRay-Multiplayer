#!/usr/bin/env python3
"""Active authenticated unanimous manual load permission; no stock load path."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
def read(n):return (r/n).read_text(encoding='utf-8-sig')
def require(src,*tokens):
    for t in tokens:assert t in src,t
core=read('core/include/oxrmp/remote_native_load_vote.hpp')
state=read('net/src/checkpoint_native_load_vote_state.inc')
impl=read('net/src/checkpoint_native_load_vote_impl.inc')
ep=read('net/src/checkpoint_native_load_vote_endpoint.inc')
wire=read('net/src/checkpoint_transfer_impl.inc')
require(core,"d[1]=='U'","'O','U',1",'vote_ttl=std::chrono::seconds(30)','enum class Phase','enum class Choice',
        'bootstrap::BaselineId target','count>choices_.size()','answer.target==state_.target','choices_[member]!=Choice::pending',
        'state_.phase=Phase::declined','++state_.accepted==state_.required','state_.phase=Phase::unanimous',
        'state_.phase!=Phase::unanimous||consumed_','consumed_=true','valid_answer','!s.accepted&&!s.required','canonical.size()!=n-32')
require(state,'CheckpointHostLoadVote','std::vector<CheckpointLoadVoteMember> members','attachment,source,pin','CheckpointLoadVotePeer','CheckpointLoadVoteGuest','Choice submitted')
require(impl,'checkpoint_load_vote_cohort','!members.empty()||!probes.empty()','host->peerCount','checkpoint_listener->peerCount',
        'peer->state!=ENET_PEER_STATE_CONNECTED','out.size()+skipped!=checkpoint_peers.size()',
        'checkpoint_dialogue_host_ack(row,now)','checkpoint_host_grant(row)','row.native.phase!=CheckpointNativePhase::active',
        'lane.lease.same_lifetime(*row.pending_link->armed)','lane.role.role_lifetime_matches(row.native.owner)',
        'same_party_actor','vote.pin.alive()','vote.attachment.same(checkpoint_attachment->owner)',
        'vote.source.same(checkpoint_source->native)','vote.current==checkpoint_source->base','checkpoint_load_vote_member(row->second,vote)',
        'seen[*index]','count==vote.members.size()','vote.ballot.expire(now)','checkpoint_load_vote_roster_current(vote,now)',
        'vote.ballot.cancel(vote.ballot.ticket())','checkpoint_load_vote_states_queued','sent->phase!=rv::Phase::unanimous',
        'grant.sign','grant->verify(ra::Direction::guest_to_host','grant->verify(ra::Direction::host_to_guest',
        'packet->state.ticket<vote.ballot.ticket()','packet->state.target==vote.ballot.target()',
        'vote.ballot.answer(*member,packet->state,now)','packet->state.local!=submitted','rv::advances(vote.last->state,packet->state)',
        '*transport.last==state&&(!rv::active(state.phase)')
require(ep,'begin_checkpoint_native_load_vote','const lifetime::Mark& pin','!pin.alive()','pin.same(row.owner)',
        'vote.pin=pin','checkpoint_load_vote_cohort(now)','checkpoint_load_vote_controls_clear(now)',
        'vote.ballot.begin(ticket,target,vote.members.size(),now)','motion.suspend_through','checkpoint_load_vote_last_ticket=ticket',
        'state.phase==rv::Phase::unanimous&&(!p_->checkpoint_load_vote_roster_current(*vote,now)||!p_->checkpoint_load_vote_states_queued(*vote))','state.phase=rv::Phase::voting',
        'vote->pin.alive()','p_->checkpoint_load_vote_roster_current(*vote,now)','p_->checkpoint_load_vote_states_queued(*vote)',
        'vote->ballot.consume(ticket,now)','checkpoint_native_guest_receipt()','owner.scene.same(receipt->install_lifetime())',
        'owner.socket.same(receipt->link_lifetime())','state.submitted!=rv::Choice::pending','state.submitted=choice')
require(wire,'remote_native_load_vote::wire::prefix','service_checkpoint_load_vote','flush_checkpoint_load_vote',
        'checkpoint_load_vote_refresh(now)','checkpoint_load_vote_blocks(row)','ballot.cancel(checkpoint_load_vote->ballot.ticket())')
require(read('net/src/native_guest_role_endpoint.inc'),'p_->checkpoint_load_vote_blocks(row)')
require(read('net/src/checkpoint_native_motion_endpoint.inc'),'p_->checkpoint_load_vote_blocks_guest()')
for file in ('checkpoint_native_inventory_impl.inc','checkpoint_native_inventory_endpoint.inc','checkpoint_native_dialogue_impl.inc','checkpoint_native_dialogue_endpoint.inc'):
    require(read('net/src/'+file),'checkpoint_load_vote_blocks(')
for src in (core,impl,ep):
    for forbidden in ('std::filesystem','KERNEL:start','load_game(','Console->Execute','session->join('):assert forbidden not in src,forbidden
require(read('tests/checkpoint_transfer_enet.cpp'),'normal member still present','primary.begin_checkpoint_native_load_vote(base,1,load_pin.mark())',
        'reader.answer_checkpoint_native_load_vote(source_local,1,true)','primary.commit_checkpoint_native_load_vote(1)&&!primary.commit_checkpoint_native_load_vote(1)',
        'reader.answer_checkpoint_native_load_vote(source_local,2,false)','load_pin.retire()')
print('CHECKPOINT_NATIVE_LOAD_VOTE_SOURCE_OK exact active host+guest cohort, independently pinned local target, signed unanimous consent and one-shot fence; no stock load')

require(core,'stock_map(std::uint64_t level)','cop_campaign_maps::adapters','level==campaign_level_id(adapter)','cop_campaign_maps::name_of(adapter).data()','current.game==Game::call_of_pripyat','stock_map(campaign_level_id(current.adapter))','stock_map(b.level)&&target_ok(b)')
require(ep,'rv::campaign_target(p_->profile,target)')
require(impl,'remote_native_load_vote::campaign_target(profile,vote.ballot.target())','rv::campaign_target(checkpoint_selected->offer.target,packet->state.target)')

# A live clean yes still needs an exact host-confirmed OR witness; a terminal
# late reply is drained only for its previously offered local prompt, never
# through the path that sets a member's choice or commits a game load.
require(core,'bool confirmed_answer(','follows_ack(answer,current)','confirmed[answer.sequence%confirmed.size()]',
        'native_guest_motion::exact_scope(row->ack.scope,answer.scope)','ack_fresh(now,row->issued,row->received)',
        'bool closed_answer(', 'closed.phase==Phase::declined||closed.phase==Phase::cancelled',
        'prompt.ticket==closed.ticket','closed.target==answer.state.target','follows_ack(prompt.ack,answer.ack)')
require(impl,'grant->verify(ra::Direction::guest_to_host','packet->serial!=peer.received+1',
        'checkpoint_load_vote_member(row,vote)','rv::closed_answer(', 'rv::confirmed_answer(row.control.lane->confirmed_acks',
        'transport.first_prompt=rv::Prompt{state.ticket,*ack}')
require(state,'std::optional<remote_native_load_vote::Prompt> first_prompt')
terminal=impl.split('if(member&&peer.first_prompt',1)[1].split('const auto ack=checkpoint_dialogue_host_ack',1)[0]
assert 'peer.received=packet->serial;return true;' in terminal and 'ballot.answer(' not in terminal
require(wire,'decision.kind==rm::AckDisposition::fresh','rm::ConfirmedAck{ack,issued->at,now}')

stale=impl.split('if(!ack||!row.control.lane||!rv::confirmed_answer',1)[1].split('if(vote.ballot.report().phase==rv::Phase::voting',1)[0]
require(stale,'checkpoint_ordered_ack(row,packet->ack,ack,now)!=remote_native_motion::AckDisposition::stale',
        'rv::matches_prompt(*peer.first_prompt,*packet,offered)','vote.ballot.cancel(offered.ticket)','peer.received=packet->serial;return true;')
assert 'ballot.answer(' not in stale and 'checkpoint_dialogue_guest_ack(now,false,false)' in impl

# Waiting OR gaps are not actual owner changes. A previously started ballot
# may retain only its frozen exact socket/member/owner/pin cohort while the
# original deadline and mutation barrier remain. Start, stale answer, new
# unanimous delivery and actual local consumption still require fresh ACK.
def ordered(s,*tokens):
    n=0
    for token in tokens:n=s.index(token,n)+len(token)
require(core,'bool cohort_continuity(', 'return exact&&(!irreversible||all_fresh);')
ordered(impl,'checkpoint_load_vote_cohort(Clock::time_point now,bool require_fresh=true,std::uint64_t pending_pair=0)',
        'checkpoint_dialogue_host_ack(row,now,require_fresh)', 'checkpoint_load_vote_roster_current(', 'vote.pin.alive()',
        'checkpoint_dialogue_host_ack(row->second,now,require_fresh)','checkpoint_load_vote_member(row->second,vote)',
        'checkpoint_load_vote_refresh(', 'vote.ballot.expire(now)', 'checkpoint_load_vote_roster_current(vote,now,false)',
        'vote.ballot.consumed()', 'fresh=consumed&&exact&&checkpoint_load_vote_roster_current(vote,now)',
        'cohort_continuity(exact,fresh,consumed)', 'checkpoint_load_vote_controls_clear(now,false)',
        'vote.ballot.cancel(vote.ballot.ticket())')
ordered(impl, 'bool flush_checkpoint_load_vote(', 'checkpoint_dialogue_host_ack(row,now)',
        'state.phase==rv::Phase::unanimous&&!checkpoint_load_vote_roster_current(vote,now)', 'checkpoint_load_vote_send(')
ordered(ep,'checkpoint_native_load_vote_state(', 'checkpoint_load_vote_refresh(now)', 'state.phase==rv::Phase::unanimous&&',
        '!p_->checkpoint_load_vote_roster_current(*vote,now)', '!p_->checkpoint_load_vote_states_queued(*vote)', 'state.phase=rv::Phase::voting',
        'bool Endpoint::commit_checkpoint_native_load_vote(', 'checkpoint_load_vote_roster_current(*vote,now)',
        'checkpoint_load_vote_states_queued(*vote)', 'vote->ballot.consume(ticket,now)')
assert 'cohort_continuity' not in stale # expired RECEIVED decision must still cancel, not use waiting-cohort retention
fixture=read('tests/native_party_sleep.cpp')
require(fixture,'waiting_load.begin(41,target,3,at)','rv::cohort_continuity(true,false,false)',
        '!rv::cohort_continuity(true,false,true)', 'waiting_load.report().accepted==2',
        'waiting_load.report().phase==rv::Phase::cancelled')
print('REMOTE_LOAD_VOTE_ACK_GAP_SOURCE_OK existing exact cohort only, no stale decision, no deadline extension or executable unanimous proof without fresh all-peer ACKs')
