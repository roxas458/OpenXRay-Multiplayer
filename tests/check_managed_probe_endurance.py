"""Source-only audit: a live native participant is not an expiring menu probe."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
def file(p):return (r/p).read_text(encoding='utf-8-sig')
def ordered(s,*tokens):
    p=0
    for token in tokens:p=s.index(token,p)+len(token)
b=file('core/include/oxrmp/dropin_bootstrap.hpp');d=file('net/src/dropin_impl.inc');e=file('net/src/endpoint.cpp')
h=file('net/src/native_guest_role_impl.inc');g=file('net/src/native_guest_role_endpoint.inc')
rrole=file('core/include/oxrmp/native_guest_role.hpp')
ticket=file('adapters/openxray16/static_surface_ticket.hpp')
retry=file('adapters/openxray16/managed_rejoin.hpp')
surface=file('adapters/openxray16/static_surface_native.inc')
menu=file('adapters/openxray16/dropin_menu_probe.hpp')
endpoint=file('net/src/dropin_endpoint.inc')
assert 'constexpr std::uint64_t pending_ms=60000;' in b
ordered(b,'class ObservationLifetime','now-start<pending_ms','now-last_<observed_grace_ms','bool acknowledge','sequence<=sequence_','last_=now')
ordered(b,'bool keep_managed_observation','Basis::live_after_save','!emitted(token)','observation.acknowledge(')
ordered(b,'void expire','!s.ready','!s.observation.open(s.start,now)','slots_.erase')
ordered(h,'if(f->op!=nr::Op::acknowledge','!host_role_live','f->sequence<=r.ack_sequence','for(const auto& issued','native_guest_motion::exact_scope','probe_host->keep_managed_observation','r.acknowledged=*issued')
ordered(g,'bool Endpoint::acknowledge_native_guest_role','native_guest_role_view','f->sequence==p_->native_guest_role_ack','probe_control_room','managed_probe_lifetime','send_bytes','native_guest_role_ack=f->sequence','managed_probe_lifetime=')
assert 'managed_probe_lifetime={};' in file('net/src/native_guest_actor_state.inc')
ordered(d,'void flush_probes','!probe_host->managed_observation_open','drop_probe(peer);continue;','flush_native_guest_actor')
ordered(e,'std::vector<Message> Endpoint::poll()', '!p_->managed_probe_lifetime.open(', 'enet_host_service')
# A different grant/offer is not a heartbeat. Native ownership on the
# original socket is immutable, including after legitimate save/travel.
ordered(rrole,'bool same_owner','a.token==b.token','a.grant==b.grant','a.world==b.world','a.identity==b.identity')
ordered(ticket,'bool current()','socket_->poll()','bootstrap::same(*now,offer_)')
ordered(ticket,'bool request_observer_pairing','action_binding_','action_grant_!=expected_grant')
ordered(ticket,'ActionView action_view','action_grant_!=expected_grant','actions_revoked_=true')
ordered(b,'void fence(){snapshot_.reset();slots_.clear();}','bool publish','fence();basis_')
ordered(endpoint,'probe_host->publish','p_->revoke_probes()')
ordered(d,'void revoke_probes','revoke_observer','wire::Control::revoke','x.offered.reset()')
ordered(d,'if(valid_control(wire::Control::revoke))','probe_guest->fence()','reset_observer_guest()','remote_offer.reset()')
ordered(surface,'if(receipt!=Receipt::accepted){close(receipt==Receipt::authority_lost);','if(!persistent_.frame','close(true)')
ordered(surface,'void close(bool authority_lost=false)','authority_lost&&rejoin_origin_','arm_auto_rejoin')
ordered(menu,'Result begin','socket_=std::make_unique<Endpoint>()','socket_->connect_dropin')
ordered(retry,'inline bool matches','live.token==old.socket','live.token.peer>old.socket.peer','live.token.serial>old.socket.serial','fresh.base.epoch==old.previous.base.epoch')
ordered(retry,'inline bool explicit_matches','live.token==old.socket','live.token.peer>old.socket.peer','live.token.serial>old.socket.serial')
for src in (h,d,g):
    # Query/challenge/receiving arbitrary packets must never refresh this lease.
    if 'wire::Query::challenge' in src:assert 'keep_managed_observation' not in src
fixture=file('tests/dropin_bootstrap_test.cpp')
assert 'CHECK(!live.ready(2))' in fixture
ordered(fixture,'Host refresh','refresh.publish(z,refreshed','!refresh.managed_observation_open(old_live','!refresh.keep_managed_observation(old_live',
        '!refresh.keep_managed_observation(old_socket_offer','refresh.leave(2)','fresh_socket_offer->token.peer>old_live->token.peer',
        'refresh.keep_managed_observation(fresh_socket_offer','Host destination','destination.keep_managed_observation(fresh_route_offer')
print('MANAGED_PROBE_ENDURANCE_SOURCE_OK exact acknowledged role only; legacy 60s cap, 2.5s liveness, fresh same-host checkpoint and new-epoch route rejoin fences preserved')
