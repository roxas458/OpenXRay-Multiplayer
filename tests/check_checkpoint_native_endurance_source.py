#!/usr/bin/env python3
"""The immutable transfer deadline must not terminate an admitted moving party."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]
wire=(root/'net/src/checkpoint_transfer_impl.inc').read_text()
core=(root/'core/include/oxrmp/checkpoint_transfer.hpp').read_text()

def section(start,end):
    return wire[wire.index(start):wire.index(end,wire.index(start))]

def require(src,*items):
    for item in items:
        assert item in src,item

# The transfer and native pending/reservation budgets remain bounded.
timing=(root/'core/include/oxrmp/checkpoint_preflight_timing.hpp').read_text()
require(timing,'hard_timeout=std::chrono::minutes(20)')
require(core,'#include "oxrmp/checkpoint_preflight_timing.hpp"','native_request_timeout=std::chrono::seconds(120)','proof_ms=2500')
client=section('bool checkpoint_client_current(','static remote_member_auth::Scope')
require(client,'now-started>=ct::hard_timeout&&!checkpoint_native_guest_continuation(now)',
        '!checkpoint_native.current(now)','!checkpoint_load.current(now,true)','!checkpoint_context_hold.current(now,true)',
        '!checkpoint_motion_guest_open(now)','!checkpoint_guest_actor_open(now)','checkpoint_live&&checkpoint_live->live()')
host=section('void flush_checkpoint_transfer(','bool service_checkpoint_transfer(') if wire.find('bool service_checkpoint_transfer(')>wire.find('void flush_checkpoint_transfer(') else wire[wire.index('void flush_checkpoint_transfer('):]
host_current=section('bool checkpoint_host_row_current(','void checkpoint_reap_expired_host_rows(')
require(host_current,'now-row.started>=ct::hard_timeout&&!checkpoint_native_host_continuation(peer,row,now)',
        'checkpoint_source_current()','!row.native.current(now)','!checkpoint_motion_host_open(row,now)',
        '!checkpoint_pending_link_open(row,now)','!checkpoint_actor_row_open(row,now)','!row.context_hold.current(now,false)',
        'peer->state!=ENET_PEER_STATE_CONNECTED')
require(host,'checkpoint_source_current()','checkpoint_revoke()','checkpoint_host_row_current(peer,row,now)','checkpoint_drop(peer)')
# The only deadline exception is a live installed real role on the same socket
# and immutable selection, with exact signed confirmed ACK/native source proof.
# Host-only transport retention may bridge the original 750ms ACK TTL while
# the independent actual native heartbeat/role/body remain live; no new input.
guest=section('bool checkpoint_native_guest_continuation(','bool checkpoint_pending_link_open(')
require(guest,'remote->host!=host','remote->state!=ENET_PEER_STATE_CONNECTED','checkpoint_phase!=ct::Phase::complete',
        'native.phase!=CheckpointNativePhase::active','!native.current(now)','!checkpoint_live->live()',
        '!checkpoint_motion_guest_open(now)','!checkpoint_guest_actor_open(now)','checkpoint_guest_grant()',
        'control.owner.same(*actor.local)','bootstrap::same(control.admitted,checkpoint_guest_link->offer)',
        'rm::matched_offer(checkpoint_selected->offer,control.admitted)','!control.acknowledged',
        'now-control.ack_at>=rm::source_ttl','nr::follows(actor.ack_role->scope,ack.grant.scope)',
        'nr::follows(ack.grant.scope,live.grant.scope)','ack.grant.scope.identity.member==grant->binding().player()')
host_gate=section('bool checkpoint_native_host_continuation(','bool checkpoint_motion_send(')
require(host_gate,'peer->host!=checkpoint_listener','peer->state!=ENET_PEER_STATE_CONNECTED',
        'row.native.phase!=CheckpointNativePhase::active','!row.pending_link->armed','!row.control.lane',
        '!checkpoint_motion_host_open(row,now)','!checkpoint_pending_link_open(row,now)','!checkpoint_actor_row_open(row,now)',
        '!lane.lease.same_lifetime(lease)','!checkpoint_actor_eligible(row,lease,&lane.member,now)',
        'actor.role_source->same(lane.role)','actor.solved_source->same(lane.body)',
        'lane.confirmed_acks[ack.sequence%lane.confirmed_acks.size()]',
        'rm::retain_confirmed_transport(*confirmed,ack,lane.acknowledged->at,lane.ack_at,now)',
        'nr::follows(ack.scope,*current)','ack.solved.role==lane.solved.role')
for src in (guest,host_gate):
    assert 'at.store' not in src and 'changed=' not in src and 'heartbeat=' not in src
assert wire.count('ct::hard_timeout')==2
# Do not hide a current authenticated actor on the public inspection path at
# 20 min or count a stale row between polls. Reuse the transport's complete
# predicate, including its narrowly gated active-native exception.
endpoint=(root/'net/src/checkpoint_transfer_endpoint.inc').read_text()
roster=endpoint.split('Endpoint::attached_checkpoint_transfer_peer_count(',1)[1].split('bool Endpoint::',1)[0]
require(roster,'attached_checkpoint_transfer_listener(owner)','item.first->host==p_->checkpoint_listener',
        'checkpoint_host_row_current(item.first,row,now)','checkpoint_host_grant(row)')
assert 'hard_timeout' not in roster
# The receive loop must expire the host row using the same read-only
# predicate as flush BEFORE any queued message can update row.activity.
# This matters after a stalled host poll: a queued selection/auth response
# could otherwise refresh an old 120 s/15 s lease before expiry ran.
receive=section('bool service_checkpoint_transfer(','bool flush_checkpoint_pending_link(')
gate=host_current
ordered=(
    'std::unique_ptr<ENetPacket',
    'if(server)',
    'checkpoint_peers.find(e.peer)',
    'checkpoint_host_row_current(e.peer,found->second,Clock::now())',
    'checkpoint_drop(e.peer)',
    'remote_native_motion::wire::prefix',
    'checkpoint_host_frame',
)
at=0
for token in ordered:
    at=receive.index(token,at)+len(token)
assert 'checkpoint_host_row_current(peer,row,now)' in host
for token in ('ct::selected_timeout','ct::idle_timeout','ct::hard_timeout','now<row.started','now<row.activity',
              'row.load.reserved()','row.context_hold.reserved()','row.link.mark().alive()'):
    assert token in gate,token
for token in ('row.activity=','row.started=','at.store','heartbeat='):
    assert token not in gate,token
# Free a stale row before the next handshake is processed; keep the exact
# three-member bound and authenticate a replacement normally.
reap=section('void checkpoint_reap_expired_host_rows(','bool service_checkpoint_transfer(')
require(reap,'checkpoint_peers.begin()','auto current=it++','!checkpoint_host_row_current(peer,current->second,now)','checkpoint_drop(peer)')
assert 'checkpoint_host_grant' not in reap and 'checkpoint_revoke' not in reap and 'reserve_checkpoint_member' not in reap
dispatch=section('bool service_checkpoint_transfer(','bool flush_checkpoint_pending_link(')
require(dispatch,'!checkpoint_peer_address(e.peer)','checkpoint_peers.size()>=bootstrap::max_managed_guests')
attached=wire[wire.index('void poll_attached_checkpoint_transfer()'):]
assert attached.index('checkpoint_reap_expired_host_rows(Clock::now())')<attached.index('enet_host_service(checkpoint_listener')
standalone=(root/'net/src/endpoint.cpp').read_text().split('std::vector<Message> Endpoint::poll()',1)[1]
assert standalone.index('if(p_->server)p_->checkpoint_reap_expired_host_rows(poll_at)')<standalone.index('enet_host_service(p_->host,&checkpoint_event')
print('CHECKPOINT_NATIVE_ENDURANCE_SOURCE_OK long active native role only; exact socket/credential/receipt/role/ACK fences retained; pending deadlines unchanged')

# The host can keep the previously verified real socket during an asymmetric
# retransmission AFTER 20 minutes, but only within the existing proof age.
# Retention is not an ACK renewal, input authorization or guest display TTL.
motion=(root/'core/include/oxrmp/remote_native_motion.hpp').read_text()
gate=motion.split('inline bool retain_confirmed_transport(',1)[1].split('using ConfirmedAcks',1)[0]
require(gate,'checkpoint_transfer::proof_ms','receipt.ack.op==nr::Op::acknowledge','receipt.ack.sequence==issued.sequence',
        'receipt.ack.solved==issued.solved','nm::exact_scope(receipt.ack.scope,issued.scope)',
        'receipt.issued==issued_at&&receipt.received==arrived_at','ack_fresh(arrived_at,issued_at,arrived_at)',
        'now>=issued_at&&now>=arrived_at&&now-issued_at<grace&&now-arrived_at<grace')
assert wire.count('retain_confirmed_transport(')==1 and 'retain_confirmed_transport' not in guest
host_input=section('bool checkpoint_motion_host_frame(','bool checkpoint_motion_guest_frame(')
require(host_input,'rm::ack_fresh(now,lane.acknowledged->at,lane.ack_at)','rm::confirmed_wish','lane.motion.push')
for path in ('checkpoint_native_inventory_impl.inc','checkpoint_native_dialogue_impl.inc','checkpoint_native_load_vote_impl.inc',
             'checkpoint_native_sleep_impl.inc','checkpoint_native_scene_impl.inc'):
    assert 'retain_confirmed_transport' not in (root/'net/src'/path).read_text()
fixture=(root/'tests/native_guest_motion_input.cpp').read_text()
require(fixture,'retain_confirmed_transport(old_confirmed,old_grant,old_issue,old_arrival,gap)',
        '!rm::ack_fresh(gap,old_issue,old_arrival)', '!rm::retain_confirmed_transport(old_confirmed,old_grant,old_issue,old_arrival,expiry)',
        '++wrong_retained.ack.scope.identity.birth','++wrong_retained.ack.solved.role','++wrong_retained.ack.scope.identity.member[0]')
print('CHECKPOINT_LONG_HOST_OR_ACK_GAP_SOURCE_OK existing confirmed role socket only within original proof deadline; unchanged 750ms actual gameplay and guest freshness')
