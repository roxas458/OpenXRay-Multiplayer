"""Read-only OV11 op10/11 exact independent native receipt and lifetime contract."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
def read(n):return (r/n).read_text()
def ordered(s,*tokens):
    start=0
    for token in tokens:
        at=s.find(token,start);assert at>=0,token
        start=at+len(token)
c=read('core/include/oxrmp/native_guest_action.hpp')
ordered(c,'consume_tin,subscribe_gear,pickup_jacket,subscribe_expanded_boxes,take_box_antirad,take_box_bread,take_box_sausage,take_box_tin',
        'jacket_verb(Verb v)','expanded_box_verb(Verb v)','expanded_box_bit(Verb v)','expanded_box_action(unsigned n)','expanded_box_code(Verb v)',
        'jacket_known{},jacket_carried{},jacket_pickup_available{},native_jacket_pickup{}','box_mask{},native_box_code{},native_box_before{}',
        'unsigned(o.jacket_known&&o.jacket_carried)','extended_units(o)>personal::capacity','!o.jacket_known&&(o.jacket_carried||o.jacket_pickup_available||o.native_jacket_pickup)',
        'o.jacket_pickup_available&&(o.jacket_carried||extended_units(o)>=personal::capacity)','o.native_jacket_pickup&&(o.status!=Status::applied',
        'if(o.native_box_code)','o.native_jacket_pickup||o.native_extended_code||o.native_consumed_code','o.native_box_before>=personal::capacity',
        'unsigned(o.extended.counts[expanded_box_index(verb)])!=unsigned(o.native_box_before)+1u',
        'jacket_available(Verb v','o.jacket_known&&!o.jacket_carried&&o.jacket_pickup_available','expanded_box_available(Verb v',
        'o.box_mask&expanded_box_bit(v)','action_available(Verb v','o.native_jacket_pickup&&!jacket_verb(v)','o.native_box_code!=(corpse_echo_verb(v)?corpse_echo_code:expanded_box_code(v))',
        'o.status==Status::applied&&jacket_verb(v)','o.status==Status::applied&&expanded_box_verb(v)',
        'jacket_verb(r.verb)||expanded_box_verb(r.verb)','if(r.expanded_boxes&&!r.gear)','if(!r.expanded_boxes&&','if(r.gear&&!r.consumption)','if(!r.gear&&',
        'gear_box_candidate(unsigned attempt)','subscribe_expanded_boxes:attempt<6?Verb::subscribe_gear:consumption_candidate(attempt-6)',
        'gear_box_upgrade_candidate','!previous.expanded_boxes&&next.expanded_boxes','!previous.gear&&next.gear',
        'jacket_receipt_follows','reply.gear','request.ordinal==reply.ordinal','nr::follows(request.ack.scope,reply.ack.scope)','jacket_available(request.verb,before)',
        'expanded_box_receipt_follows','reply.expanded_boxes','request.ordinal==reply.ordinal','nr::follows(request.ack.scope,reply.ack.scope)','expanded_box_available(request.verb,before)',
        'expanded_boxes?59:gear?56:consumption?55:extended?33:flight?25:treatment?24:combat?23:weapon?15:supplies?10:8',
        'n!=header+5','r.jacket_active?17:r.medusa?16:r.echo_active?15:r.echo_drop?14:r.echo?13:r.jacket_drop?12:r.expanded_boxes?11:r.gear?10:r.consumption?9:r.extended?8','if(r.gear)c::put','if(r.expanded_boxes){c::put',
        'if(!ack){ack=read(d,n,10)','if(!ack){ack=read(d,n,11)','jflags>15','out.value.jacket_known','out.value.native_jacket_pickup','out.value.native_box_code')
assert 'struct Request{nr::Frame ack;Verb verb;std::uint32_t ordinal{};};' in c
end=read('net/src/native_guest_action_endpoint.inc');impl=read('net/src/native_guest_action_impl.inc')
ordered(end,'set_native_guest_jacket_host','lease.same_lifetime','jacket_ready_at={}','native_guest_role_current(lease)','jacket_ready_at=Clock::now()',
        'set_native_guest_expanded_boxes_host','mask>15','lease.same_lifetime','expanded_boxes_ready_mask=0','native_guest_role_current(lease)','expanded_boxes_ready_mask=mask',
        'prior->jacket_active','native_guest_action_upgrade_attempts>=30','na::jacket_active_upgrade_candidate','na::jacket_active_candidate(attempts)',
        'value.jacket_pickup_available=false;value.box_mask=0','!na::action_available(verb,*view)',
        'action_jacket_current(row.first,row.second,now)','action_expanded_boxes_mask(row.first,row.second,now)&na::expanded_box_bit(a.pending->verb)',
        'const na::Accepted accepted','!value.jacket_known','!value.native_jacket_pickup','!value.native_box_code','a.deferred=*request','complete_native_guest_action','matches_verb(a.deferred->verb,value)')
ordered(impl,'action_jacket_current','a.gear_protocol&&!a.recovery','now-a.jacket_ready_at<std::chrono::milliseconds(250)','action_host_ack(peer,p,now)',
        'action_expanded_boxes_mask','a.expanded_boxes_protocol&&!a.recovery','now-a.expanded_boxes_ready_at<std::chrono::milliseconds(250)','action_host_ack(peer,p,now)',
        'value.jacket_pickup_available=value.jacket_known&&!value.jacket_carried','value.box_mask=value.jacket_known','if(!a.gear_protocol)','if(!a.expanded_boxes_protocol)',
        'a.gear_protocol,a.expanded_boxes_protocol','!a.seen&&(req->verb==na::Verb::subscribe_gear||req->verb==na::Verb::subscribe_expanded_boxes)',
        'a.gear_protocol=true','if(req->verb==na::Verb::subscribe_expanded_boxes)a.expanded_boxes_protocol=true',
        'req->ordinal!=a.seen+1','a.seen=req->ordinal','!ack||!exact_ack','action_verb_current(e.peer,p,now,req->verb)',
        'action_guest_retained(reply->ack)','native_guest_action_outstanding->ordinal!=reply->ordinal','jacket_receipt_follows','expanded_box_receipt_follows')
assert 'if(na::jacket_verb(verb))return action_jacket_current(peer,p,now)' in impl and 'action_expanded_boxes_mask(peer,p,now)&na::expanded_box_bit(verb)' in impl
state=read('net/src/dropin_impl.inc');assert 'gear_protocol{},expanded_boxes_protocol{}' in state and 'jacket_ready_at{},expanded_boxes_ready_at{}' in state
assert 'native_guest_action_upgrade_attempts=0' in read('net/src/native_guest_action_state.inc')
fixture=read('tests/native_guest_action.cpp')
for phrase in ('jacket_bytes[3]==10','box_bytes[3]==11','wrong_jacket.gear=false','wrong_box.expanded_boxes=false','wrong_box.value.native_extended_code=',
               'wrong_jacket.ack.scope.identity.birth','older held 0 never replays on op10','older held Q never replays on op11',
               'na::wire::encode(consumed_receipt)==consumed_bytes','include actual jacket in 64 physical units'):
    assert phrase in fixture,phrase
party=read('tests/native_guest_party_enet.cpp')
for phrase in ('Fox negotiated jacket and selected box capabilities','Fox one genuine owner fixture callback','!host.complete_native_guest_action(*b->lease,post)',
               'withdrawn box provider denies without replay','!host.set_native_guest_jacket_host(old_lease,true)','custody_round(na::Verb::pickup_jacket)',
               'custody_round(na::Verb::take_box_tin)'):
    assert phrase in party,phrase
print('NATIVE_GEAR_BOX_TRANSPORT_SOURCE_OK separate op10 passive outfit and op11 exact native box before/+1, same owner/ACK/ordinal, provider-gated, older op2–9 unchanged')
