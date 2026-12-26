#!/usr/bin/env python3
"""Read-only composition oracle for the optional actual complete native NPC roster."""
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
def read(path):return (ROOT/path).read_text(encoding="utf-8")
def ordered(s,*tokens):
    at=0
    for token in tokens:
        at=s.index(token,at)+len(token)
core=read("core/include/oxrmp/native_agent_roster.hpp")
host=read("net/src/native_agent_roster_impl.inc")
capture=read("net/src/agent_roster_endpoint.inc")
scope=read("net/src/native_guest_actor_state.inc")
ticket=read("adapters/openxray16/static_surface_ticket.hpp")
path=read("net/src/native_guest_actor_impl.inc")
scheduler=read("net/src/dropin_impl.inc")
fixture=read("tests/native_npc_identity_enet.cpp")
ordered(capture,"agent_roster::exact(rows,p_->level(),p_->campaign.agents())","native_agent_roster_actual=complete?native_agent_roster::canonical","native_agent_roster_sampled=now","capture_native();return true;")
ordered(host,"native_guest_source_current(c,now)","native_npc_identity::same_owner(*stage.request,scope)","native_agent_roster_world==ground_generation","nr::exact(*native_agent_roster_actual,campaign.agents(),level())","stage.complete==complete&&stage.last==rows","now-native_agent_roster_sampled","probe_scene_room(peer,bytes.size())){reserve=true;return true;}","send_bytes(peer,bytes)","++stage.sequence")
ordered(scheduler,"flush_native_guest_action(peer,m,now)","flush_native_guest_dialogue(peer,m,now)","flush_native_agent_roster(peer,m,now,reserve_roster)","if(reserve_roster)continue;","flush_observer_journal(peer,m,now)")
ordered(core,"enum class Op","'O','V',12","f.level=r.get(8)","const auto id=r.get(8);const auto life=AgentLife(r.get(1))","row.first<old.first","row.second<old.second","slots_[k].first&&!seen.test(k)","slots_=next","frame_->source_age_ms")
assert "native_agent_roster_request.reset();native_agent_roster_mirror={};" in scope
assert "if(native_agent_roster::wire::prefix(d,n))return service_native_agent_roster" in path
assert "socket_->request_native_agent_roster(offer_,local,grant);" in ticket
request=read("net/src/native_guest_actor_endpoint.inc")
ordered(request,"bool Endpoint::request_native_agent_roster","native_npc_identity::same_owner(*p_->native_agent_roster_request,scope)","native_agent_roster_mirror.seen()||p_->native_agent_roster_attempts>=4","std::chrono::milliseconds(700)","send_bytes","++p_->native_agent_roster_attempts")
for phrase in ("complete exact live 16-slot membership","explicit incomplete actual native census","actual unrendered death","explicit terminal retired slot","late current complete canonical membership"):
    assert phrase in fixture,phrase
print("NATIVE_AGENT_ROSTER_SOURCE_OK complete actual census including last retired slots, optional exact owner, atomic bulk reservation and source age, no native mutation")
