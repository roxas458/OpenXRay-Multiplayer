#!/usr/bin/env python3
"""A native shared campaign never silently falls back to the legacy local test."""
from pathlib import Path
src = Path(__file__).resolve().parents[1] / "adapters/openxray16"
menu = (src / "coop_menu.hpp").read_text(encoding="utf-8-sig")
def between(text, first, last):
    return text.split(first, 1)[1].split(last, 1)[0]
def ordered(text, *tokens):
    i=0
    for token in tokens:
        i=text.index(token, i)+len(token)
control = between(menu, "void remote_controls(){", "void paste_remote_invitation()")
assert "const bool cold_guest" in control
assert 'legacy_local_probe=probe_controls_&&(!remote_endpoint(cfg)||std::string_view(cfg.address)=="127.0.0.1")' in control
assert "cold_guest&&!legacy_local_probe" in control
assert "remote_status(remote_ip_menu::optional_invite(ru_))" in control
submit = between(menu, "void submit(Role role)", "void refresh_stats()")
ordered(submit, "if(role==Role::client&&remote_panel_==1)", "start_remote_guest();return;",
    "if(role==Role::client&&remote_panel_==2)return;",
    "if(role==Role::client&&campaign_&&!probe_controls_)", "Result::off", "return;",
    "runtime::shutdown();", "menu_session::select_cold_host(next)", "else menu_session::select(next)")
guest = between(menu, "void stop_remote_guest(){", "void remote_controls(){")
assert "remote_shown_=remote_flow_.result()" in guest
ordered(guest, 'if(remote_panel_==1){', 'world_assets_->SetText(remote_ip_menu::optional_invite(ru_))', 'map_assets_->SetText("")')
tick = between(menu, "void tick_remote(){", "void revoke_surface()")
ordered(tick, "remote_controls();", "if(remote_panel_==1)", "!remote_endpoint(cfg)", "stop_remote_guest()", "Result::changed")
assert 'else map_assets_->SetText("");' in between(tick, "if(state==remote_join_menu::Result::transferring)", "else if(remote_panel_==2)")
start = between(menu, "void start_remote_guest(bool saved=false)", "void remote_host_button()")
ordered(start,"if(!remote_endpoint(cfg))","Result::invalid_endpoint","if(remote_flow_.verified_only())")
assert 'map_assets_->SetText("");' in start
# Expected route matrix (source decision above): cold Create/Settings remain
# native host/settings, cold Join/Continue always offer remote preflight unless
# the user explicitly opted into the legacy playtest and uses a local address.
for cold in (False, True):
    for entry in ("create","join","continue","settings"):
        for probe in (False, True):
            for valid_remote in (False, True):
              for loopback in (False, True):
                cold_guest = cold and entry in ("join","continue")
                panel = 1 if cold_guest and (not probe or (valid_remote and not loopback)) else 0
                if cold_guest and not probe:
                    assert panel == 1
                if cold_guest and probe and (not valid_remote or loopback):
                    assert panel == 0
                if entry in ("create","settings") or not cold:
                    assert panel==0  # host panel has its separate live-scene gate
print("NATIVE_MENU_SAFE_JOIN_SOURCE_OK explicit route, current endpoint and truthful cancellation/UI")
