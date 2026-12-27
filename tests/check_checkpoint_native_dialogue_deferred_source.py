#!/usr/bin/env python3
"""Exact local pending native choice custody; never a wire pending outcome."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
def read(n):return (r/n).read_text(encoding='utf-8-sig')
def require(src,*tokens):
    for t in tokens:assert t in src,t
def section(src,a,b):return src[src.index(a):src.index(b,src.index(a))]
core=read('core/include/oxrmp/remote_native_dialogue.hpp')
state=read('net/src/checkpoint_native_dialogue_state.inc')
impl=read('net/src/checkpoint_native_dialogue_impl.inc')
ep=read('net/src/checkpoint_native_dialogue_endpoint.inc')
require(core,'deferred_owner_ttl=std::chrono::seconds(12)','nd::valid(*f.receipt)')
require(read('core/include/oxrmp/native_guest_dialogue.hpp'),'pending is LOCAL ONLY','o.status>Status::recovery','defer_choice(')
require(read('adapters/openxray16/typed_stock_quest.hpp'),'handoff_timeout=std::chrono::seconds(12)')
require(state,'recovery{},deferred{}','deferred_deadline','pending,inflight','response')
exact=section(impl,'bool checkpoint_dialogue_deferred_current(','bool checkpoint_dialogue_inventory_busy(')
require(exact,'!d.deferred||!d.inflight||d.pending||d.response','d.inflight->frame.basis!=d.reply_serial',
        'd.current==d.inflight->before','d.seen==req.ordinal','req.verb==nd::Verb::choose','req.token==d.inflight->before.token',
        'req.row<d.inflight->before.options.size()','nd::receipt_ack_follows(req.ack,ack)')
handle=section(ep,'bool Endpoint::handle_checkpoint_native_dialogue(','std::optional<native_guest_dialogue::Request> Endpoint::checkpoint_native_dialogue_deferred(')
require(handle,'d.inflight=std::move(d.pending)','result=handle(intent)','checkpoint_dialogue_owner(receipt,lease,false)',
        'nd::same_request(*row->dialogue.inflight->frame.intent,request)','nd::defer_choice(request,exact.inflight->before,result)',
        'exact.deferred=true;exact.deferred_deadline=at+rd::deferred_owner_ttl;return true;','!nd::follows_request')
phase=section(ep,'std::optional<native_guest_dialogue::Request> Endpoint::checkpoint_native_dialogue_deferred(','bool Endpoint::checkpoint_native_dialogue_retained(')
require(phase,'checkpoint_dialogue_owner(receipt,lease)','checkpoint_dialogue_provider_current(*row,now)',
        'p_->checkpoint_load_vote_blocks(*row)','now>=row->dialogue.deferred_deadline','checkpoint_dialogue_host_ack(*row,now)',
        'checkpoint_dialogue_deferred_current(*row,*ack)')
retained=section(ep,'bool Endpoint::checkpoint_native_dialogue_retained(','bool Endpoint::complete_checkpoint_native_dialogue(')
require(retained,'checkpoint_dialogue_owner(receipt,lease,false)','checkpoint_dialogue_host_ack(*row,Clock::now(),false)',
        'nd::same_request(*row->dialogue.inflight->frame.intent,request)')
assert 'deferred_deadline' not in retained and 'handle(' not in retained
complete=section(ep,'bool Endpoint::complete_checkpoint_native_dialogue(','static bool checkpoint_dialogue_same_receipt(')
require(complete,'checkpoint_native_dialogue_retained(receipt,lease,request)','!nd::valid(result)',
        'checkpoint_dialogue_deferred_current(*row,*ack)','!nd::follows_request(request,row->dialogue.inflight->before,result)',
        'auto final=result','d.response=Impl::CheckpointDialoguePeer::Completed{std::move(*d.inflight),std::move(final),now}',
        'd.inflight.reset();d.deferred=false;d.deferred_deadline={}', 'checkpoint_dialogue_speech(lease,*ack,d.response->outcome,now)')
assert complete.index('auto final=result')<complete.index('d.inflight.reset()') and 'handle(' not in complete
require(read('net/include/oxrmp/endpoint.hpp'),'OXRMP_CHECKPOINT_NATIVE_DIALOGUE_DEFERRED_PRESENT','checkpoint_native_dialogue_deferred(',
        'checkpoint_native_dialogue_retained(','complete_checkpoint_native_dialogue(')
require(read('tests/checkpoint_transfer_enet.cpp'),'nd::Outcome{nd::Status::pending}','primary.checkpoint_native_dialogue_retained(attached_receipt,*lease,*deferred)',
        'wrong_request','primary.complete_checkpoint_native_dialogue(attached_receipt,*lease,*deferred,final)',
        '!primary.complete_checkpoint_native_dialogue(attached_receipt,*lease,*deferred,final)','calls==4&&delivered_speech.size()==1')
print('CHECKPOINT_NATIVE_DIALOGUE_DEFERRED_SOURCE_OK original local pending choice, bounded action phase, wait-only retained same role and terminal receipt exactly once')
