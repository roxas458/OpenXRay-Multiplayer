"""Read-only OV6 optional disposable presentation and stock compatibility check."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]
codec=(root/'core/include/oxrmp/native_atmosphere.hpp').read_text()
impl=(root/'net/src/native_atmosphere_impl.inc').read_text()
endpoint=(root/'net/src/native_atmosphere_endpoint.inc').read_text()
state=(root/'net/src/native_guest_actor_state.inc').read_text()
assert 'subscribe=1,snapshot=2,withdraw=3,subscribe_contact=4,contact_snapshot=5,subscribe_latest=6,latest_snapshot=7' in codec
assert 'Op::latest_snapshot' in codec and 'source_age_ms<1200' in codec and 'f.sequence<=sequence_' in codec
assert 'native_atmosphere_latest_requested=false;native_atmosphere_latest_seen=false;' in state
assert endpoint.index('ns::Op::subscribe_contact')<endpoint.index('ns::Op::subscribe_latest')
for token in ('stage.latest_requested','outgoingUnreliableSequenceNumber==UINT16_MAX','outgoingCommands)>=24','bytes.size()>peer->mtu-64u','send_bytes(peer,bytes,2)','probe_scene_room(peer,bytes.size())','send_bytes(peer,bytes)'):
    assert token in impl,token
assert 'latest!=(e.channelID==2)' in impl and 'native_atmosphere_latest_seen&&f->op!=ns::Op::withdraw' in impl
assert 'if(!native_atmosphere_mirror.apply' in impl and 'return latest;' in impl
assert 'if(latest)native_atmosphere_latest_seen=true;' in impl
assert 'now-native_atmosphere_sampled>=std::chrono::milliseconds(1200)' in impl
fixtures=(root/'tests/native_atmosphere.cpp').read_text()
assert 'latest_mirror.apply' in fixtures and 'ahead.scope.actor_sequence' in fixtures
# Read-only same-owner admission retry: actual accepted projection, not
# an enqueue or nonempty renderer group, stops each negotiated layer.
for token in ('class SubscribeRetry final', 'rank<=seen_', 'a.count<4', 'now>=a.at&&now-a.at>=700',
              'accepted==Op::withdraw', 'seen_=(std::max)(seen_,projection_rank(accepted))'):
    assert token in codec,token
for token in ('ns::same_owner(*p_->native_atmosphere_request,scope)',
              'for(const auto op:{ns::Op::subscribe,ns::Op::subscribe_contact,ns::Op::subscribe_latest,ns::Op::subscribe_idle,ns::Op::subscribe_burst})',
              'native_atmosphere_retry.due(op,now)', 'native_atmosphere_retry.sent(op,now)',
              'if(!p_->native_atmosphere_request)p_->native_atmosphere_request=scope'):
    assert token in endpoint,token
assert endpoint.index('send_bytes(p_->remote')<endpoint.index('native_atmosphere_retry.sent(op,now)')
assert impl.index('native_atmosphere_mirror.apply')<impl.index('native_atmosphere_retry.observe(f->op)')
assert 'native_atmosphere_retry={}' in state
assert 'source.sky.revision<=stage.revision' in impl and 'stage.revision=source.sky.revision' in impl
request_handler=impl.split('if(server){')[1].split('if(e.peer!=remote')[0]
assert 'stage.revision' not in request_handler and 'a.atmosphere.revision' not in request_handler
assert 'if(!a.atmosphere.request)a.atmosphere.request=f->scope' in request_handler
assert 'if(!atmosphere_sent_)' not in (root/'adapters/openxray16/static_surface_ticket.hpp').read_text()
assert 'socket_->request_native_atmosphere(offer_,local,grant);' in (root/'adapters/openxray16/static_surface_ticket.hpp').read_text()
for phrase in ('!retry.due(op,1699)&&retry.due(op,1700)', '!retry.due(na::Op::subscribe_idle,3800)',
               'idle_seen.observe(na::Op::idle_snapshot)', 'revoked.observe(na::Op::withdraw)'):
    assert phrase in fixtures,phrase
print('NATIVE_ATMOSPHERE_LATEST_SOURCE_OK opt-in disposable presentation, bounded MTU/sequence, stale or overtaking frame discarded, old wire unchanged')
