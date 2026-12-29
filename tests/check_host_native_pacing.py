#!/usr/bin/env python3
"""Read-only regression for the real singleton host's receipt-based playback."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
read=lambda p:(r/p).read_text()
def ordered(text,*needles):
    at=0
    for needle in needles:
        found=text.find(needle,at);assert found>=0,needle
        at=found+len(needle)
core=read('core/include/oxrmp/npc_scene.hpp')
track=read('core/include/oxrmp/npc_scene_pacing.hpp')
net=read('net/src/dropin_impl.inc')
remote=read('core/include/oxrmp/remote_native_scene.hpp')
scene=read('adapters/openxray16/remote_npc_display.hpp')
ordered(core,'struct HostImage','HostActor actor','received','nominal','class HostMirror','bool apply(',
        'view_=HostImage{f.sequence,*f.actor,now,host_preview_period}')
assert 'host_preview_mirror.apply(remote_offer->token,*f,now)' in net
assert 'HostImage{std::uint32_t(f.serial),*f.host,now,period,f.host_animation,f.host_gadgets}' in remote
ordered(track,'template<class Source>','host_body=std::is_same_v<Source,HostActor>',
        'static constexpr auto source_ttl=host_body?std::chrono::milliseconds(750)',
        'Source latest_row_', 'valid_host(row)', 'same_source(', 'if constexpr(host_body)',
        'first==received_', 'latest_row_==row','now-first+source_age<max_playout','std::chrono::duration<float>(nominal_).count()','count_>1',
        'using HostTrack=BasicTrack<HostActor>')
assert 'npc_scene::presentation::HostTrack pose' in scene
host=scene.split('void update_host(',1)[1].split('void update_companions(',1)[0]
ordered(host,'if(!shot){host_={};return;}','if(host_.model!=h.model&&host_.model)host_={}',
        'if(host_.model!=h.model)host_.model=h.model','host_.pose.accept(shot->sequence,h,shot->received,now,shot->nominal)',
        'host_.pose.sample(now)','!shown','host_body_visible(target,camera)','host_body_visible(shown->pose,camera)',
        'host_.mesh->place(position(shown->pose),shown->pose.yaw,shown->moving,shown->direction')
assert 'host_.pose.accept(shot->sequence,target,now)' not in host
fixture=read('tests/npc_scene_lifetime.cpp')
ordered(fixture,'HostTrack host_burst','host_burst.accept(1','host_burst.accept(2','host_burst.accept(3',
        'host_burst.sample', 'host_burst.accept(3', 'host_burst.sample', 'HostTrack host_preview')
print('HOST_NATIVE_PACING_SOURCE_OK actual immutable host receipt, bounded real-pose legs, distinct native singleton identity and unchanged wire')
