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
scene=read('core/include/oxrmp/remote_native_scene.hpp')
detail_core=read('core/include/oxrmp/remote_native_scene_detail.hpp')
living=int(re.search(r'\bmax_living=(\d+)\b',scene)[1])
page_size=int(re.search(r'\bpage_size=(\d+)\b',detail_core)[1])
lanes=int(re.search(r'\bdetail_channels=(\d+)\b',core)[1])
total=int(re.search(r'\bchannel_count=(\d+)\b',core)[1])
assert lanes==(living+page_size-1)//page_size, (living,page_size,lanes)
assert lanes>0 and living>0 and page_size>0
detail=set(range(channels['detail'],channels['detail']+lanes))
others={channels[k] for k in paths if k not in ('motion','detail')}
assert len(others)==5 and not detail&others,channels
assert channels['motion']==2 and channels['scene']==1 and channels['party']==2
# Exact same-build connection contract: old 3-channel clients cannot enter
# the new signed checkpoint lane and silently receive a wrong stream.
assert 'capability=0x4f435059u' in core
assert channels['death']==channels['detail']+lanes
assert channels['props']==channels['death']+1
assert channels['weather']==channels['props']+1
assert total==channels['weather']+1 and max(others|detail)<total
assert others|detail|{0}==set(range(total)) and len(detail)==lanes
for start in (1,lanes,lanes+1,1000):
    assert set(channels['detail']+(serial-1)%lanes for serial in range(start,start+lanes))==detail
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
    assert 'checkpoint_disposable_budget::display_flags(' in source and 'enet_packet_create(bytes.data(),bytes.size(),*flags)' in source
assert 'ENET_PACKET_FLAG_RELIABLE' not in read('net/src/checkpoint_native_scene_impl.inc')
print('CHECKPOINT_PRESENTATION_CHANNELS_SOURCE_OK six independent host snapshot families; exact OCPY and six-page lane layout')
