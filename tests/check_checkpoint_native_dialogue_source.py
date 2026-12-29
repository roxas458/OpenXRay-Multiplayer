#!/usr/bin/env python3
"""Closed signed dialogue protocol, actual exact per-role owner callback only."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
def read(n):return (r/n).read_text(encoding='utf-8-sig')
def require(src,*tokens):
    for t in tokens:assert t in src,t
def section(src,a,b):return src[src.index(a):src.index(b,src.index(a))]
codec=read('core/include/oxrmp/remote_native_dialogue.hpp')
state=read('net/src/checkpoint_native_dialogue_state.inc')
impl=read('net/src/checkpoint_native_dialogue_impl.inc')
ep=read('net/src/checkpoint_native_dialogue_endpoint.inc')
wire=read('net/src/checkpoint_transfer_impl.inc')
require(codec,"d[1]=='L'","'O','L',1",'enum class Op:std::uint8_t {intent=1,receipt,event}',
        'std::optional<nd::Request>','std::optional<nd::Reply>','std::optional<nd::Event>','f.checkpoint==f.native',
        'f.intent->verb!=nd::Verb::subscribe_host_speech','f.intent->ack.scope.token==f.native','nd::receipt_ack_follows',
        'nd::wire::request(r.d,body)','nd::wire::reply(r.d,body)','nd::wire::event(r.d,body)','canonical.size()!=n-32')
require(state,'CheckpointDialoguePeer','Pending','Completed','subscribed{},recovery{}','pending,inflight','response','reply_serial','CheckpointDialogueGuest')
require(impl,'checkpoint_motion_host_open(row,now)','checkpoint_pending_link_open(row,now)','checkpoint_actor_row_open(row,now)',
        'row.pending_link->armed->same_lifetime(lane.lease)','checkpoint_host_grant(row)','checkpoint_client_current(now)',
        'checkpoint_dialogue_owner','receipt.link_lifetime().same(lease.control_lifetime())','current.native.owner.same(receipt.owner_lifetime())',
        'current.selected->digest!=receipt.digest()','current.selected->content!=receipt.content_digest()',
        'grant.sign','grant.verify','bulk_room(peer,data.size()+32)','send_bytes(peer,rd::wire::encode(packet),0)')
ingress=section(impl,'bool checkpoint_dialogue_host_frame(','bool checkpoint_dialogue_guest_frame(')
require(ingress,'packet.request!=row.native.request_serial','checkpoint_dialogue_verify(*grant,packet,true)',
        'packet.serial!=d.received+1','req.ack.scope.identity.member!=grant->binding().player()',
        'checkpoint_ordered_ack(row,req.ack,ack,now)','proof==remote_native_motion::AckDisposition::invalid','d.pending||d.inflight||d.response','packet.basis!=d.reply_serial',
        'req.ordinal!=d.seen+1','req.token!=before.token','req.row>=before.options.size()',
        'checkpoint_dialogue_provider_current(row,now)','proof!=remote_native_motion::AckDisposition::fresh','!nd::same_ack(req.ack,*ack)','Status::stale','d.pending=std::move(pending)')
assert 'handle(' not in ingress and 'Accepted intent' not in ingress
require(ep,'enable_checkpoint_native_dialogue_host','checkpoint_dialogue_owner(receipt,lease)',
        'checkpoint_dialogue_provider_current(*row,now)','now-pending.at>=rd::request_ttl','d.inflight=std::move(d.pending)',
        'const nd::Accepted intent(lease,request,received)','result=handle(intent)','checkpoint_dialogue_owner(receipt,lease,false)',
        'inflight->frame.serial!=serial','nd::same_request','!nd::follows_request','Status::recovery','exact.response=',
        'exact.inflight.reset()','checkpoint_dialogue_speech(lease,*retained,exact.response->outcome,at)',
        'checkpoint_dialogue_same_receipt','actual.owner_lifetime().same(expected.owner_lifetime())',
        'p_->checkpoint_motion_guest->owner.same(owner)','packet.intent=nd::Request','d.pending=std::move(packet)')
require(impl,'nd::accepted(outcome.status)','lease.peer()','event.ack=*recipient','rd::rebase_speech','rd::max_events',
        'reply_serial=d.sent','d.current=std::move(d.response->outcome)','d.response.reset()',
        'publish_checkpoint_native_host_dialogue_speech','dialogue_contact(contact,now)','nd::Event event{*ack,seq,1')
require(wire,'CheckpointDialoguePeer dialogue','CheckpointDialogueGuest dialogue','remote_native_dialogue::wire::prefix',
        'service_checkpoint_dialogue','flush_checkpoint_dialogue','checkpoint_dialogue_host_events.clear()')
require(read('net/src/native_guest_dialogue_impl.inc'),'publish_checkpoint_native_host_dialogue_speech(contact,line,now)')
require(read('net/src/checkpoint_native_inventory_impl.inc'),'req.verb!=na::Verb::refresh_weapon&&(checkpoint_dialogue_blocks_inventory(row,now)||(checkpoint_load_vote_blocks(row)||checkpoint_sleep_blocks(row)))')
require(read('net/src/checkpoint_native_inventory_endpoint.inc'),'p_->checkpoint_dialogue_blocks_inventory(*row,now)','p_->checkpoint_dialogue_blocks_inventory_guest(now)')
require(read('tests/checkpoint_transfer_enet.cpp'),'primary.handle_checkpoint_native_dialogue(attached_receipt,*lease','calls==1','calls==2',
        'reader.take_checkpoint_native_dialogue_events','primary.take_checkpoint_native_dialogue_host_events')
print('CHECKPOINT_NATIVE_DIALOGUE_SOURCE_OK signed OL exact real native role, bounded offered choice/receipt/speech, owner-frame callback and mutation fence')

assert 'checkpoint_dialogue_guest_ack(now,false,false)' in impl and 'if(!nd::receipt_ack_follows(original.intent->ack,*ack))return true;' in impl
