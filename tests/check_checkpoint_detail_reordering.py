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
assert 'detail_channels=6' in ct and 'channel_count=12' in ct and 'capability=0x4f43505au' in ct
ordered(core,'static_assert(max_pages==checkpoint_transfer::detail_channels','std::size_t lane(', '(serial-1)%max_pages',
        'channel(Op op,std::uint64_t serial)','checkpoint_transfer::detail_channel+lane(serial)',
        'std::array<std::uint64_t,max_pages> lane_seen_', 'bool seen(std::uint64_t serial)',
        'serial<=lane_seen_[lane(serial)]','bool receive(','seen(f.serial)','if(f.scene==scene&&image)',
        'install(f,*image,now)','else if(f.scene>scene)','stage(f,now)','lane_seen_[lane(f.serial)]=f.serial',
        'sequence_=(std::max)(sequence_,f.serial)')
ordered(core,'struct Future','std::array<Future,2> pending_','bool stage(','names::same_owner(bank.owner',
        'std::find_if','f.scene','std::min_element','f.scene<bank->scene','bank->rows[lane(f.serial)]')
ordered(core,'bool on_scene','prune(image)','!image||!image->roster||!image->roster->complete','pending_={}',
        'for(auto& bank:pending_)','names::same_owner(bank.owner,image->roster->scope)','bank.scene>scene',
        'std::move(bank.rows)','bank={}','generation==scene','now-row->received','install(row->frame,*image,row->received)')
assert 'f.serial<=sequence_' not in core
assert 'frame->serial<=local.detail_mirror.sequence()' not in net
ordered(net,'rd::channel(frame.op,frame.serial)','rd::channel(frame.op,frame.serial)','rd::channel(frame.op,frame.serial)',
        'event.channelID!=rd::channel(frame->op,frame->serial)','grant->verify(ra::Direction::host_to_guest',
        'local.detail_mirror.seen(frame->serial)','local.detail_mirror.receive')
# Nearest page is always offered; a full queue remembers the next farther
# unsent page. All six pages still belong to the same actual OY image.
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
    assert 'checkpoint_disposable_budget::display_flags(peer,' in source and 'payload.size()+32,'+str(maximum)+')' in source,file
    assert 'else if(!bulk_room(peer,payload.size()+32))return false;' in source,file
    assert 'enet_packet_create(bytes.data(),bytes.size(),*flags)' in source,file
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
ordered(fixture,'rd::Mirror overlapping','overlapping.receive(future2','overlapping.receive(future3',
        'overlapping.on_scene(future_parent2','second_projection->cycles.at(1).age_ms==190',
        'overlapping.on_scene(future_parent3','third_projection->cycles.at(1).age_ms==340',
        'rd::Mirror incomplete_future','incomplete_future.on_scene({},2','rd::Mirror skipped_future',
        'skipped_future.on_scene(future_parent3','rd::Mirror bounded_future','bounded_future.receive(future4')
# Independent pending-generation oracle for 2 overlapping sources. This
# deliberately models exact parent install, not accepting any older metadata
# against a newer matching position/model (the mutable detail has no such proof).
banks={}
def staged(scene,serial,at):
    if scene not in banks and len(banks)>=2:
        earliest=min(banks)
        if scene<earliest:return
        del banks[earliest]
    banks.setdefault(scene,{})[(serial-1)%5]=(serial,at)
def actual(scene,complete=True,owner=True,now=400):
    if not complete or not owner:banks.clear();return []
    installed=[]
    for generation in list(banks):
        if generation<=scene:
            rows=banks.pop(generation)
            if generation==scene:installed.extend((s,now-at) for s,at in rows.values())
    return installed
staged(2,21,100);staged(3,22,150)
assert actual(2,now=200)==[(21,100)] and actual(3)==[(22,250)]
staged(2,21,100);staged(3,22,150);staged(4,23,160)
assert actual(2,now=200)==[] and actual(3)==[(22,250)]
assert actual(4,complete=False)==[] and banks=={}
staged(2,21,100);staged(3,22,150)
assert actual(3)==[(22,250)] and banks=={}
staged(4,23,410);assert actual(3,owner=False)==[] and banks=={}
print('CHECKPOINT_DETAIL_REORDERING_SOURCE_OK bounded independent signed page lanes and fair queue retry; exact parent and per-row monotone age')
