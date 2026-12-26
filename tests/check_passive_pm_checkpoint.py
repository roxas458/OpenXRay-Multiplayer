#!/usr/bin/env python3
"""Read-only durable passive PM compatibility and no-enrollment/active-action grant."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]
def read(n):return (root/n).read_text(encoding="utf-8-sig")
def between(s,a,b):return s[s.index(a):s.index(b,s.index(a))]
def ordered(s,*tokens):
    at=0
    for token in tokens:at=s.index(token,at)+len(token)
a="adapters/openxray16/"
provider=read(a+"pending_inventory_activation.hpp")
units=between(provider,"inline unsigned managed_unit_count(","inline bool managed_state(")
ordered(units,"row.kind==personal::Kind::ammo9x18?1u:row.count","managed_carry_units(","units+=managed_unit_count(row)")
shape=between(provider,"inline bool managed_state(","inline bool legacy_state(")
ordered(shape,"personal::valid(state)","!state.health","state.outfit","state.detector","!state.money","bool matching_hand=!state.hand",
        "personal::Kind::pm","++pm>1","item.count!=1","matching_hand=matching_hand||item.id==state.hand","personal::Kind::ammo9x18","++passive_ammo>1","item.count>64","resident_inventory::supplies","matching_hand&&matching_detector&&managed_carry_units(state)<=personal::capacity")
legacy=between(provider,"inline bool legacy_state(","using Witness=")
ordered(legacy,"personal::valid(state)","medkit_count(state)>1","!state.money||std::none_of","row.kind==personal::Kind::pm||row.kind==personal::Kind::ammo9x18",
        "managed?managed_state(row.state):legacy_state(row.state)")
assert "||state.outfit" not in legacy # known-money native outfit never falls back to legacy diagnostic
fixture=read("tests/pending_inventory_actions.cpp")
ordered(fixture,"equipped_jacket.outfit=8","!pi::legacy_state(equipped_jacket)","old_logical_outfit.money.reset()","pi::legacy_state(old_logical_outfit)","active_outfit_group", "!pi::exact_group(active_outfit_group,*managed,false)","active_outfit_key,*managed,pi::Approval::first")
profile=read("core/include/oxrmp/personal_profile.hpp")
valid=between(profile,"inline bool valid(const State&","inline State starter()")
assert "i.condition>1000" in valid and "i.kind==Kind::pm" in valid and "i.rounds>(i.kind==Kind::pm?8u:0u)" in valid and "single&&i.count!=1" in valid
starter=between(profile,"inline State managed_starter()","inline State managed_armed_starter()")
assert "Kind::pm" not in starter and "Kind::ammo9x18" not in starter
armed=between(profile,"inline State managed_armed_starter()","struct Record")
ordered(armed,"managed_starter()","Kind::pm,1,1000,0","Kind::ammo9x18,8,1000,0")
ordered(profile,"inline Bytes encode(","i.condition,2","i.rounds,1","inline std::optional<Record> decode(","entry.condition=u16()","entry.rounds=")
first=provider[provider.index("inline std::optional<std::vector<personal::CheckpointMember>> prepare("):]
ordered(first,"Approval::first","StarterKit::managed_armed","first_equipment_ready()","store.seal_checkpoint(","state==personal::managed_recipe(kit)","FirstEnrollment(")
runtime=read(a+"pending_inventory_native.inc")
assert "managed_requested()?!managed_state(rows.front().state):!legacy_state(rows.front().state)" in runtime
assert "managed_requested()?managed_state(arrived->members.front().state):legacy_state(arrived->members.front().state)" in runtime
assert "!legacy_state(rows->front().state)" in runtime
handoff=read(a+"managed_supply_checkpoint.hpp")
ordered(handoff,"bool retire(","pending_inventory::managed_state(audited)","captured_=audited","snapshot_live(","pending_inventory::managed_state(audited)",
        "durable.member.expected_revision,audited","snapshot(","durable.member.expected_revision,*captured_")
rollback=read(a+"host_only_rollback.hpp")
assert "pending_inventory::exact_group(group,*member,c.managed_supplies)" in rollback
assert "group->state==personal::managed_recipe(saved->kit)" in rollback
for name in ("cold_shared_rejoin.hpp","cross_shared_rejoin.hpp","manual_shared_rejoin.hpp","managed_rejoin.hpp"):
    assert "pending_inventory::exact_group(" in read(a+name)
supplies=read(a+"resident_inventory.hpp")
catalog=between(supplies,"supplies{{","}};")
assert "Kind::pm" not in catalog and "Kind::ammo9x18" not in catalog
debit=read(a+"managed_supply_debit.hpp")
ordered(debit,"bool supply(","resident_inventory::supplies", "project(","!supply(kind)","auto after=before","pending_inventory::managed_state(after)")
pickup=read(a+"managed_world_drop.hpp")
ordered(pickup,"inline std::optional<personal::State> project(","pending_inventory::managed_state(before)","auto next=before")
print("PASSIVE_PM_CHECKPOINT_SOURCE_OK one exact optional active PM and one ammo box, physical-unit count, no default/returning/equip grant; supply projections preserve exact equipment, existing codec and recovery routes")
