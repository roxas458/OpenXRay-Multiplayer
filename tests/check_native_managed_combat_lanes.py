"""Read-only guard for exact OV8 native visual evidence and isolated stale OV9 lanes."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
def read(name):return (r/name).read_text(encoding="utf-8-sig")
def ordered(s,*tokens):
    start=0
    for token in tokens:start=s.index(token,start)+len(token)
impl=read("net/src/native_combat_impl.inc")
endpoint=read("net/src/native_combat_endpoint.inc")
state=read("net/src/native_guest_actor_state.inc")
body=impl[impl.index("managed_combat_current("):impl.index("bool shot_source_current(")]
ordered(body,"host_role_live", "role.acknowledged", "role.acknowledged->frame.solved.step>source.step", "if(body.request)", "solved_body_live", "body.last->solved.step!=source.step", "body.last->sample.body==source.actor.body", "body.verified_at", "role.solved->step!=source.step", "role.step_at")
ordered(endpoint,"bool Endpoint::publish_native_managed_combat", "same_party_actor", "managed_combat_current", "rows.push_back({source,row,*witnessed})", "if(!found)complete=false", "native_managed_combat_rows=std::move(rows)", "return complete")
assert "Clock::time_point source_at" in state
ordered(impl,"for(const auto& source:native_managed_combat_rows)", "now-source.source_at", "managed_combat_current", "rows.push_back(source.row)", "const auto source=std::find_if(native_managed_combat_rows", "source->source_at", "frame.source_age_ms.push_back")
codec=read("core/include/oxrmp/native_combat.hpp")
ordered(codec,"bool same_visual_state", "previous.size()!=current.size()", "prior.stock.kind==Kind::idle&&next.stock.kind==Kind::idle", "next.step<prior.step", "prior.step=next.step", "prior==next")
ordered(impl,"stage.timed?nc::same_visual_state", "milliseconds(250)", "nc::Frame frame", "++stage.sequence;stage.last=rows")
assert "!nc::same_visual_state({host,player},{host})" in read("tests/native_combat.cpp")
fixture=read("tests/native_solved_body_enet.cpp")
assert "new actual OV8 body can precede its next OV4 grant" in fixture
fixture=read("tests/native_guest_four_party_enet.cpp")
assert "a stale visual lane cannot erase another guest" in fixture
for name in ("adapters/openxray16/native_combat_capture.hpp","adapters/openxray16/native_npc_perception_capture.hpp"):
    capture=read(name)
    ordered(capture,"visit_managed_sensory_party", "if(!current)", "visit_managed_solved")
print("NATIVE_MANAGED_COMBAT_LANES_SOURCE_OK independently witnessed actual body step, per-owner age and selective withdrawal")
