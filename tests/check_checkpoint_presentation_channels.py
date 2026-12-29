#!/usr/bin/env python3
"""Source-only channel isolation check for actual ENet fragmented presentation.

ENet tracks incomingUnreliableSequenceNumber and abandoned fragments PER
channel. A later complete packet must not discard an unrelated incomplete
scene/metadata/death/prop packet merely because it uses the same peer.
"""
from pathlib import Path
import re
root=Path(__file__).resolve().parents[1]
def read(path):return (root/path).read_text()
core=read('core/include/oxrmp/checkpoint_transfer.hpp')
paths={
    'motion':'remote_native_motion.hpp',
    'scene':'remote_native_scene.hpp',
    'party':'remote_native_party.hpp',
    'detail':'remote_native_scene_detail.hpp',
    'death':'remote_native_scene_death.hpp',
    'props':'remote_artifact_projection.hpp',
    'weather':'remote_live_weather.hpp'}
# Resolve the real production channel expressions rather than maintaining a
# second pretend channel map. Wishes and party snapshots are opposite
# directions, but all six host snapshot families must remain independent.
constants={k:int(v) for k,v in re.findall(r'\b(\w+_channel)=(\d+)\b',core)}
channels={}
for kind,name in paths.items():
    header=read('core/include/oxrmp/'+name)
    if kind=='detail':
        assert 'checkpoint_transfer::detail_channel+lane(serial)' in header
        assert ':checkpoint_transfer::control_channel;' in header
        channels[kind]=constants['detail_channel']
        continue
    match=re.search(r'return op==Op::(?:wish|snapshot)\?((?:\w+::)*\w+):((?:\w+::)*\w+);',header)
    assert match,kind
    def number(token):
        token=token.split('::')[-1]
        return int(token.rstrip('u')) if token.rstrip('u').isdigit() else constants[token]
    channels[kind]=number(match.group(1));assert number(match.group(2))==0
detail=set(range(channels['detail'],channels['detail']+5))
others={channels[k] for k in paths if k not in ('motion','detail')}
assert len(others)==5 and not detail&others,channels
assert channels['motion']==2 and channels['scene']==1 and channels['party']==2
# Exact same-build connection contract: old 3-channel clients cannot enter
# the new signed checkpoint lane and silently receive a wrong stream.
assert 'capability=0x4f435044u' in core
assert 'channel_count=11' in core
assert max(others|detail)<11
transport=read('net/src/checkpoint_transfer_impl.inc')
assert 'e.peer->channelCount!=ct::channel_count' in transport
assert 'e.peer==remote&&e.peer->channelCount==ct::channel_count' in transport
endpoint=read('net/src/checkpoint_transfer_endpoint.inc')
assert 'listen_impl(port,profile,ip,false,ct::channel_count,true)' in endpoint
assert 'connect_with_data(port,internal,ip,ct::capability,ct::channel_count,true)' in endpoint
assert 'enet_host_create(&address,bootstrap::max_managed_guests,ct::channel_count,0,0)' in endpoint
assert 'wire_channels=3' in read('core/include/oxrmp/protocol.hpp')
# Each stream still validates its own signed/authenticated type, role and
# exact channel, without introducing a generic dispatcher or reliable bulk.
for name in ('scene','scene_detail','scene_death','artifacts','weather','party'):
    source=read('net/src/checkpoint_native_'+name+'_impl.inc')
    assert 'event.channelID!=' in source and 'grant->verify(' in source
    assert 'ENET_PACKET_FLAG_UNRELIABLE_FRAGMENT' in source or 'ENET_PACKET_FLAG_UNSEQUENCED' in source
assert 'ENET_PACKET_FLAG_RELIABLE' not in read('net/src/checkpoint_native_scene_impl.inc')
print('CHECKPOINT_PRESENTATION_CHANNELS_SOURCE_OK six independent host snapshot families; exact OCPD and unchanged channel layout')
