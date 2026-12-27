#!/usr/bin/env python3
"""Read-only wiring of manually acknowledged host restart with a fresh Probe."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]
def read(n):return (root/"adapters/openxray16"/n).read_text(encoding="utf-8-sig")
def between(s,a,b):return s[s.index(a):s.index(b,s.index(a))]
def ordered(s,*keys):
    at=0
    for key in keys:at=s.index(key,at)+len(key)
menu=read("coop_menu.hpp")
ordered(between(menu,"void start_probe()","void tick_probe()"),"cancel_rejoin()","revoke_surface()","probe_.clear_requirement()","check_.start(")
click=between(menu,"if(surface_&&from==surface_)","if(from==mode_&&entry_==Entry::settings)")
ordered(click,"const bool valid=","probe_.take_surface()","denied=static_surface::native_managed_requested()&&(!ticket||!ticket->authorize_initial_pairing())",
        "if(!denied)queued=static_surface::queue(","managed_join_refused(")
# The actual checked port/role must reach the title's effective settings.
# Previously Join queued the scene on the user-edited port but RejoinRunner
# silently compared the admitted Origin against the old launcher/default.
ordered(click,"cfg.port==probe_.observed_port()", "authorize_initial_pairing()", "static_surface::queue(",
        "if(queued&&static_surface::native_managed_requested())", "cfg.shared_campaign=true", "menu_session::select(cfg)")
assert click.count("menu_session::select(cfg)")==1
probe=read("dropin_menu_probe.hpp")
ordered(probe,"Result begin(","checked_.reset();stop()","discover(dir_)","std::make_unique<Endpoint>()","socket_->connect_dropin(")
assert "dropin_snapshot_complete()" in probe and "verify_export(root,*rec)" in probe and "dropin_local::same(*current,*rec)" in probe
ticket=read("static_surface_ticket.hpp")
auth=between(ticket,"bool authorize_initial_pairing()","bool automatic_pairing()")
ordered(auth,"current()","dropin_local::describe(","dropin_local::discover(","local_binding()","observer_action::matches(",
        "explicit_history().unavailable()","explicit_history().prior()","explicit_returning(","required_explicit_origin_=*prior","required_initial_member_=")
assert "authorize_initial_pairing" not in probe
recheck=between(ticket,"bool initial_pairing_still_current()","bool rejoin_still_current()")
ordered(recheck,"dropin_local::discover(","local_binding()","same_binding(","explicit_returning(*required_explicit_origin_")
for a,b in (("bool request_observer_control()","bool send_observer_control("),("bool request_observer_pairing(","ActionView action_view(")):
    assert "managed_pairing_authorized()" in between(ticket,a,b)
view=read("static_surface_native.inc")
ordered(between(view,"const auto managed_receipt=persistent_mode_","if(control_&&now>=next_input_)"),
        "motion_receipt()","native_managed_requested()","rejoin_origin(","explicit_history().remember(")
for a,b in (("bool queue(","bool start(CLevel&"),("bool start(CLevel&","bool stop(CLevel*")):
    ordered(between(view,a,b),"managed_pairing_authorized()","current()","rejoin_still_current()","initial_pairing_still_current()")
# Each Ticket::visit independently polls. A host save/route may revoke
# the old offer after receive() but before scene projection: only a returned
# false visit proves authority loss; callback failure/throw stays local.
ordered(between(ticket,"template<class Visitor>bool visit(Visitor&& inspect)","};"),"if(!current())return false;","inspect(","return true;")
recv=between(view,"Receipt receive()","void journal_focus(")
ordered(recv,"if(!actual)","if(grant_&&grant_!=actual->grant_serial){receipt=Receipt::authority_lost;return;}","if(!input_.acknowledge(*actual))return;")
scene=between(view,"const auto frame=persistent_.camera()","if(!persistent_.managed_frame(")
ordered(scene,"bool applied=false,authority_lost=false;","if(frame)authority_lost=!source_.link->visit(","applied=guest_actor::scene_rows::normalize(",
        "}catch(...){applied=false;}","if(!applied){close(authority_lost);return;}")
close=between(view,"void close(bool authority_lost=false)","void IR_OnActivate()")
ordered(close,"if(closing_)return;","authority_lost&&rejoin_origin_&&native_auto_rejoin_requested()","arm_auto_rejoin(","rejoin_origin_.reset()","request_disconnect()")
pure=read("managed_rejoin.hpp")
manual=between(pure,"inline bool explicit_matches(","class Retry final")
ordered(manual,"compatible(","fresh.base==live.base","live.token==old.socket","live.token.epoch!=fresh.base.epoch",
        "live.basis!=bootstrap::Basis::live_after_save","live.token.session==old.socket.session","live.token.peer>old.socket.peer",
        "live.token.serial>old.socket.serial","matches(old,fresh,live)","inline bool explicit_returning(","explicit_matches(",
        "load_checkpoint(","pending_inventory::exact_group(")
auto=pure[pure.index("class Retry final"):]
assert "explicit_matches" not in auto and "matches(*source_,candidate,live_offer)" in auto
runner=between(view,"class RejoinRunner final","RejoinRunner& auto_rejoin()")
assert "managed_rejoin::candidate(" in runner and "explicit_matches" not in runner
ordered(runner,"menu_session::effective()","cfg.role==menu_session::Role::client&&cfg.shared_campaign",
        'cfg.port==origin.port&&dropin_local::configured()==origin.transfer')
print("EXPLICIT_MANAGED_RESTART_SOURCE_OK fresh checked token and immutable same member group, no auto epoch weakening or unpaired queue")
