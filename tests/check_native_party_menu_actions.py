#!/usr/bin/env python3
"""Source-level contract for actions painted in the original host/guest menu."""
from pathlib import Path
src = Path(__file__).resolve().parents[1] / "adapters/openxray16"
menu, host, text = [(src / k).read_text(encoding="utf-8-sig") for k in
                    ("coop_menu.hpp", "remote_checkpoint_host.hpp", "remote_join_menu_text.hpp")]
def region(s, a, b):
    return s[s.index(a):s.index(b, s.index(a)+len(a))]
def order(s, *parts):
    pos=0
    for part in parts:
        pos=s.index(part,pos)+len(part)
controls=region(menu,"void remote_controls()", "void paste_remote_invitation")
assert "const bool cancelling=remote_load_wait_||remote_flow_.busy();" in controls
for b in ("join_", "remote_button_"):
    assert b+"->SetText(cancelling?remote_join_menu::cancel_join_label" in controls
assert "if(remote_load_wait_||remote_flow_.busy()){stop_remote_guest();" in menu
assert "HostState::offering&&listener_life_?listener_life_->mark():lifetime::Mark{}" in host
for t in ("close_session_label","confirm_close_label","cancel_resume_label","cancel_setup_label","close_hint","cancel_join_label"):
    assert "OXRMP_REMOTE_TEXT("+t in text and t+"(ru_)" in menu
handler=region(menu,"void remote_host_button()", "void copy_remote_invitation()")
order(handler,"HostState::offering", "mark.same(displayed_listener_)", "if(!close_armed(mark))",
      "close_listener_=mark;", "return;", "host.stop()")
assert "close_listener_.same(mark)" in menu and "std::chrono::steady_clock::now()<close_until_" in menu
click=region(menu,"void SendMessage(", "if(surface_&&from==surface_)")
order(click,"const auto presented_panel=", "const auto presented_listener=", "remote_controls();",
      "presented_panel!=remote_panel_", "presented_state!=displayed_host_state_",
      "!presented_listener.same(displayed_listener_)", "presented_close!=displayed_close_", "remote_host_button();")
assert 'stop_remote_guest();clear_close_request();remote_panel_=~0u;' in menu
tick=region(menu,"void tick_remote()", "void revoke_surface()")
order(tick,"const auto waiting=host.waiting_for_native_owner()", "if(close_armed(", "remote_join_menu::close_hint(ru_)",
      "displayed_auto_armed_", "remote_ip_menu::auto_warning(ru_)", "displayed_ip_request_", "remote_ip_menu::compare(ru_)", "help_->SetText((std::string(remote_join_menu::maps_waiting(ru_))", "remote_ip_menu::assigned_slots(ru_)", "remote_ip_menu::host_hint(ru_)")
assert "map_assets_->SetText((std::string(remote_join_menu::maps_waiting" not in tick
# Inspecting options or submitting invalid fields is not consent to stop the host.
draft=region(menu,"if(from==mode_&&entry_==Entry::settings)", "if(from==shared_")
assert "host_transfer().stop()" not in draft
submit=region(menu,"void submit(Role role)", "runtime::shutdown();")
order(submit,"if(role==Role::client&&probe_controls_){start_probe();return;}",
      "if(validation!=menu_session::Input::ok)", "if(role!=Role::solo&&!save_name(false))return;",
      "remote_join_menu::host_transfer().stop();")
print("NATIVE_PARTY_MENU_ACTIONS_SOURCE_OK: truthful labels, exact listener close confirmation, unobscured party status")
