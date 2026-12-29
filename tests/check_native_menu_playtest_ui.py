#!/usr/bin/env python3
"""Regression for 794x596 playtest menu state and per-frame UI reinitialization."""
from pathlib import Path
A=Path(__file__).resolve().parents[1]/"adapters/openxray16"
menu=(A/"coop_menu.hpp").read_text(encoding="utf-8-sig")
labels=(A/"remote_join_menu_text.hpp").read_text(encoding="utf-8-sig")
layout=(A/"coop_menu_layout.hpp").read_text()
controls=menu.split("void remote_controls(){",1)[1].split("void paste_remote_invitation()",1)[0]
tick=menu.split("void tick_remote(){",1)[1].split("void revoke_surface()",1)[0]
guest=controls.split("if(panel==1){",2)[-1].split("}else if(panel==2)",1)[0]
host=controls.split("}else if(panel==2)",1)[-1]
# Inactive/error states cannot show an active verification caption; pairing
# and the separately confirmed map admission still have their own phases.
assert "else if(cancelling)help_->SetText(remote_join_menu::guest_busy_hint(ru_));" in guest
assert "remote_join_menu::guest_retry_hint(ru_)" in guest and "remote_join_menu::guest_hint(ru_)" in guest
assert "remote_join_menu::guest_verified_hint(ru_)" in guest
# Host room endpoint is the attached listener, not stale preference or the
# intentionally private internal native host socket. Credential count is not occupancy.
assert "transfer.menu_listener_address()" in host and "transfer.menu_listener_port()" in host
assert "host.active_guests()" in tick and "host.authenticated_readers()" in tick
assert "host.offered_invites()" not in tick and "remote_ip_menu::automatic_slots" not in tick
assert "remote_join_menu::listener_endpoint" in host
assert "if(ip_->IsEnabled()==host_active)ip_->Enable(!host_active);" in controls
assert "if(port_->IsEnabled()==host_active)port_->Enable(!host_active);" in controls
# Real native loopback is now a valid route; only an explicitly opted-in
# legacy probe may keep its old local-probe button.
endpoint=menu.split("bool remote_endpoint(",1)[1].split("void init_admission_controls",1)[0]
assert 'parse_checkpoint_draft(Role::client' in endpoint and '127.' not in endpoint
assert 'legacy_local_probe' in controls
button=menu.split("void remote_host_button()",1)[1].split("void copy_remote_invitation()",1)[0]
assert 'parse_checkpoint(Role::host' in button and '127.' not in button
# Missing active renderer capability fails before any checkpoint transfer;
# verified map confirmation still independently repeats the capability gate.
start=menu.split("void start_remote_guest(bool saved=false)",1)[1].split("void remote_host_button()",1)[0]
assert start.index("if(remote_load_wait_||remote_flow_.busy())")<start.index("if(remote_flow_.verified_only())")<start.index("// Check the installed active renderer")<start.rindex("if(!static_surface::remote_map_available())")<start.index("remote_flow_.start(")
# Layout invalidation must precede any InitCustomEdit and geometry work.
geometry=menu.split("void layout_controls(){",1)[1].split("void release_edit()",1)[0]
assert geometry.index("if(layout_stamp_&&*layout_stamp_==stamp)return;")<geometry.index("const auto g=layout::geometry")<geometry.index("place(ip_,g.ip)")
assert "layout_stamp_.reset();" in menu
assert "g.panel.h-=100.f" in layout and "if(!settings&&!admission)" in layout
assert 'OXRMP_HOST_LINE(offering,"Игра открыта для подключения."' in labels
print("NATIVE_MENU_PLAYTEST_UI_SOURCE_OK: truthful phase/endpoint/active-player display; native loopback and cached compact layout")
