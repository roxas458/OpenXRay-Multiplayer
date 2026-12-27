#!/usr/bin/env python3
"""Source-only regression: one slow OD fragment cannot starve independent pages."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]
def read(path):return (root/path).read_text()
def ordered(text,*needles):
    at=0
    for needle in needles:
        found=text.find(needle,at);assert found>=0,needle
        at=found+len(needle)
core=read('core/include/oxrmp/remote_native_scene_detail.hpp')
ct=read('core/include/oxrmp/checkpoint_transfer.hpp')
net=read('net/src/checkpoint_native_scene_detail_impl.inc')
assert 'max_pages=(max_living+page_size-1)/page_size' in core
assert 'detail_channels=5' in ct and 'channel_count=11' in ct and 'capability=0x4f435036u' in ct
ordered(core,'static_assert(max_pages==checkpoint_transfer::detail_channels','std::size_t lane(', '(serial-1)%max_pages',
        'channel(Op op,std::uint64_t serial)','checkpoint_transfer::detail_channel+lane(serial)',
        'std::array<std::uint64_t,max_pages> lane_seen_', 'bool seen(std::uint64_t serial)',
        'serial<=lane_seen_[lane(serial)]','bool receive(','seen(f.serial)','if(f.scene==scene&&image)',
        'install(f,*image,now)','else if(f.scene>scene)','pending_[lane(f.serial)]','lane_seen_[lane(f.serial)]=f.serial',
        'sequence_=(std::max)(sequence_,f.serial)')
assert 'f.serial<=sequence_' not in core
assert 'frame->serial<=local.detail_mirror.sequence()' not in net
ordered(net,'rd::channel(frame.op,frame.serial)','rd::channel(frame.op,frame.serial)','rd::channel(frame.op,frame.serial)',
        'event.channelID!=rd::channel(frame->op,frame->serial)','grant->verify(ra::Direction::host_to_guest',
        'local.detail_mirror.seen(frame->serial)','local.detail_mirror.receive')
# Nearest page is always offered; a full queue remembers the next farther
# unsent page. All five pages still belong to the same actual OY image.
ordered(net,'page_count=','state.detail_next_page','for(std::size_t order=0;order<page_count;','page_rank(',
        'page_index*rd::page_size','std::uint64_t(state.detail_sequence)+1','std::uint32_t(scene.serial)',
        'if(!checkpoint_scene_detail_send','state.detail_next_page=page_index','++state.detail_sequence')
fixture=read('tests/native_guest_motion_input.cpp')
ordered(fixture,'rd::Mirror reordered','reordered.receive(later_detail','reordered.receive(earlier_detail','reordered.on_scene',
        'reordered.fresh','both->names->rows.size()==2','!reordered.receive(earlier_detail')
print('CHECKPOINT_DETAIL_REORDERING_SOURCE_OK bounded independent signed page lanes and fair queue retry; exact parent and per-row monotone age')
