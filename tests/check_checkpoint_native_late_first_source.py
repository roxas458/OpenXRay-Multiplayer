#!/usr/bin/env python3
"""Signed pending native trial notice, exact local retry acknowledgement only."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
def read(n):return (r/n).read_text(encoding='utf-8-sig')
def require(src,*tokens):
    for t in tokens:assert t in src,t
core=read('core/include/oxrmp/checkpoint_transfer.hpp')
codec=read('core/include/oxrmp/checkpoint_native_role_wire.hpp')
wire=read('net/src/checkpoint_transfer_impl.inc')
ep=read('net/src/checkpoint_native_late_first_endpoint.inc')
role=read('net/src/checkpoint_native_role_endpoint.inc')
require(core,'native_late_first_timeout=std::chrono::seconds(10)','class LateFirstNotice final','friend class ::oxrmp::Endpoint',
        'minimum_generation()','scene_.alive()&&link_.alive()','checkpoint_native_role_wire::late_first_bytes(notice_)',
        'native_late_first_notice,native_late_first_ack','f.op==Op::native_late_first_notice||f.op==Op::native_late_first_ack')
require(codec,'struct LateFirst','scope;std::uint64_t request{}','minimum_generation','checkpoint_digest::Digest nonce',
        '!f.request||!f.minimum_generation||!checkpoint_digest::valid(f.nonce)','scope_bytes(f.scope)','late_first_bytes(f)==b')
require(ep,'request.live()','actual_trial.alive()','minimum_generation<=request.offer().base.generation',
        'checkpoint_native_pending_control_current(request,lease,p_->checkpoint_source->native)','actual_trial.same(request.pending_)',
        'actual_trial.same(lease.body_lifetime())','actor.source->distinct(actual_trial)','actor.requested',
        'actor.solved_source||actor.role_source','nm::exact_scope(*actor.requested,role)','nr::follows(role,*current)',
        'remote_member_auth::fresh_challenge()','row->native.changed+ct::native_request_timeout',
        'late.trial.same(actual_trial)','late.notice.minimum_generation!=minimum_generation','ct::Op::native_late_first_notice',
        'checkpoint_signed_send(peer,*row,*grant','late.sent&&late.acknowledged','checkpoint_native_late_first_view',
        'actor.local->same(owner)','ct::LateFirstNotice notice','exact->same(notice)','late_first_guest->acknowledged',
        'ct::Op::native_late_first_ack','late.acknowledged=true;enet_host_flush')
require(wire,'checkpoint_late_first_host_open','row.native.phase!=CheckpointNativePhase::requested','!actor.solved_source&&!actor.role_source',
        'checkpoint_late_first_guest_matches','actor.local->scene.same(checkpoint_native.owner)','actor.local->socket.same(checkpoint_link->mark())',
        'actor.solved||actor.role','frame->op==ct::Op::native_late_first_ack','!row.late_first->sent||row.late_first->acknowledged',
        'late_first_bytes(row.late_first->notice)!=frame->bytes','row.late_first->acknowledged=true',
        'frame->op==ct::Op::native_late_first_notice','checkpoint_late_first_guest.emplace','Poll alone sends no ACK',
        'checkpoint_late_first_guest&&frame->op!=ct::Op::native_actor_context','!checkpoint_late_first_host_open(row,now)')
assert role.count('row->late_first||!p_->checkpoint_actor_eligible')==2
require(read('net/src/checkpoint_transfer_endpoint.inc'),'row.late_first||native.phase!=Impl::CheckpointNativePhase::requested')
require(read('tests/checkpoint_transfer_enet.cpp'),'"--late-first"','actual_trial.mark(),base.generation','notice->minimum_generation()==minimum',
        'reader.acknowledge_checkpoint_native_late_first(source_local,*notice)','!primary.publish_native_solved_body',
        '!reader.checkpoint_native_guest_receipt()','actual_trial.retire()')
for src in (ep,codec):
    assert 'std::filesystem' not in src and 'load_game(' not in src and 'session->join(' not in src
print('CHECKPOINT_NATIVE_LATE_FIRST_SOURCE_OK actual prepared pending owner+independent trial, signed nonce notice/ACK; newer generation intent only, no old role')
