"""Read-only integration source checks for the separate loopback free-play relay."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
api=(r/'net/include/oxrmp/endpoint.hpp').read_text()
net=(r/'net/src/endpoint.cpp').read_text()
assert 'listen_freeplay_relay(std::uint16_t port,const Profile&)' in api
assert 'bool Endpoint::listen_freeplay_relay(' in net and 'listen_impl(port,profile,"127.0.0.1",true)' in net
assert 'party_profile::reserved(profile.manifest)' in net
assert 'relay?8:7' in net and 'if(!relay){p_->self=1;p_->session->join(1,profile);}' in net
assert 'if(!p_->relay){\n                    send(e.peer,{Kind::joined,p_->self});' in net
assert 'if(p_->relay&&e.data!=0)' in net
assert 'if(!p_->relay)p_->service_input(*this,e,*packet);' in net
assert 'if(p_->relay&&member.id&&!relay_client_message(m->kind))' in net
assert 'if(p_->relay)continue; // no native/stock host snapshots' in net
assert 'if(!p_->relay){\n            p_->handoff_tick(now);' in net
for name in ('register_world_object','observe_world_object','register_item','observe_contents','observe_native_item'):
    body=net[net.index('bool Endpoint::'+name+'('):]
    assert 'p_->relay' in body[:body.index('\n}')],name
cli=(r/'tools/local_relay_main.cpp').read_text()
assert 'listen_freeplay_relay(port,profile)' in cli and 'endpoint.poll()' in cli
assert 'local_relay_main.cpp' in (r/'CMakeLists.txt').read_text()
fixture=(r/'tests/local_relay_enet.cpp').read_text()
assert 'native::tick(' in fixture and 'native::visible()' in fixture
assert 'relay.relay_peer_count()==8' in fixture and 'm.id!=1' in fixture
assert 'relay.is_ready()' in fixture and 'relay.register_world_object' in fixture
print('LOCAL_FREEPLAY_RELAY_SOURCE_OK no host actor, exact local profile, existing bridge client, no campaign authority')
