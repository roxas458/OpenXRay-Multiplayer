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
assert 'detail_channels=5' in ct and 'channel_count=11' in ct and 'capability=0x4f435037u' in ct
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
        'if(!checkpoint_scene_detail_send','if(page_index&&!deferred)deferred=page_index',
        'continue;','++state.detail_sequence','if(deferred)state.detail_next_page=deferred')
fixture=read('tests/native_guest_motion_input.cpp')
ordered(fixture,'rd::Mirror reordered','reordered.receive(later_detail','reordered.receive(earlier_detail','reordered.on_scene',
        'reordered.fresh','both->names->rows.size()==2','!reordered.receive(earlier_detail')
# A logical packet becomes several queued ENet fragment commands.
# Admission must count prospective fragments, not just existing nodes.
budget=(root/'net/src/checkpoint_disposable_budget.hpp')
assert budget.is_file()
rules=budget.read_text()
ordered(rules,'bool fits(','queued>limit','mtu<=64','1+(encoded-1)/(mtu-64)',
        'commands<=limit-queued','bool room(','fits(enet_list_size(&peer->outgoingCommands)')
for file,maximum in [('checkpoint_native_scene_impl.inc',16),
                     ('checkpoint_native_scene_death_impl.inc',24),
                     ('checkpoint_native_scene_detail_impl.inc',24)]:
    source=read('net/src/'+file)
    assert 'checkpoint_disposable_budget::room(peer,payload.size()+32,'+str(maximum)+')' in source,file
    assert ':!bulk_room(peer,payload.size()+32)' in source,file
    assert 'ENET_PACKET_FLAG_UNRELIABLE_FRAGMENT' in source,file
# This pinned ENet function queues one ENetOutgoingCommand per fragment.
enet=read('third_party/enet/peer.c')
ordered(enet,'fragmentLength = peer -> mtu','if (packet -> dataLength > fragmentLength)',
        'fragmentCount = (packet -> dataLength + fragmentLength - 1) / fragmentLength',
        'for (fragmentNumber = 0','enet_malloc (sizeof (ENetOutgoingCommand))',
        'while (! enet_list_empty (& fragments))','enet_peer_setup_outgoing_command')
# Independent three-peer congestion oracle, including minimum-MTU
# fragmentation and a short farther page that can fit after a heavy miss.
def commands(encoded,mtu):return 1+(encoded-1)//(mtu-64)
def offer(queued,cap,lengths,mtu,cursor):
    count=len(lengths)
    order=[0]+[1+(cursor-1+n)%(count-1) for n in range(count-1)]
    deferred=0;sent=[]
    for page in order:
        needed=commands(lengths[page],mtu)
        if needed>cap-queued:
            if page and not deferred:deferred=page
            continue
        queued+=needed
        sent.append(page)
        if page and not deferred:cursor=page+1 if page+1<count else 1
        assert queued<=cap
    return queued,sent,deferred or cursor
assert commands(4224,576)==9 and commands(4224,1400)==4
assert 15+commands(4224,576)>16 # old check accepted the packet
sizes=[3000,700,2000,700]
assert offer(22,24,sizes,1400,1)==(24,[1,3],2)
assert offer(0,24,sizes,1400,1)[1]==[0,1,2,3]
assert offer(17,24,sizes,576,1)==(23,[0],1)
assert offer(19,24,sizes,1400,2)[1][0]==0 # a new actual parent offers nearest first
assert offer(22,24,sizes,1400,2)==(24,[2],3) # previously missed page now has first farther turn
print('CHECKPOINT_DETAIL_REORDERING_SOURCE_OK bounded independent signed page lanes and fair queue retry; exact parent and per-row monotone age')
