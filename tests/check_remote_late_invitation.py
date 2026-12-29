#!/usr/bin/env python3
"""Explicit genuine free stable invitation on the same live native host attachment."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
def read(n):return (r/n).read_text(encoding="utf-8-sig")
def ordered(s,*tokens):
    at=0
    for t in tokens:at=s.index(t,at)+len(t)
host=read("adapters/openxray16/remote_checkpoint_host.hpp")
ordered(host,"bool can_add_invitation()","HostState::offering","offered_count_<invitation_count","approved_.size()==offered_count_","bool add_invitation(bool consent,std::uint64_t pending_pair=0)","!consent","new_admission_current()","mounted_->current(scene_)","const auto package=*source_","approved_.reserve(invitation_count)","binding().player()!=invites_[n]->member","std::sort(old.begin()","ra::members(ra::Role::host","*actual!=old","pristine_namespace(root_)","load_closed_checkpoint","closed.members.size()>=invitation_count","ra::enroll_host","never revoke a preexisting identity","struct Undo","remote_member_auth::revoke","old.insert","exact_roster","ra::load","*exact_roster!=old","dropin_local::same(*source_,package)","append_remote_checkpoint_member(connection_,listener_life_->mark(),source_life_->mark(),credential,true,pending_pair)","undo.keep=true","invites_[slot].emplace","approved_.push_back(credential)","copied_[slot]=false","++offered_count_")
action=host[host.index("bool add_invitation("):host.index("bool ip_auto_approval()")]
for forbidden in ("stop()","close(","suspend()","publish_attached","begin_package(","remember_resume_plan()"):assert forbidden not in action,forbidden
ordered(host,"void invitation_copied(unsigned index,bool success)","!success","copied_[index]=true","remember_resume_plan()")
ordered(host,"void close(HostState result)","fresh_[n]&&!copied_[n]","remote_member_auth::revoke")
bridge=read("adapters/openxray16/bridge.cpp")
ordered(bridge,"struct RemotePreparedScope","lifetime::Mark registry_owner", "std::optional<native_guest_transport::Fence::Ticket> ticket")
bridge_append=bridge[bridge.index("bool append_remote_checkpoint_member"):bridge.index("bool pump_remote_checkpoint_listener")]
ordered(bridge_append,"remote_checkpoint_listener_current(expected,listener)","writer_source.same(*remote_checkpoint_source)",
        "if(remote_prepared_scope)","!held.ticket","held.registry_owner.alive()","held.listener.same(listener)","held.writer.same(writer_source)",
        "held.campaign!=approved->binding().campaign()","prepared_transport.current(*held.ticket,held.registry_owner,endpoint.get(),epoch)",
        "managed_guest_party::append_preserving(*prepared_party,approved->binding())","if(!expanded)return false;",
        "if(!endpoint->append_attached_checkpoint_member(listener,writer_source,approved,true,pending_pair))return false;",
        "prepared_party->members.swap(expanded->members)","return true;")
for forbidden in ("prepared_transport.before_reset(","prepared_transport.attach(","prepared_nominations.clear(","remote_prepared_scope.reset(","prepared_party.reset(", "prepared_remote_party("):
    assert forbidden not in bridge_append,forbidden
ordered(bridge,"RemotePreparedScope scope{*remote_checkpoint_attachment,writer_source,request.member().campaign(),owner,{}};",
        "prepared_transport.attach(endpoint.get(),epoch,owner,context,retire)","scope.ticket=*ticket;remote_prepared_scope=scope;")
roster=read("adapters/openxray16/managed_guest_party.hpp")
ordered(roster,"append_preserving(","!valid(old)","old.members.size()>=bootstrap::max_managed_guests","contains(old,member)",
        "member.manifest()!=old.primary.manifest()","member.campaign()!=old.primary.campaign()","auto next=old;next.members.push_back(member)","valid(next)")
roster_fixture=read("tests/native_guest_seed_gate.cpp")
for token in ("append_preserving(resumed,*member1)", "candidate->members[0],*member2", "append_preserving(live_roster,*member3)",
              "append_preserving(*third_approved,*foreign_member)", "append_preserving(live_roster,*other_campaign_member)"):
    assert token in roster_fixture,token
ep=read("net/src/checkpoint_transfer_endpoint.inc")
ordered(ep,"auto roster=approved","std::sort(roster.begin()","checkpoint_approved=std::move(roster)","bool Endpoint::append_attached_checkpoint_member","!consent","attached_checkpoint_transfer_listener(owner)","p_->dropin","checkpoint_source_current()","checkpoint_source->native.same(source)","approved->role()!=ra::Role::host","!approved->durable()","checkpoint_approved.size()>=bootstrap::max_managed_guests","checkpoint_native_load_vote_active()","checkpoint_sleep_active()","checkpoint_load_vote_controls_clear","checkpoint_load_vote_cohort(now,true,pending_pair)","ENET_PEER_STATE_DISCONNECTED","binding.campaign()!=published.campaign","binding.manifest()!=published.target.manifest","old->binding().player()==binding.player()","ra::load","observer_action::same(fresh->binding(),binding)","checkpoint_approved.push_back(fresh)")
append=ep[ep.index("bool Endpoint::append_attached_checkpoint_member"):ep.index("bool Endpoint::pump_attached_checkpoint_transfer_listener")]
for forbidden in ("checkpoint_revoke","checkpoint_stop_attached","enet_peer_disconnect","checkpoint_source.reset","publish_checkpoint","checkpoint_session=","checkpoint_peers.clear","role="):assert forbidden not in append,forbidden
party=read("net/src/checkpoint_native_party_endpoint.inc")
ordered(party,"Endpoint::checkpoint_native_member_slot","checkpoint_remote_peer(lease)","checkpoint_scene_host_open","observer_action::same(row->control.lane->member,member)","p_->checkpoint_approved[n]","slot=std::uint8_t(n+2)","publish_checkpoint_native_party","checkpoint_native_member_slot(source.lease,source.member)","rp::Stamp{*slot")
gift=read("adapters/openxray16/remote_gift_registry.inc")
ordered(gift,"remote_gift_transfer","checkpoint_native_member_slot(row.lease,row.member)","if(!slot)return S::denied","*slot==t.slot","exact->birth==t.birth","exact->role==t.role","remote_gift_reach(sender,receiver)")
menu=read("adapters/openxray16/coop_menu.hpp")
ordered(menu,"transfer.can_add_invitation()","new_invitation(ru_)","saved_member_button_->Show(add)","void add_remote_invitation()","host.add_invitation(true)","copy_remote_invitation()","remote_panel_==2&&from==saved_member_button_","add_remote_invitation()")
fixture=read("tests/checkpoint_transfer_enet.cpp")
ordered(fixture,"frozen vote roster","original_slot","checkpoint_native_member_slot(*lease,host_credential->binding())","other_host_credential,false","host_credential,true","append_attached_checkpoint_member(attachment_owner.mark(),attached_source.mark(),other_host_credential,true)","primary.checkpoint_native_member_slot(*lease,host_credential->binding())==original_slot","Endpoint late_reader","late_reader.authorize_checkpoint_transfer","late_reader.received_checkpoint_transfer()->live()","!late_reader.is_ready()","attached_receipt.live()")
print("REMOTE_LATE_INVITATION_SOURCE_OK explicit append only to exact existing live listener, all durable absent and active members retain their stable slot, new actual authentication independent")

print("REMOTE_LATE_INVITATION_BORROW_SOURCE_OK atomic exact attached Endpoint and native borrow roster append; existing peers/primary/slots preserved, third peer may join without resetting Registry")
