#!/usr/bin/env python3
"""Read-only composition oracle for exact NPC snapshot cursor and identity freshness."""
from pathlib import Path
R=Path(__file__).resolve().parents[1]
def read(path):return (R/path).read_text(encoding="utf-8")
def ordered(s,*tokens):
    at=0
    for token in tokens:at=s.index(token,at)+len(token)
scene=read("net/src/npc_scene_impl.inc");capture=read("net/src/npc_scene_endpoint.inc")
names=read("net/src/native_npc_identity_impl.inc");mirror=read("core/include/oxrmp/native_npc_identity.hpp")
endpoint=read("net/src/native_guest_actor_endpoint.inc")
ordered(capture,"for(auto [id,model]:models)","a->life!=AgentLife::alive","npc_identity_rows=std::move(identities)","npc_image->rows==rows","npc_scene::same_membership","npc_sampled<std::chrono::milliseconds(120)","p_->npc_image=std::make_shared<const npc_scene::Image>")
ordered(scene,"npc_scene::removed_or_replaced(p.scene_page->rows,npc_image->rows)","p.scene_page.reset();p.scene_offset=0;","const bool withdrawal","p.scene_last","!withdrawal&&now-p.scene_started","p.scene_page=npc_image","probe_scene_room(peer,bytes.size())","send_bytes(peer,bytes)","p.scene_last=p.scene_page")
ordered(names,"names::still_exact(*stage.pending,npc_identity_rows)","names::can_pulse(stage.sequence,stage.last_complete)","stage.pending=candidate","probe_scene_room(peer,bytes.size())","stage.last_complete=stage.sequence")
assert "*stage.pending!=candidate" not in names
ordered(mirror,"p.scope.actor_sequence!=scope_->actor_sequence","view_.reset();started_=now","highest_=pending_highest_;received_=started_","now-received_<std::chrono::milliseconds(1800)")
assert "native_npc_identity_mirror.fresh(Clock::now())" in endpoint
assert "mirror.apply(own,*f,now)" in names
print("NATIVE_NPC_SCENE_DELIVERY_SOURCE_OK actual membership before pose throttle, prompt tombstone cursor replacement, exact near-set continuation, partial repair, first fragment age")

# Partial label generations are separate visual data: a locally skipped
# page neither disconnects the whole managed guest nor exposes stale labels.
ordered(mirror,"void discard_generation", "view_.reset()", "discarded_=true", "bool apply(", "if(p.op==Op::pulse)", "discard_generation(p,now)", "if(p.sequence>sequence_)", "discard_generation(p,now)", "work_.size()!=p.offset", "discard_generation(p,now)")
assert 'bool needs_repair()const noexcept' in mirror
ordered(names,"names::can_pulse(stage.sequence,stage.last_complete)","!stage.repair_requested", "if(fresh)stage.repair_requested=false", "stage.pending=candidate")
assert 'stage.repair_requested=true' in names and '!stage.pending' in names
assert 'native_npc_identity_repair_attempts' in endpoint
fixture=read("tests/native_npc_identity.cpp")
assert 'missing_first.needs_repair()' in fixture and 'missing_middle.needs_repair()' in fixture
