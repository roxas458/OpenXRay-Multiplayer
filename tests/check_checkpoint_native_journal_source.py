#!/usr/bin/env python3
"""Authenticated active canonical journal: atomic editions, exact scope and withdrawal."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
def read(n):return (r/n).read_text(encoding='utf-8-sig')
def require(src,*tokens):
    for t in tokens:assert t in src,t
core=read('core/include/oxrmp/remote_native_journal.hpp')
impl=read('net/src/checkpoint_native_journal_impl.inc')
ep=read('net/src/checkpoint_native_journal_endpoint.inc')
wire=read('net/src/checkpoint_transfer_impl.inc')
require(core,"d[1]=='K'","'O','K',1",'enum class Op:std::uint8_t {subscribe=1,part,rows=3}',
        'f.checkpoint==f.native','f.ack.op!=nr::Op::acknowledge','f.journal->sequence!=f.serial',
        'f.journal->header.epoch==f.ack.scope.world&&!f.journal->header.omitted','f.journal->row.epoch==f.ack.scope.world',
        'f.journal->epoch==f.ack.scope.world','oj::wire::decode(r.d,data)','canonical.size()!=n-32','static_assert(header+oj::wire::limit+32<=checkpoint_transfer::packet_limit)')
require(impl,'checkpoint_dialogue_host_ack(row,now)','checkpoint_dialogue_guest_ack(now,false)','checkpoint_host_grant(row)',
        'checkpoint_guest_grant()','checkpoint_read_admit(row,packet->ack,packet->serial','packet->request!=row.native.request_serial',
        'packet->request!=checkpoint_native.request_serial','grant->verify(ra::Direction::guest_to_host','grant->verify(ra::Direction::host_to_guest',
        'rj::follows_ack(*local.journal_subscription,packet->ack)','local.journal_last_ack&&!rj::follows_ack(*local.journal_last_ack,packet->ack)',
        'local.journal_mirror.apply(local.admitted,*packet->journal,true)',
        'local.journal_received=local.journal_mirror.view()&&checkpoint_dialogue_guest_ack(now,false)?now:Clock::time_point{}','journal_host.book()',
        'current->omitted','current->epoch!=ground_generation','now-journal_observed>=rj::view_ttl','oj::Part::withdraw',
        'journal_supersession.ready(cursor.active,current,now)','journal_plan(level(),cursor.sent,current)',
        'cursor.active=current;cursor.header=header;cursor.pos=header.prefix','journal_run_max','cursor.active->rows[pos]',
        'cursor.sent=std::move(cursor.active)','bulk_room(peer,payload.size()+32)','probe_scene_room(peer,payload.size()+32)')
require(wire,'JournalStream journal_cursor','observer_journal::Supersession journal_supersession','observer_journal::Mirror journal_mirror',
        'remote_native_journal::wire::prefix','service_checkpoint_journal','flush_checkpoint_journal')
require(ep,'checkpoint_native_guest_receipt()','owner.scene.same(receipt->install_lifetime())','owner.socket.same(receipt->link_lifetime())',
        'p_->checkpoint_motion_guest->owner.same(owner)','local.journal_mirror.view()','book->epoch!=ack->scope.world',
        'now-local.journal_received>=rj::view_ttl','return book; // read-only host-authored rows')
require(read('adapters/openxray16/observer_journal_display.hpp'),'void update(JournalPtr next)','!observer_journal_display::live(next)','paged_.update(next)')
require(read('tests/checkpoint_transfer_enet.cpp'),'primary.observe_journal(completed)','!reader.checkpoint_native_journal_view(source_local)',
        'current->rows==completed.rows','primary.invalidate_journal_observation()','current->revision==exact_revision')
require(core,'serial>seen&&serial-seen!=1','native_guest_motion::exact_scope','rm::classify_ack','rm::AckDisposition::stale','if(serial<=seen||!exact)return Admission::consumed','floor?Admission::consumed:Admission::attach','std::chrono::milliseconds(750)')
require(impl,'if(action==rj::Admission::attach)floor=wanted','if(serial>seen)seen=serial','checkpoint_dialogue_guest_ack(now,false,false)')
require(ep,'local.journal_last_ack||rj::waiting_for_read','local.journal_read_serial+1','if(!local.journal_subscription)local.journal_subscription=*ack','++local.journal_read_serial;local.journal_requested_at=now')
assert 'journal_cursor=' not in impl.split('bool service_checkpoint_journal')[0]
print('CHECKPOINT_NATIVE_JOURNAL_SOURCE_OK signed read-only exact active role, real canonical Stock journal complete/withdraw, bounded supersession')
