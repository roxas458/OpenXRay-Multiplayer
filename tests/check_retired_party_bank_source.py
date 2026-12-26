#!/usr/bin/env python3
"""Read-only proof of independent retired native Handoffs. No game/build."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
def read(n):return (r/n).read_text(encoding="utf-8-sig")
def order(s,*xs):
    i=0
    for x in xs:i=s.index(x,i)+len(x)
a="adapters/openxray16/"
bank=read(a+"managed_supply_checkpoint.hpp").split("class RetiredBank final",1)[1]
order(bank,"struct Entry {Handoff custody;TransportWorld world;}","entries_{}","retired_source()",
      "can_resume(","same_stock_world(e->world,live)","e->custody.snapshot(exact)","stash(",
      "retired.retired_source()","contains(src->member.key)","same_stock_world(e->world,world)",
      "same_members(e->custody.retired_source()->group,src->group)","auto copy=world",
      "std::move(retired)","retired={};","restore(","!can_resume(exact,live)","std::move(slot->custody)","slot.reset()",
      "compose(","actual.members.size()!=durable.group.size()","contains(durable.member.key)",
      "select_member(actual.members,base.key)","row->expected_revision!=base.expected_revision",
      "!resident_inventory::same(base.key,durable.member.key)&&!(row->state==base.state)",
      "source=slot->custody.retired_source()","!same_stock_world(slot->world,live)",
      "select_member(durable.group,source->member.key)","slot->custody.snapshot(exact)","target->state=row->state")
native=read(a+"pending_inventory_native.inc")
order(native,"current_anchor(const personal::Binding* selected","party_bindings(dir,m->target,m->campaign)","same(member,*selected)","binding=*selected","RetiredBank retired_",
      "merge_retired(","retired_.compose(source,*world","managed_capture(","custody_.snapshot(source)","snapshot_live(source,owner,*state)")
acquire=native[native.index("std::optional<personal::State> acquire("):native.index("bool first_pending(")]
order(acquire,"custody_.live()","world_busy()","current_anchor(&key)","matches_offer(*a,lease,key)",
      "native::observer_action_binding(lease)","same(*pair,key)","const auto primary=current_anchor()",
      "!same(primary->binding,key)","exact_group(store.load_checkpoint","select_member(*group,key)",
      "retired_.can_resume(source,*live)","custody_.retired_source()","same_checkpoint(old->checkpoint,source.checkpoint)",
      "same_members(old->group,source.group)","retired_.stash(custody_,*managed_world_)","clear_view()",
      "retired_.restore(custody_,source,*live)","known_=key","custody_.acquire(source,owner)")
assert "merge_retired(*source,custody_.snapshot_live(*source,owner,audited))" in native
assert "merge_retired(*durable,custody_.snapshot(*durable))" in native
assert "merge_retired(*original,std::move(rebound),&*now)" in native
assert "retired_.clear()" in native and "if(failed_||(!retired_.empty()&&!custody_.engaged()))" in native
gate=read(a+"host_only_rollback.hpp")
order(gate,"bool enrolled(","std::count_if(armed_->party.begin()","member.key.campaign()==campaign",
      "managed_checkpoint_ready(","select_member(armed_->party,member)","bool present(","!enrolled(a.campaign,a.scope.identity.member)",
      "bool confirm_managed(","!enrolled(edge.campaign_,edge.player_)","same_members(saved.party,party)")
rejoin=read(a+"managed_rejoin.hpp")
assert "select_member(group.members,old.member)" in rejoin and "select_member(rows.members,member)" in rejoin
fixture=read("tests/pending_inventory_actions.cpp")
assert all(q in fixture for q in ("!bank.stash(custody,native_world)","bank.compose(low_source,native_world,*low_capture)",
    "bank.can_resume(changed_base,native_world)","!custody.retire(selected_owner.mark(),*resumed)",
    "pi::same_members(parties.load_checkpoint(profile,campaign,missing).members,group_save->members)"))
assert "party_gate.confirm_managed(owner,hor::Life::alive,*party_edge)" in read("tests/host_only_recovery.cpp")
print("RETIRED_PARTY_BANK_SOURCE_OK exact selected native role, independently retired rows merged across same stock history, any enrolled guest death pins full group")
