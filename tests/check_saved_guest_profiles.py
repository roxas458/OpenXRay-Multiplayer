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
