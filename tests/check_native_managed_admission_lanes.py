"""Source-only regression: exact managed seed lanes and local solved-vs-sent cadence."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
def read(name):return (r/name).read_text(encoding="utf-8-sig")
def ordered(s,*tokens):
    at=0
    for token in tokens:at=s.index(token,at)+len(token)
seed=read("adapters/openxray16/native_guest_seed_gate.hpp")
pending=read("adapters/openxray16/pending_resident_actor.hpp")
runtime=read("adapters/openxray16/native_guest_host_runtime.hpp")
registry=read("adapters/openxray16/native_guest_registry.hpp")
bridge=read("adapters/openxray16/bridge.cpp")
ordered(seed,"class Handoff final", "std::array<std::optional<Row>,bootstrap::max_managed_guests>", "explicit Handoff(std::size_t active_limit=1)", "bool held(", "bool available(", "occupied<limit", "bool begin(", "role.same(row->lease.control_lifetime())", "std::optional<Sample> observed_seed(", "row->actual?", "row->initial", "bool retire(", "same_retirement_lifetime(lease)")
ordered(pending,"bool managed_feedback", "managed_.record", "if(native::observer_feedback", "preparation_.record", "managed_.observed_seed")
ordered(pending,"walk_position(const observer_control::Lease& lease)", "managed_.held(lease)", "managed_.observed_seed")
ordered(pending,"prepared_seed(const observer_control::Lease& lease)", "preparation_.current_sample", "observed_seed(const observer_control::Lease& lease)", "managed_.held(lease)", "managed_.observed_seed")
ordered(runtime,"std::optional<Nomination> nomination", "prepared_seed(lease)", "std::optional<Nomination> context_observation", "observed_seed(lease)")
ordered(runtime,"const auto n=nomination(lease)", "const auto n=context_observation(lease)", "native_guest_game_host::capture")
stage=registry[registry.index("std::optional<Handle> stage_prepared"):registry.index("std::optional<Observation> native_observation")]
ordered(stage,"const auto seed=pose_(lease)", "!valid_seed(seed)", "!attempt_frame(lease)", "++prepared_client_serial_")
assert "managed_hooks_&&allow_managed" in registry
assert 'managed_admission_ready(h,lease,binding,*request)' in (Path(__file__).resolve().parents[1]/'adapters/openxray16/native_guest_registry.hpp').read_text()
assert "desired.size()>bootstrap::max_managed_guests" in registry
ordered(bridge,"paired_preparations(", "native_guest_actor_binding(l)", "rows.size()>=bootstrap::max_managed_guests", "rows.push_back")
roster=read("adapters/openxray16/managed_guest_party.hpp")
ordered(roster,"struct Roster", "bool valid(", "max_managed_guests", "!contains(r,r.primary)", "member.player()", "bool same(", "observer_action::same(a.primary,b.primary)", "contains(b,member)")
ordered(bridge,"prepared_local_party(", "dropin_member::binding", "dropin_member::party_bindings", "const auto checked=dropin_member::binding", "observer_action::same(*first,*checked)")
ordered(bridge,"if(sealed)result.party=*sealed", "managed_guest_party::same(*result.party,*local)", "enable_observer_party_actions_host(local->members)", "native_guest_actor_binding(l)", "contains(*local,*m)")
ordered(bridge,"prepared_party=std::move(selected->party)", "prepared_transport.attach", "sync_prepared_guest_transport(", "paired_preparations(candidates,&*prepared_party)")
ordered(bridge,"current_prepared_guest_transport(", "prepared_transport.current(ticket,owner,endpoint.get(),epoch)", "managed_guest_party::same(*prepared_party,*local)", "native_guest_actor_binding(lease)", "current_prepared_guest_party(", "current_prepared_guest_transport(ticket,owner,lease)")
ordered(seed,"bool configure_party(", "same(configured_->roster,roster)", "!reusable(*row)", "configured_.emplace(", "bool available(", "configured_->roster.members.size()", "contains(configured_->roster,*member)", "observer_action::matches(*member,lease.offer())", "observer_action::same(*row->member,*member)", "occupied<limit")
ordered(pending,"bool managed_available", "managed_.configure_party(active_scope_,roster)", "managed_.available(lease,&member)", "bool begin_managed", "managed_available(lease,roster,member)", "managed_.begin(active_scope_,lease,role,*sample,now,&member)")
ordered(runtime,"managed_admission_party(", "current_prepared_guest_party(b->ticket,owner_.mark(),lease)", "same(row.participant.member,party->member)", "Registry::ManagedHooks hooks", "managed_admission_party(l)", "managed_available(l,party->roster,party->member)", "managed_admission_party(l)", "begin_managed(l,role,party->roster,party->member)")
assert "same exact member set cannot adopt a changed primary" in read("tests/native_guest_transport_bridge.cpp")
assert "second socket cannot impersonate an occupied stable member" in read("tests/native_guest_seed_gate.cpp")

fixture=read("tests/native_guest_seed_gate.cpp")
for phrase in ["actual solved body survives expired wire feedback", "three independent local handoff slots", "preserves all deferred inverses"]:assert phrase in fixture
assert "fresh seed after safe preflight refusal can stage once" in read("tests/native_guest_registry.cpp")
print("NATIVE_MANAGED_ADMISSION_LANES_SOURCE_OK bounded role bank, actual local vs transmitted seed, one-shot staging only after safe preflight")
