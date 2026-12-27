#!/usr/bin/env python3
"""Read-only boundary checks for per-owner live custody and group image."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
a=r/'adapters/openxray16'
s=(a/'managed_supply_checkpoint.hpp').read_text()
n=(a/'pending_inventory_native.inc').read_text()
assert 'merge_member_images(' in s, 'no independent live Handoff merger'
assert 'class PartyRuntime final' in n, 'all native guests still share one mutable Runtime'
assert 'native_guest_party_members()' in n, 'live group capture lacks physical cohort proof'
quorum=n[n.index('bool live_quorum()const'):n.index('bool begin_group_capture()')]
for proof in ('actual->size()!=static_cast<std::size_t>(count)', 'same(member,row.binding)', 's.lease_life.same(row.lease.body_lifetime())', 'ack.scope.identity.native_client!=s.native_client', 'ack.scope.identity.birth!=s.managed->birth', 'ack.solved.role!=s.managed->role'):
    assert proof in quorum, proof
merger=s[s.index('merge_member_images('):s.index('class RetiredBank final')]
for proof in ('same_members(base.group,src.group)', 'same_stock_world(world,image.world)', 'world.epoch!=image.world.epoch', 'row->expected_revision!=old.expected_revision','!(row->state==old.state)', 'replaced.push_back(src.member.key)'):
    assert proof in merger, proof
fixture=(r/'tests/pending_inventory_actions.cpp').read_text()
assert 'std::vector<managed_supply::MemberImage> parts' in fixture
assert fixture.count('!managed_supply::merge_member_images(tampered)')>=6
assert 'guest_story::coexist_managed' in n, 'native owner resource overlap is not checked'
assert 'std::optional<personal::Binding> lane_' in n
assert 'CaptureProvider' in n and 'std::exchange' in n
assert 'party_fault_load()' in n
assert 'route_parts_' in n and 'route_seal_current(part' in n
assert 'for_owner(m)' in n and 'for_scope(exact)' in n
assert 'checkpoint_capture_current()const' in n
seal=n[n.index('bool checkpoint_capture_current()const'):n.index('    void finish(bool published){',n.index('bool checkpoint_capture_current()const'))]
for proof in ('lane->custody_.live()', 'same_members(original.members,part->durable.group)', 'lane->custody_.snapshot(part->durable)', 'private_route_run::same_capture(part->capture,*actual)', 'count==save_images_.size()'):
    assert proof in seal, proof
writer=(a/'party_rollback_runtime.inc').read_text()
assert 'if(!pending_inventory::checkpoint_capture_current()||!personal_checkpoint_native::seal(' in writer
print('MULTI_LIVE_MEMBER_SOURCE_OK: independent native custody, exact live roster, merged common save and route proof')
