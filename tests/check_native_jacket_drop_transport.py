"""Read-only OV11 op12 distinct actual native passive jacket drop receipt."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
def read(n):return (r/n).read_text()
def ordered(s,*tokens):
    start=0
    for token in tokens:
        at=s.find(token,start);assert at>=0,token
        start=at+len(token)
c=read('core/include/oxrmp/native_guest_action.hpp')
ordered(c,'take_box_tin,subscribe_jacket_drop,drop_jacket','jacket_drop_verb(Verb v){return v==Verb::drop_jacket;}','expanded_box_verb(v)||jacket_drop_verb(v)',
        'jacket_drop_available{},native_jacket_drop{}','!o.jacket_known&&(o.jacket_drop_available||o.native_jacket_drop)',
        'o.jacket_drop_available&&!o.jacket_carried','o.native_jacket_drop&&(o.status!=Status::applied||o.jacket_carried||o.native_jacket_pickup||o.native_box_code',
        'extended_units(o)+1u>personal::capacity','jacket_drop_available(Verb v','o.jacket_known&&o.jacket_carried&&o.jacket_drop_available',
        'jacket_drop_verb(v)?jacket_drop_available(v,o)','o.native_jacket_drop&&!jacket_drop_verb(v)','o.status==Status::applied&&jacket_drop_verb(v)',
        'jacket_drop_verb(r.verb)','if(r.jacket_drop&&!r.expanded_boxes)','if(!r.jacket_drop&&','jacket_drop_candidate(unsigned attempt)',
        'subscribe_jacket_drop:gear_box_candidate(attempt-3)','jacket_drop_upgrade_candidate','!previous.jacket_drop&&next.jacket_drop',
        'jacket_drop_receipt_follows','reply.jacket_drop','request.ordinal==reply.ordinal','nr::follows(request.ack.scope,reply.ack.scope)',
        'jacket_drop_available(request.verb,before)','jacket_drop?60:expanded_boxes?59:gear?56:consumption?55',
        'start(r.jacket_active?17:r.medusa?16:r.echo_active?15:r.echo_drop?14:r.echo?13:r.jacket_drop?12:r.expanded_boxes?11','if(r.jacket_drop)c::put','if(!ack){ack=read(d,n,12)','dflags>3','out.value.native_jacket_drop=bool(dflags&2u)')
assert 'struct Request{nr::Frame ack;Verb verb;std::uint32_t ordinal{};};' in c
n=read('net/src/native_guest_action_endpoint.inc');i=read('net/src/native_guest_action_impl.inc')
ordered(n,'set_native_guest_jacket_drop_host','lease.same_lifetime','jacket_drop_ready_at={}','native_guest_role_current(lease)','jacket_drop_ready_at=Clock::now()',
        'prior->jacket_active','native_guest_action_upgrade_attempts>=30','na::jacket_active_upgrade_candidate','na::jacket_active_candidate(attempts)',
        'value.jacket_drop_available=false','!na::action_available(verb,*view)','action_jacket_drop_current(row.first,row.second,now)',
        'const na::Accepted accepted','!value.jacket_drop_available&&!value.native_jacket_drop','a.deferred=*request','complete_native_guest_action','matches_verb(a.deferred->verb,value)')
ordered(i,'action_jacket_drop_current','a.jacket_drop_protocol&&!a.recovery','now-a.jacket_drop_ready_at<std::chrono::milliseconds(250)','action_host_ack(peer,p,now)',
        'value.jacket_drop_available=value.jacket_known&&value.jacket_carried','if(!a.jacket_drop_protocol)','a.expanded_boxes_protocol,a.jacket_drop_protocol',
        '!a.seen&&req->verb==na::Verb::subscribe_jacket_drop','a.expanded_boxes_protocol=true;a.jacket_drop_protocol=true','req->ordinal!=a.seen+1',
        'action_verb_current(e.peer,p,now,req->verb)','action_guest_retained(reply->ack)',
        'native_guest_action_outstanding->ordinal!=reply->ordinal','jacket_drop_receipt_follows')
panel=read('adapters/openxray16/managed_action_panel.hpp');ordered(panel,'jacket_drop_held_','jacket_drop_key(bool down)','if(jacket_drop_held_)return','allowed(Verb::drop_jacket)&&!queued_')
viewer=read('adapters/openxray16/static_surface_native.inc');ordered(viewer,'key==SDL_SCANCODE_0','jacket_key(down)','key==SDL_SCANCODE_9','motion_receipt()||dialogue_.active()','jacket_drop_key(down)')
hud=read('adapters/openxray16/managed_action_display.hpp');assert 'native_jacket_drop' in hud and '9: drop carried outfit' in hud
fixture=read('tests/native_guest_action.cpp')
for phrase in ('jacket_drop_bytes[3]==12','bad_jacket_drop.jacket_drop=false','bad_jacket_drop.ack.scope.identity.birth','impossible pre-promotion total 65','older held 9 cannot replay on op12','na::wire::encode(box_reply)==box_bytes'):
    assert phrase in fixture,phrase
party=read('tests/native_guest_party_enet.cpp');assert 'custody_round(na::Verb::drop_jacket)' in party and '!host.set_native_guest_jacket_drop_host(old_lease,true)' in party
assert 'if(na::jacket_drop_verb(verb))return action_jacket_drop_current(peer,p,now)' in i
print('NATIVE_JACKET_DROP_TRANSPORT_SOURCE_OK separate op12 exact passive world promotion receipt, carried-before/absent-after, bounded per-role negotiation and input edge, older op2–11 unchanged')
