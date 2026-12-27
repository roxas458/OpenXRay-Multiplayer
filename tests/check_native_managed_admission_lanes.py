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
ordered(seed,"class Handoff final", "std::array<std::optional<Row>,bootstrap::max_managed_guests>", "explicit Handoff(std::size_t active_limit=1)", "bool held(", "bool available(", "occupied<active_limit_", "bool begin(", "role.same(row->lease.control_lifetime())", "std::optional<Sample> observed_seed(", "row->actual?", "row->initial", "bool retire(", "same_retirement_lifetime(lease)")
ordered(pending,"bool managed_feedback", "managed_.record", "if(native::observer_feedback", "preparation_.record", "managed_.observed_seed")
ordered(pending,"walk_position(const observer_control::Lease& lease)", "managed_.held(lease)", "managed_.observed_seed")
ordered(pending,"prepared_seed(const observer_control::Lease& lease)", "preparation_.current_sample", "observed_seed(const observer_control::Lease& lease)", "managed_.held(lease)", "managed_.observed_seed")
ordered(runtime,"std::optional<Nomination> nomination", "prepared_seed(lease)", "std::optional<Nomination> context_observation", "observed_seed(lease)")
ordered(runtime,"const auto n=nomination(lease)", "const auto n=context_observation(lease)", "native_guest_game_host::capture")
stage=registry[registry.index("std::optional<Handle> stage_prepared"):registry.index("std::optional<Observation> native_observation")]
ordered(stage,"const auto seed=pose_(lease)", "!valid_seed(seed)", "!attempt_frame(lease)", "++prepared_client_serial_")
assert "managed_hooks_&&allow_managed&&!has_managed_role()" in registry
assert "desired.size()>bootstrap::max_managed_guests" in registry
ordered(bridge,"paired_preparations(", "native_guest_actor_binding(l)", "rows.size()>=bootstrap::max_managed_guests", "rows.push_back")
fixture=read("tests/native_guest_seed_gate.cpp")
for phrase in ["actual solved body survives expired wire feedback", "three independent local handoff slots", "preserves all deferred inverses"]:assert phrase in fixture
assert "fresh seed after safe preflight refusal can stage once" in read("tests/native_guest_registry.cpp")
print("NATIVE_MANAGED_ADMISSION_LANES_SOURCE_OK bounded role bank, actual local vs transmitted seed, one-shot staging only after safe preflight")
