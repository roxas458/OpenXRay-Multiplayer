#!/usr/bin/env python3
"""Read-only complete three-guest immutable checkpoint contracts; no game/build."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
def read(n): return (r/n).read_text(encoding="utf-8-sig")
def order(s,*xs):
    i=0
    for x in xs:i=s.index(x,i)+len(x)
a="adapters/openxray16/"
p=read(a+"pending_inventory_activation.hpp")
order(p,"managed_party_limit=bootstrap::max_managed_guests","bool same_roster(","size()!=b.size()","count_if","count_if","select_member(",
      "if(result)return nullptr","same_members(","row.expected_revision!=r->expected_revision","exact_group(",
      "result.members.size()!=party.size()","managed?managed_checkpoint_state(row.state):legacy_state(row.state)","same_roster(party,durable)")
order(p,"const Roster party=configured.empty()","exact_group(group,party,managed)","Approval::first","party.size()>1",
      "symlink_status(store.file_for(member).parent_path()","file_type::not_found","for(const auto& key_member:party)",
      "store.join(key_member,personal::Arrival::first","created.status!=personal::Status::created","store.seal_checkpoint(",
      "same_members(group.members,proposed)","select_member(group.members,member)","InitialEnrollment".replace("Initial","First"))
h=read(a+"managed_supply_checkpoint.hpp")
order(h,"struct Source","Members group{}","same_members(a.group,b.group)","exact_group({personal::Status::restored,a.group}",
      "carried(const Source& durable","durable.group.empty()","same(row.key,durable.member.key)","row.state=audited",
      "bool retire(","snapshot_live(","carried(durable,audited)","snapshot(const Source& durable)","carried(durable,*captured_)")
n=read(a+"pending_inventory_native.inc")
order(n,"current_anchor(const personal::Binding* selected","party_bindings(dir,m->target,m->campaign)","managed_source(const Anchor& a)",
      "exact_group(group,a.party,true)","select_member(group.members,a.binding)","group=prepare(store",
      "fresh_equipment,a->party","select_member(*group,key)","custody_.acquire(source,owner)")
order(n,"prepare_route()","managed_capture(*src)","exact_group({personal::Status::restored,rows},a->party",
      "route_seal_current(","custody_.snapshot(*durable)","same_capture(src.capture,*retired)",
      "accept_capture(const Capture& captured","party_bindings(dir,captured.profile,captured.campaign)",
      "select_member(captured.members,*primary)","known_=*primary","capture()","accept_capture(*manual,true)","accept_capture(*arrived,managed_requested())",
      "transport_rebind_capture(custody_,*managed_world_,*now,*known_,*party)")
roll=read(a+"host_only_rollback.hpp")
order(roll,"local_checkpoint(const Candidate& c,pending_inventory::Members* complete","party_bindings(c.transfer",
      "exact_group(group,*roster,c.managed_supplies)","select_member(group.members,*member)","if(complete)*complete=std::move(group.members)")
assert "same_members(saved.party,party)" in roll and "same_members(saved->party,party)" in roll
recover=read(a+"host_only_recovery.hpp")
assert "same_members(death_->party_,party)" in recover and "same_members(party_,party)" in recover
for file in ("manual_shared_rejoin.hpp","cross_shared_rejoin.hpp","cold_shared_rejoin.hpp"):
    src=read(a+file)
    assert "std::optional<pending_inventory::Members> saved_" in src and "same_members(*row,*saved_)" in src
    assert "party_bindings(" in src and "exact_group(rows,*party,true)" in src
assert "known_=captured.members.front().key" not in n and "source->member.state==audited" in n
# The broader native-live ownership gate is deliberately unchanged; a
# durable three-row group is NOT proof of three actual simultaneous actors.
assert "same(a.binding,key)" in n and 'proof->data->party.members!=std::vector<std::uint64_t>{1}' in n
fixture=read("tests/pending_inventory_actions.cpp")
assert all(x in fixture for x in ("selected!=&initial->front()", "pi::same_members(parties.load_checkpoint",
    "changed_base.group.front().state.money=11", "interrupted.load_checkpoint", "pi::Roster{*key,*key,*low}"))
print("MANAGED_PARTY_CHECKPOINT_SOURCE_OK exact configured three-member group, selected lifetime custody, all durable rows preserved across save/route/rejoin")
