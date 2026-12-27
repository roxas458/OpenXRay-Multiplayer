"""Static adapter linkage and fail-closed remote preflight boundaries; no build."""
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
A=ROOT/'adapters/openxray16'
menu=(A/'coop_menu.hpp').read_text(encoding='utf-8')
probe=(A/'remote_join_probe.hpp').read_text(encoding='utf-8')
host=(A/'remote_checkpoint_host.hpp').read_text(encoding='utf-8')
runtime=(A/'runtime_impl.hpp').read_text(encoding='utf-8')
bridge=(A/'bridge.cpp').read_text(encoding='utf-8')
labels=(A/'remote_join_menu_text.hpp').read_text(encoding='utf-8')
assert '#include "remote_join_probe.hpp"' in menu
assert 'remote_flow_.start({true,!g_pGameLevel,campaign_' in menu
assert 'if(remote_panel_==1&&from==saved_member_button_){start_remote_guest(true);return;}' in menu
assert 'if(role==Role::client&&remote_panel_==1){start_remote_guest();return;}' in menu
assert 'SDL_GetClipboardText()' in menu and 'void paste_remote_invitation()' in menu
assert 'SDL_SetClipboardText(code->c_str())' in menu
assert 'remote_probe_.remember_member(true)' in menu
assert 'remote_join_menu::host_transfer().scene_lost()' in runtime
assert 'remote_join_menu::host_transfer().stop()' in menu
assert 'remote_join_menu::host_transfer().tick()' in runtime
assert 'party_rollback::host_live_package_proof()' in host
source=host.split('bool source_current()const noexcept',1)[1].split('bool new_admission_current()',1)[0]
assert 'native_custody_clear()' not in source
assert 'return source_current()&&party_rollback::host_source_admission_idle()&&party_rollback::native_custody_clear()' in host
assert 'dropin_local::same(both->package,*source_)' in host
assert 'native::attach_remote_checkpoint_listener(' in host and 'native::publish_remote_checkpoint_listener(' in host
assert 'std::make_unique<Endpoint>()' not in host
assert 'remote_checkpoint_attachment->same(listener)' in bridge
assert 'void fence_dropin_base() noexcept {\n    retire_remote_checkpoint_attachment();' in bridge
assert 'source.same(listener)' in bridge
assert 'bootstrap::newer(actual->base,prior.base)' in host
assert 'admitted=resume_->approved' in host and 'offered_count_=resuming_?' in host
assert 'void stop()noexcept{resume_.reset()' in host
assert 'current' in host and 'HostState::waiting_resume' in host
assert 'remote_checkpoint_source->same(writer_source)' in bridge
assert 'native::visit_remote_native_owner(connection_,listener,writer' in host
assert 'native::pump_remote_checkpoint_listener(' in host
assert 'startup_.observe(actual,request)' in host
assert 'native::visit_remote_checkpoint_native_requests(' in host
assert 'startup_.clear()' in host
assert 'host.prepared_member_sources()' in menu
assert 'approve_checkpoint_native_guest(' not in host
assert 'invitation_count=bootstrap::max_managed_guests' in host
assert 'approved_.push_back(std::move(approved))' in host
assert 'session,ip_.c_str(),approved_,listener_life_->mark(),true)' in host
assert 'previous->binding().player()==approved->binding().player()' in host
assert 'if(source_&&invites_[n]&&fresh_[n]&&!copied_[n])' in host
assert 'remote_member_auth::recover_host_invitation(' in host
assert 'party_rollback::host_package_directory()' in host
assert 'ids->size()>1' in probe and 'saved_picker_.begin(owner,selected,*ids)' in probe and 'ra::Role::guest' in probe
assert 'host.invitation_copied(index,ok)' in menu
assert 'next_invite_=(index+1)%offered_count_' in host
assert 'copy_label(ru_,transfer.invitation_index(),transfer.offered_invites())' in menu
assert 'cp::stage(' in probe and 'connect_checkpoint_transfer(' in probe
assert 'mounted_->witness().digest==selected.content' in probe
assert 'socket_->authorize_checkpoint_transfer(selected,mounted_->witness().digest' in probe
assert 'remote_level_entry' not in probe and 'menu_session::select' not in probe
assert 'native role confirmation still pending' in labels and 'waiting for native character confirmation' in labels
assert 'Native gameplay join remains closed' not in labels
assert 'static_surface::queue_remote(std::move(socket),std::move(imported)' in probe
assert 'exact&&remote_probe_.reserve_verified_scene(true)' in menu
assert 'remote_probe_.poll_verified_scene()' in menu
assert 'socket_->reserve_checkpoint_native_load(*completed,route_owner_->mark(),true)' in probe
assert 'reservation->owner_lifetime().same(route_owner_->mark())' in probe
reserve=probe.split('bool reserve_verified_scene(bool consent)',1)[1].split('bool remember_member',1)[0]
assert 'mounted_current(' not in reserve and 'mounted_->witness().digest' in reserve
print('REMOTE_JOIN_MENU_SOURCE_OK explicit menu invite, exact live host checkpoint, separate private staging; no native join or runtime claim')
