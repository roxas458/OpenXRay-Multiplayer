#!/usr/bin/env python3
"""Multiple same-PC durable guest IDs require actual current local selection."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]; a=r/'adapters/openxray16'
def order(s,*xs):
    n=0
    for x in xs:n=s.index(x,n)+len(x)
picker=(a/'saved_guest_profiles.hpp').read_text()
order(picker,'class SavedGuestProfiles','std::optional<Selection> offer_', 'owner_', 'std::vector<Guid> members_', 'std::optional<Guid> selected_', 'ids.size()>1&&ids.size()<=bootstrap::max_managed_guests', 'std::adjacent_find', 'void clear()', 'bool begin(', 'checkpoint_transfer::valid(offer)', 'offer_=offer', 'bool current(', 'checkpoint_transfer::same(*offer_,offer)', 'choices(', 'current(owner,offer)&&!selected_', 'bool choose(', '!consent||selected_||!current(owner,offer)||members_!=locally_rechecked', 'binary_search', 'selected_=selected', 'selected(', 'members_==locally_rechecked')
assert 'Credential' not in picker and 'Secret' not in picker
probe=(a/'remote_join_probe.hpp').read_text()
order(probe,'SavedGuestProfiles saved_picker_', 'void stop()', 'saved_picker_.clear()', 'saved_choices()const', '!saved_member_||resume_required_||invited_', 'saved_picker_.choices(owner_,*selected)', 'choose_saved_member(', '!consent', 'mounted_current(true)', 'saved_picker_.current', 'ra::members(ra::Role::guest', 'saved_picker_.choose', 'authenticated(', 'saved_picker_.staged()&&!saved_picker_.has_choice()', 'saved_picker_.current(owner,selected)', 'mounted_current(true)', 'if(saved_member_)', 'if(resume_required_)', 'resume_required_->member.player()', 'observer_action::same(credential_->binding(),resume_required_->member)', 'else{', 'saved_picker_.staged()', 'ra::members', 'saved_picker_.selected(owner,selected,*ids)', 'ra::load(ra::Role::guest,selected.offer.target,selected.offer.campaign,*chosen,true)', 'ids->size()>1', 'saved_picker_.begin(owner,selected,*ids)', 'return {};','ids->front()', 'authorize_checkpoint_transfer', 'invited_=true;saved_picker_.clear()')
menu=(a/'coop_menu.hpp').read_text()
order(menu,'saved_choice_buttons_', 'displayed_saved_members_', 'void stop_remote_guest()', 'displayed_saved_members_.clear()', 'remote_controls()', 'remote_probe_.saved_choices()', 'row->Enable(shown)', 'profile_display_code(displayed_saved_members_[n])', 'invite_button_->Show(!choosing)', 'choose_saved_label', 'choose_saved_hint', 'remote_probe_.remember_member(true)', 'remote_probe_.current_member_code()', 'const auto actually_displayed=displayed_saved_members_', 'remote_controls()', 'from==saved_choice_buttons_[n]', 'remote_address_==cfg.address', 'remote_port_==cfg.port&&remote_probe_.choose_saved_member(actually_displayed[n],true)')
print('SAVED_GUEST_PROFILES_SOURCE_OK explicit same-campaign multiple local identities, exact offer+local roster+chosen GUID, no fallback, automatic exact prior member unchanged')

# Blank invite/IP-only connect must resolve the exact local protected roster
# before attempting a new OE2 exchange. Proven empty is distinct from an
# unavailable read and must stay empty until the new credential is used.
assert 'class IpGuestProfiles final' in picker, "missing IP-only returning-profile resolution"
ip=picker.split('class IpGuestProfiles final',1)[1]
for exact in ('Decision::waiting','Decision::changed','Decision::fresh','Decision::single','Decision::multiple',
              'members_!=*locally_observed','checkpoint_transfer::same(*offer_,offer)',
              'std::adjacent_find','bootstrap::max_managed_guests'):
    assert exact in ip,exact
order(probe,'IpGuestProfiles ip_profiles_', 'void stop()', 'ip_profiles_.clear()', 'authenticated(',
      'ip_profiles_.observe(owner,selected,ids)', 'Decision::waiting','Decision::changed','Decision::multiple',
      'saved_picker_.begin(owner,selected,*ids)','saved_member_=true;ip_approval_=false',
      'Decision::single','ip_profiles_.single()', 'ra::load(ra::Role::guest','ip_profiles_.observe(owner,selected,confirmed)',
      'else if(choice==Decision::fresh)','begin_checkpoint_ip_pairing','ip_started_=true')
assert 'Decision::fresh' in probe and 'socket_->authorize_checkpoint_transfer' in probe
assert 'remote_probe_.saved_choices().empty()' in menu
fixture=(r/'tests/saved_guest_profiles.cpp').read_text()
for expected in ('Roster{})==Decision::changed','Roster{first})==Decision::single','Roster{first,second,third})==Decision::multiple',
                 'Roster{})==Decision::fresh','std::nullopt)==Decision::waiting','Roster{second,first})==Decision::changed'):
    assert expected in fixture,expected
real_enet=(r/'tests/checkpoint_transfer_enet.cpp').read_text()
order(real_enet,'pair_reader.persist_checkpoint_transfer_member(true)','Endpoint returning_ip',
      'ra::members(ra::Role::guest,returning_offer->offer.target','ip_login.observe(1,*returning_offer,known_profiles)',
      'IpDecision::single','IpDecision::multiple','picker.choose(1,*returning_offer,pair_invite->member',
      'returning_key->durable()','primary.pending_checkpoint_ip_pairings(attachment_owner.mark()).empty()',
      'returning_ip.authorize_checkpoint_transfer','returning_ip.received_checkpoint_transfer()->member().player()==pair_invite->member')
print('IP_RETURNING_GUEST_SOURCE_OK exact known member reused, explicit multiple picker, proven empty only OE2, no fallback on vault error or changed roster')
