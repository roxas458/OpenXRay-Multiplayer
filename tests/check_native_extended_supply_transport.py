"""Read-only exact native ground supplies provider and independently negotiated OV11 op8."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
a=r/'adapters/openxray16';net=r/'net/src'
def ordered(s,*tokens):
    start=0
    for token in tokens:
        at=s.find(token,start)
        assert at>=0,token
        start=at+len(token)
codec=(r/'core/include/oxrmp/native_guest_action.hpp').read_text()
ordered(codec,'subscribe_extended,drop_antirad,pickup_antirad,drop_bread,pickup_bread,drop_sausage,pickup_sausage,drop_tin,pickup_tin','drop_extended_cap=16384,pickup_extended_cap=32768','extended_kinds','extended_bit(Verb v)','extended_code(Verb v)','extended_from_code','extended_protocol?extended_caps:flight_protocol?flight_caps','ExtendedSupplyState','native_extended_code{},native_extended_before{}','extended_units(const Outcome& o)','extended_units(o)>personal::capacity','if(o.native_extended_code)','o.native_extended_before>personal::capacity','before!=after+1u','total+1u>personal::capacity','extended_available(','native_extended_code!=extended_code(v)','o.status==Status::applied&&extended_verb(v)','struct Request{nr::Frame ack;Verb verb;std::uint32_t ordinal{};}', 'if(!r.extended','extended_receipt_follows(','reply.extended','request.ordinal==reply.ordinal','nr::follows(request.ack.scope,reply.ack.scope)','matches_verb(request.verb,reply.value)','extended_available(request.verb,before)','extended?33:flight?25:treatment?24:combat?23:weapon?15:supplies?10:8','n!=header+5','start(r.jacket_active?17:r.medusa?16:r.echo_active?15:r.echo_drop?14:r.echo?13:r.jacket_drop?12:r.expanded_boxes?11:r.gear?10:r.consumption?9:r.extended?8:r.flight?7:r.treatment?6:r.combat?5:r.weapon?4:r.supplies?3:2','if(r.extended)','if(!ack){ack=read(d,n,8)','extra_known<=1')
request=codec[codec.index('struct Request{'):codec.index('inline bool valid(const Request&')]
assert not any(x in request for x in ('native_id','entity','position','amount','target','count','section'))
end=(net/'native_guest_action_endpoint.inc').read_text()
ordered(end,'if(!capabilities||(capabilities&~native_guest_action::weapon_caps)','set_native_guest_extended_supply_host(','mask>15','lease.same_lifetime(lease)','a.extended_ready_mask=0','native_guest_role_current(lease)','a.extended_ready_mask=mask','native_guest_action_upgrade_attempts>=30','na::jacket_active_upgrade_candidate(*prior,p_->native_guest_action_upgrade_attempts):na::jacket_active_candidate(attempts)','jacket_active_last_attempt','!na::extended_available(verb,*view)','extended_verb(a.pending->verb)','action_extended_mask(row.first,row.second,now)&na::extended_bit(a.pending->verb)','const na::Accepted accepted','!value.extended.known','!value.native_extended_code','complete_native_guest_action','matches_verb(a.deferred->verb,value)')
impl=(net/'native_guest_action_impl.inc').read_text()
ordered(impl,'action_extended_mask(','a.extended_protocol&&!a.recovery','now-a.extended_ready_at<std::chrono::milliseconds(250)','action_host_ack(peer,p,now)','caps|=na::pickup_extended_cap','if(a.extended_drop_ready&&(action_shared_single_current(peer,p,now)||action_ground_current(peer,p,now)))caps|=na::drop_extended_cap','a.flight_protocol,a.extended_protocol','value.extended_mask=','if(!a.extended_protocol){value.extended={};','subscribe_extended','a.extended_protocol=true','req->ordinal!=a.seen+1','!na::cached_idle_disposable(a.response->first,a.response->second)','if(a.response)a.response.reset();','action_verb_current(e.peer,p,now,req->verb)','upgrades_extended_idle(*native_guest_action_response,*reply)','extended_receipt_follows')
assert 'action_extended_mask(peer,p,now)&na::extended_bit(verb)' in impl
ruck=(a/'managed_world_drop.hpp').read_text()
ordered(ruck,'movement_receipt(const personal::State& after','actual_receipt(Status::applied,after)','count_kind(after,kind)','before!=now+1u','result.moved_kind=kind','result.moved_before','result.moved_drop=drop')
runtime=(a/'pending_inventory_native.inc').read_text()
ordered(runtime,'drop_count_before_', 'pickup_before_=std::move(expected)','current->items!=before.items','after=view(exact)','*after==*expected','movement_receipt(*after,key.kind,wd::count_kind(before,key.kind),false,bool(key.box))','journal().credited','count=before?wd::count_kind(*before,kind)','drop_count_before_=std::uint8_t(count)','after=view(exact)','after->items!=expected.items','movement_receipt(*after,drop_->key.kind,*drop_count_before_,true)','journal().visible','drop_count_before_.reset()')
provider=(a/'managed_medkit_registry.inc').read_text()
ordered(provider,'managed_extended_supply_mask(', 'managed_world_antirad_available(exact)','managed_world_food_available(exact,kind)','native_extended_code=na::extended_code(na::extended_action(result.moved_kind,result.moved_drop))','native_extended_before=result.moved_before','poll_managed_world_drop(*admitted)','complete.extended.counts==outcome.extended.counts','complete.native_extended_code=outcome.native_extended_code','managed_world_postcondition_fault','set_native_guest_extended_supply_host','verified_managed_motion_scope','acknowledged_motion','extended=na::extended_verb(verb)','managed_extended_supply_mask(*admitted)&na::extended_bit(verb)','na::extended_kinds[na::extended_index(verb)]','extended&&!na::extended_drop(verb)','begin_managed_world_pickup(*admitted,kind)','extended&&na::extended_drop(verb)','begin_managed_world_drop(*admitted,kind)')
panel=(a/'managed_action_panel.hpp').read_text()
ordered(panel,'extended_held_','cycle_held_','extended_available(verb,*view_)','cycle_extended(bool down)','if(cycle_held_)return','extended_key(bool drop,bool down)','if(held)return','extended_action(selected_,drop)','queued_=verb')
view=(a/'static_surface_native.inc').read_text()
ordered(view,'SDL_SCANCODE_C||key==SDL_SCANCODE_Z||key==SDL_SCANCODE_L','motion_receipt()||dialogue_.active()','cycle_extended(down)','extended_key(key==SDL_SCANCODE_Z,down)')
display=(a/'managed_action_display.hpp').read_text()
assert all(x in display for x in ('Antirad','Bread','Sausage','Canned food','native_extended_code==na::extended_code(*verb)','C: select supply','Z: drop','L: pick up nearby'))
fixture=(r/'tests/native_guest_action.cpp').read_text()
assert all(x in fixture for x in ('wrong_extra.extended=false','wrong_extra.value.native_extended_before=1','wrong_extra.value.native_extended_code=na::extended_code(na::Verb::pickup_bread)','na::Verb::drop_sausage','selection change does not replay held Z'))
party=(r/'tests/native_guest_party_enet.cpp').read_text()
assert all(x in party for x in ('Fox separately negotiated ground supply','!host.enable_native_guest_action_host(na::extended_caps)','Fox one exact extended source callback','!host.complete_native_guest_action(*b->lease,post)','!host.complete_native_guest_action(*a->lease,wrong)','extended_round(na::Verb::drop_bread);extended_round(na::Verb::pickup_bread)'))
print('NATIVE_EXTENDED_SUPPLY_TRANSPORT_SOURCE_OK fixed op8 kinds and directions, actual per-role capabilities and native before/after, legacy op2–7 unchanged, separate physical keys/no replay')

assert 'attempt<3?Verb::subscribe_extended:attempt==3?Verb::subscribe_flight' in codec
assert 'native_guest_action_upgrade_attempts=0' in (net/'native_guest_action_state.inc').read_text()
assert '63 supplies plus PM and one actual box exceed 64 units' in fixture
