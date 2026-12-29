#!/usr/bin/env python3
"""Read-only menu integration for voluntary host-approved private-network admission."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]
a=root/'adapters/openxray16';menu=(a/'coop_menu.hpp').read_text();labels=(a/'remote_ip_approval_menu.hpp').read_text(encoding='utf-8-sig')
assert '#include "remote_ip_approval_menu.hpp"' in menu
assert (a/'remote_ip_approval_menu.hpp').read_bytes().startswith(b'\xef\xbb\xbf')
assert 'menu_text::russian(u##r)' in labels
assert 'if(code.size()!=16)return false;' in labels and "c>='A'&&c<='F'" in labels and '%4==0' in labels
assert 'bool valid()const noexcept{return id&&ipv4_label(address)&&fingerprint(code);}' in labels
assert 'id==other.id&&address==other.address&&code==other.code' in labels
assert 'Unverified request' in labels and 'Authentication still in progress.' in labels and 'No entry needed.' in labels
# The input path distinguishes optional pasted credentials, saved-profile
# reconnect, explicit IP admission, and invalid input. No silent fallback.
start=menu.split('void start_remote_guest(bool saved=false)',1)[1].split('void remote_host_button()',1)[0]
assert 'checkpoint_guest_ipv4(cfg.address)' in start
assert start.index('if(!saved&&invalid_pasted_invite_)')<start.index('const bool ip_approval=!saved&&!remote_invite_.complete();')<start.index('remote_flow_.start({true,!g_pGameLevel,campaign_,remote_address_,remote_port_,saved,ip_approval}')
assert 'exact&&remote_probe_.reserve_verified_scene(true)' in start and 'remote_flow_.verified_only()' in start
assert 'remote_flow_.start' in start and 'menu_session::select' not in start
assert 'invalid_pasted_invite_=!remote_invite_.complete()' in menu
paste=menu.split('void paste_remote_invitation()',1)[1].split('void start_remote_guest',1)[0]
assert paste.index('if(remote_invite_.complete()||invalid_pasted_invite_)')<paste.index('SDL_GetClipboardText()')
assert 'remote_invite_.clear();invalid_pasted_invite_=false;' in paste
assert 'if(remote_flow_.verified_only())' in paste and 'remote_probe_.remember_member(true)' in paste
# Pending rows come from the current host listener only. The exact
# previously displayed row must still be there after the UI refresh.
update=menu.split('void update_admission_controls(',1)[1].split('void resolve_admission(',1)[0]
assert 'panel==2&&displayed_host_state_==remote_join_menu::HostState::offering&&displayed_listener_.alive()' in update
assert 'transfer.pending_ip_joins()' in update and 'if(!row.valid())continue;' in update
assert 'if(previous&&*previous==row)' in update and 'actionable=showing&&!displayed_close_&&!displayed_auto_armed_' in update
resolve=menu.split('void resolve_admission(',1)[1].split('const char* fresh_guest_label()',1)[0]
assert '!(*shown==*displayed_ip_request_)' in resolve and '!listener.same(displayed_listener_)' in resolve and '!listener.alive()' in resolve and 'displayed_close_' in resolve
assert resolve.index('remote_status(remote_ip_menu::stale(ru_));return;')<resolve.index('host.approve_ip_join(shown->id,true)')
assert 'host.decline_ip_join(shown->id,true)' in resolve
send=menu.split('void SendMessage(',1)[1]
assert send.index('const auto presented_ip_request=displayed_ip_request_')<send.index('remote_controls();')<send.index('resolve_admission(presented_ip_request,presented_listener,from==admission_accept_)')
assert 'if(msg==BUTTON_CLICKED)' in send and 'from==admission_accept_||from==admission_reject_' in send
assert menu.count('host.approve_ip_join(')==1 and menu.count('host.decline_ip_join(')==1
# The host can explicitly opt into automatic trusted-network admission.
# Default listener mode comes from HostTransfer, not a local UI guess.
assert 'displayed_auto_approval_=listener&&transfer.ip_auto_approval()' in update
assert 'if(listener&&!displayed_auto_approval_)' in update
assert '!displayed_auto_approval_&&!displayed_close_&&auto_armed(displayed_listener_)' in update
change=menu.split('void change_auto_approval(',1)[1].split('const char* fresh_guest_label()',1)[0]
assert 'shown_auto!=displayed_auto_approval_' in change and 'shown_armed!=displayed_auto_armed_' in change and '!listener.same(displayed_listener_)' in change
assert change.index('if(!shown_auto&&!shown_armed)')<change.index('remote_status(remote_ip_menu::auto_warning(ru_));remote_controls();return;')<change.index('host.set_ip_auto_approval(enabled,true)')
assert 'host.ip_auto_approval()==enabled' in change and menu.count('host.set_ip_auto_approval(')==1
assert 'from==admission_mode_' in send and 'change_auto_approval(presented_auto,presented_auto_armed,presented_listener)' in send
assert 'If the host asks, compare the code.' in labels and 'trusted LAN/VPN' in labels
assert 'remote_probe_.waiting_ip_approval()' in menu and 'remote_ip_menu::display_code(remote_probe_.pairing_code())' in menu
assert 'remote_ip_approval_=invalid_pasted_invite_=false;' in menu and 'remote_ip_menu::join_timeout(ru_)' in menu
assert 'remote_ip_menu::join_failed(ru_)' in menu and 'host.active_guests()' in menu and 'host.offered_invites()' not in menu
# Verify the old explicit clipboard invitation and saved identity pathways
# remain independent. Successful approval is not admission or gameplay.
assert 'host.invitation_copied(index,ok)' in menu and 'remote_probe_.choose_saved_member(' in menu
assert 'remote_probe_.poll_verified_scene()' in menu and 'remote_flow_.verified_only()' in menu
assert 'authorize_checkpoint_transfer' not in resolve and 'reserve_verified_scene' not in resolve
print('REMOTE_IP_APPROVAL_MENU_SOURCE_OK: optional private-network request, exact displayed row/listener and explicit approve/decline, comparison-only fingerprint, unchanged verified checkpoint/native admission')
