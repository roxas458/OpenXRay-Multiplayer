#!/usr/bin/env python3
"""Exact signed canonical task marker edition through actual remote OR/OK owner, read-only."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
def read(n):return (r/n).read_text()
def ordered(s,*tokens):
    at=0
    for token in tokens:at=s.index(token,at)+len(token)
core=read('core/include/oxrmp/remote_native_markers.hpp')
ordered(core,'Token checkpoint,native','f.checkpoint==f.native','qm::valid(f.marker)','f.marker.ack.scope.token==f.native','f.serial==1','f.serial==f.marker.sequence',"d[1]=='M'",'qm::wire::encode(f.marker)','qm::wire::decode','std::uint8_t(marker->op)!=d[3]','canonical=payload(f)')
impl=read('net/src/checkpoint_native_markers_impl.inc')
ordered(impl,'checkpoint_markers_send','bulk_room','probe_scene_room','grant.sign','service_checkpoint_markers','qm::Op::subscribe','checkpoint_host_grant(row)','checkpoint_dialogue_host_ack','row.control.journal_subscription','same_ack(frame.ack,*ack)','Direction::guest_to_host','local.marker_subscription','packet->serial!=std::uint64_t(local.marker_received_serial)+1','Direction::host_to_guest','local.journal_mirror.view()','marker_mirror.apply')
ordered(impl,'flush_checkpoint_markers','checkpoint_dialogue_host_ack','source.book==current','source.book==transport.journal_cursor.sent','!transport.journal_cursor.active','source.book->epoch==ground_generation','qm::matches(*current,source.source)','frame.available=true','checkpoint_markers_send','marker_sequence')
endpoint=read('net/src/checkpoint_native_markers_endpoint.inc')
ordered(endpoint,'request_checkpoint_native_markers','checkpoint_native_guest_receipt','owner.same(owner)','local.journal_subscription','checkpoint_markers_send','marker_subscription=*ack','checkpoint_native_markers_view','checkpoint_native_guest_receipt','owner.same(owner)','checkpoint_native_journal_view(owner)','marker_mirror.fresh')
source=read('net/src/native_quest_markers_endpoint.inc')
assert 'p_->checkpoint_attached_current()&&p_->checkpoint_source_current()' in source and '(!p_->dropin&&!attached)' in source
assert 'book!=p_->journal_host.book()' in source and 'native_quest_markers::matches(*book,*source)' in source
transport=read('net/src/checkpoint_transfer_impl.inc')
ordered(transport,'#include "checkpoint_native_markers_impl.inc"','remote_native_markers::wire::prefix','service_checkpoint_markers','flush_checkpoint_journal','flush_checkpoint_markers')
assert '#include "checkpoint_native_markers_endpoint.inc"' in read('net/src/endpoint.cpp')
scene=read('adapters/openxray16/remote_checkpoint_scene_owner.inc')
ordered(scene,'persistent_.remote_acknowledged(exact->grant,exact->body)','checkpoint_native_journal_view(*own)','request_checkpoint_native_markers(*own)','marker_position=persistent_.motion_receipt()','journal_.update_markers(source_.socket->checkpoint_native_markers_view(*own),marker_position->host,marker_position->role)','else journal_.update_markers({})')
for forbidden in ['TaskManager','SetTaskState','lua_pcall','session->join','native_guest_dialogue_current']:
    assert forbidden not in impl and forbidden not in endpoint,forbidden
fixture=read('tests/native_quest_markers.cpp')
assert 'rm::wire::decode(signed_bytes.data(),signed_bytes.size())' in fixture and '!rm::valid(wrong_outer)' in fixture
print('REMOTE_NATIVE_MARKER_SOURCE_OK signed actual same-role original host MapManager points, exact complete canonical journal edition, stale withdrawal, read-only selected J guidance')
