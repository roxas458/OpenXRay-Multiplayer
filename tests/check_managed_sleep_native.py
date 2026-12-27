#!/usr/bin/env python3
"""Read-only proof of the connected original host sleep coordinator source."""
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]
engine=Path(sys.argv[1]) if len(sys.argv)>1 else root/'engines/openxray16'
def r(path):return (root/path).read_text(encoding='utf-8-sig')
def a(name):return r('adapters/openxray16/'+name)
def ordered(s,*tokens):
    i=0
    for token in tokens:i=s.index(token,i)+len(token)
stock=(engine/'res/gamedata/scripts/ui_sleep_dialog.script').read_text()
ordered(stock,'function sleep_dialog:OnButtonSleep()', 'self:HideDialog()', 'xr_effects.disable_ui', 'ui_sleep_dialog.dream_callback','actor_is_sleeping',
        'function dream_callback()', 'level.change_game_time(0,hours,0)', 'forced_weather_change()', 'time_forwarded = true', 'db.actor.power = 1',
        'function dream_callback2()', 'xr_effects.enable_ui', 'tutorial_sleep', 'disable_info("actor_is_sleeping")', 'disable_info("sleep_active")')
patch=r('tools/patch_openxray.py');clock=patch[patch.index('lua_source=lua_source.replace(stock_clock'):patch.index('coop_files[level_script]')]
ordered(clock,'sleep_clock_prepare(', 'if (oxrmp_sleep_admission < 0) return;', 'Environment().ChangeGameTime(fValue);',
        'time_manager().change_game_time(value);','oxrmp_sleep_admission == 1 && oxrmp::runtime::sleep_clock_applied(', '!oxrmp_sleep_verified && oxrmp::managed_clock_change::record_stock_change(')
for name in ('request','time_begin','time_end','finish','cancel'):assert 'def("oxrmp_sleep_'+name+'"' in clock
gate=a('managed_sleep_state.hpp'); ordered(gate,'std::thread::id thread_{}','bool bind_owner()','bool propose(', 'bind_owner()', 'Phase::proposal','bool begin(', 'Phase::started','bool authorize(', 'Phase::authorized', 'bool prepare_clock(', 'Phase::applying', 'bool clock_matches(', 'before==before_&&after>=before', 'after-before-ms<=5000','bool applied(', 'Phase::applied', 'bool end_clock(', 'Phase::finishing', 'bool ui_finished(', 'Phase::echo_wait','bool finish(', 'Phase::echo_wait','clear();return true;')
assert 'case Phase::started:case Phase::authorized:stage(Phase::cancelled_ui)' in gate and 'case Phase::applying:case Phase::applied:' in gate
assert 'void reset_loaded_world()noexcept{clear();thread_={};}' in gate
assert 'real_loader.join();CHECK(!gate.busy());' in r('tests/managed_sleep_state.cpp')
native=a('managed_sleep_native.hpp'); req=native[native.index('int request(double value)'):native.index('bool time_begin(double value)')]
ordered(req,'!menu_session::wants_campaign()&&!native::shared_campaign()','input_phase(false)','echo_idle()', 'native_sleep_preflight_blocked()', 'sleep_prepare(', 'sleep_request(leases,', 'gate.propose(scopes_.front()', 'return 0;', 'current_role(', 'sleep_vote(', 'Vote::consented', 'if(!all)return true;', 'sleep_prepare(', 'sleep_begin(leases,', 'accepted=true;return true;', 'gate.begin(', 'return 2;')
# No original button has run if the outer native reborrow fails after network
# consent was consumed. The UI-start phase belongs only AFTER that check.
second=req[req.index('// Explicit SECOND click after consent.'):]
ordered(second,'accepted=true;return true;', 'if(!ok||!gate.begin(scopes_.front(),ticket_,hours_,now_ms()))','cancel();return 0;', 'return 2;')
# Every negative ticket remains cancelable during ACK/ground loss. An
# executing ballot has no transport timeout; preserve/retry failed cleanup.
retry=native[native.index('bool retry_cancelled()'):native.index('template<class Callback>')]
ordered(retry,'for(const auto& c:ballots_)','cancel_sleep_plan(', 'cancel_native_sleep_vote(', 'if(!plan||!ballot)cleared=false;', 'if(!cleared)return false;', 'ballots_.clear()')
cancel=native[native.index('void cancel()noexcept'):native.index('// Patched stock button')]
ordered(cancel,'remember_cancelled()', 'gate.cancel()', 'retry_cancelled()')
assert all(x not in retry+cancel for x in ('r.sleep_current(', 'current_role(', 'live_zone('))
ordered(req,'ballots_.reserve(zone_.size())','for(std::size_t n=0;n<leases.size();++n)','reserve_cancel(leases[n],candidate->scope)', 'sleep_request(leases,*requested)', 'if(ticket)for(auto& row:ballots_)row.ticket=*ticket')
assert 'if(!retry_cancelled())return 0;' in req
assert 'retry_cancelled();' in native[native.index('void tick()'):]
bridge=a('bridge.cpp');negative=bridge[bridge.index('bool cancel_native_sleep_vote('):bridge.index('companion::Authority companion_authority')]
ordered(negative,'lease.session()!=session','!lease.alive()||!endpoint||epoch!=session','finish_native_party_sleep(lease,ticket,false)','native_party_sleep_blocked(lease)')
assert 'observer_action_binding(' not in negative and 'native_guest_role_current(' not in negative
# Native plan inverse keeps the exact old role even when its lease mark
# died before the actual row retirement; never use current body/ACK.
regcancel=a('managed_sleep_registry.inc'); regcancel=regcancel[regcancel.index('bool sleep_cancel_prepared('):regcancel.index('std::optional<std::uint64_t> sleep_request(')]
ordered(regcancel,'!exact.role.alive()', 'role_life.mark().same(exact.role)', 'actual.epoch!=exact.epoch','actual.scene!=exact.scene','bootstrap::same(row->lease.offer(),lease.offer())','lease.alive()&&!row->lease.same_lifetime(lease)','cancel_sleep();return true;')
assert 'body_native_exact(' not in regcancel and 'sleep_current(' not in regcancel
assert 'vote.begin(9,at)' in r('tests/managed_sleep_state.cpp') and 'vote.finish(9,false)' in r('tests/managed_sleep_state.cpp')
ordered(native,'bool time_begin(double value)', 'input_phase(true)', 'executing(', 'gate.authorize(', 'int clock_prepare(', 'Phase::authorized', 'sleep_prepare(leases[n],hours_,before,true)', 'prepared_.push_back(std::move(*plan))', 'prepared_.size()==scopes_.size()', 'gate.prepare_clock(', 'return 1;', 'bool clock_applied(', 'gate.clock_matches(', 'sleep_commit(leases[n],prepared_[n],before,after)', 'settled_steps_.push_back(prepared_[n].step)', 'sleep_post_clock_current(leases[n],scopes_[n],settled_steps_[n])', 'gate.applied(', 'prepared_.clear();return true;', 'bool time_end(', 'sleep_post_clock_current(', 'gate.end_clock(', 'void stock_ui_finished()', 'completed_flags()', 'callback2_seen_=true', 'void tick()', 'sleep_wake_current(leases[n],scopes_[n],settled_steps_[n])', 'gate.ui_finished(', 'echo_idle()', 'sleep_finish(leases,ticket_)', 'gate.finish(')
# Original callback2 has already enabled the host UI. A subsequent host
# movement may leave the restrictor before the echo drain. Complete against
# every actual new solved native body/clock in the same world, not a bed pose.
wake=native[native.index('if(!callback2_seen_)return;'):native.index('Session& session()')]
ordered(wake,'completed_flags()', 'wake_owner_current()', 'for(std::size_t n=0;n<leases.size();++n)', 'sleep_wake_current(', 'gate.ui_finished(', 'echo_idle()', 'awake(r,leases)&&r.sleep_finish(leases,ticket_)')
assert 'current();' not in wake and 'live_zone(' not in wake
regwake=a('managed_sleep_registry.inc');regwake=regwake[regwake.index('bool sleep_wake_current('):regwake.index('bool sleep_cancel_prepared(')]
ordered(regwake,'visit_managed_zone_member(', 'solved.step>settled_step', 'sleep_scope(*slot).same(exact)', 'body_native_exact(step)', 'sleep_reborrow(', 'wound_clock_current(step)', 'managed_medkit_inventory(', 'sleep_reborrow(', 'actual->health==*hp')
assert 'solved.grounded' not in regwake and 'solved.moving' not in regwake and 'sleep_row(' not in regwake
assert 'zone_[n].same_scope((*actual)[n])' in native and 'package->base==row.lease.offer().base' in native and 'proof->data->party.members!=std::vector<std::uint64_t>{1}' in native
reg=a('managed_sleep_registry.inc')
ordered(reg,'visit_managed_zone_member(', 'solved.grounded', 'guest_motion::Box::standing', 'sleep_reborrow(', 'sleep_effect_clear(', 'sleep_party_current(', 'native_guest_party_members()', 'party->size()!=expected.size()', 'same_lifetime(member.lease)', 'observer_action::same(row->member,member.binding)', 'found!=1', 'sleep_prepare(', 'body_native_exact(step)', 'sleep_reborrow(', 'managed_medkit_inventory(', 'sleep_reborrow(', 'prepare_sleep(', 'sleep_reborrow(', 'cancel_sleep()', 'sleep_commit(', 'body_native_exact(step)', 'sleep_reborrow(', 'commit_sleep(', 'sleep_reborrow(', 'living_health(', 'set_health(', 'managed_medkit_inventory(', 'sleep_reborrow(', 'expected.health=*hp;expected.metabolism=actual->metabolism', '*actual==expected')
runtime=a('native_guest_host_runtime.hpp');runtime=runtime[runtime.index('bool with_sleep_party('):runtime.index('bool cancel_sleep_plan(')]
ordered(runtime,'peers_.size()!=expected.size()','row.participant.lease.same_lifetime(lease)','exact_live(', 'found!=1','owner_.frame(', 'registry.sleep_party_current(expected)&&inspect(registry,expected)&&registry.sleep_party_current(expected)', 'same_party()')
quorum=native[native.index('std::optional<Vote> vote_view()'):native.index('bool reserve_cancel(')]
ordered(quorum,'for(const auto& row:ballots_)','observe_native_sleep_vote(', 'Vote::declined||*v==Vote::cancelled','unknown','return pending?Vote::pending:Vote::consented')
rollback=a('party_rollback_runtime.inc');assert 'if(menu_session::wants_campaign()&&managed_sleep::busy())return true;' in rollback and 'managed_sleep::faulted()' in rollback
writer=rollback[rollback.index('static bool native_checkpoint_inputs_blocked('):rollback.index('bool native_custody_clear()')]
ordered(writer,'if(menu_session::wants_campaign()&&managed_sleep::busy())return true;', 'typed_stock_quest::native::transaction_active()',
        '!sleep_preflight&&native::is_host()&&native::shared_campaign()&&pending_inventory::managed_requested()', 'managed_sleep_story::flags()',
        '!flags||!flags->idle()', 'native_guest_host_runtime::checkpoint_clear()', 'bool native_write_blocked()', 'native_checkpoint_inputs_blocked(false)',
        'bool native_sleep_preflight_blocked()', 'native_checkpoint_inputs_blocked(true)')
assert 'native_sleep_preflight_blocked()' in req
assert rollback.count('managed_sleep::reset_stock_world()')==1
ordered(rollback[rollback.index('void managed_emission_native_history_loaded()'):],'managed_scripted_emission::native_load_completed();','managed_clock_change::reset_stock_world();','managed_sleep::reset_stock_world();')
# Pending sleep must NOT tear down the actual managed owner through the
# generic resident/action barrier. Separate save/travel and native action gates.
assert 'managed_sleep::busy()' not in rollback[rollback.index('bool blocks_travel()'):rollback.index('bool loot_snapshot_only()')]
assert '!managed_sleep::busy()' in a('managed_medkit_registry.inc')
assert 'managed_sleep_native::tick();' in a('runtime_impl.hpp')
assert 'managed_sleep_state COMMAND oxrmp_managed_sleep_state' in r('CMakeLists.txt')
# Host status is the original stock button, not an extra dialog or a
# capability. Confirm that the actual Lua class inherits GetText/SetText
# and GetFont, and the actual registered CGameFont supports that API.
ui=(engine/'src/xrUICore/ui_export_script.cpp').read_text(encoding='utf-8-sig')
ordered(ui,'class_<CUIStatic, CUIWindow>', '.def("SetText",   &CUIStatic::SetText)', '.def("GetText", &CUIStatic::GetText)',
        '.def("GetFont", &CUIStatic::GetFont)', 'class_<CUIButton, CUIStatic>', 'class_<CUI3tButton, CUIButton>')
assert 'class_<CGameFont>("CGameFont")' in (engine/'src/xrGame/ui_export_script.cpp').read_text(encoding='utf-8-sig')
assert 'virtual bool IsMultibyte() const override' in (engine/'src/xrEngine/GameFont.h').read_text(encoding='utf-8-sig')
sys.path.insert(0,str(root/'tools'))
from patch_managed_sleep_ui import edits
script=next(iter(edits(engine).values())).decode().replace('\r\n','\n')
widget=script[script.index('function sleep_dialog:OXRMP_UpdateSleepStatus()'):script.index('function sleep_dialog:OnTrackButton()')]
ordered(widget,'level.oxrmp_sleep_status(self.time_track:GetIValue(), self.btn_sleep:GetFont())', 'self.btn_sleep:GetText()',
        'self.btn_sleep:SetText(status)', 'self.btn_sleep:SetText(self.oxrmp_original_sleep_text)', 'function sleep_dialog:Update()', 'self:OXRMP_UpdateSleepStatus()')
assert 'oxrmp_sleep_request(' not in widget and 'change_game_time(' not in widget
view=native[native.index('HostView status(double value)const'):native.index('void cancel()noexcept')]
ordered(view,'HostView::solo','gate.phase()==Phase::proposal','gate.expired(now_ms())','vote_view()', 'Vote::pending:return HostView::waiting',
        'Vote::consented:return HostView::confirm','Vote::declined:return HostView::declined','Vote::cancelled:return HostView::cancelled')
assert 'sleep_begin(' not in view and 'sleep_request(' not in view and 'gate.begin(' not in view
observe=bridge[bridge.index('std::optional<native_party_sleep::Vote> observe_native_sleep_vote('):bridge.index('companion::Authority companion_authority')]
assert 'endpoint->native_party_sleep_vote(lease,ticket)' in observe and 'begin_native_party_sleep(' not in observe and 'finish_native_party_sleep(' not in observe
assert 'def("oxrmp_sleep_status"' in clock
impl=a('runtime_impl.hpp');caption=impl[impl.index('const char* sleep_status('):impl.index('int sleep_request(')]
ordered(caption,'managed_sleep_native::status(hours)','if(view==V::solo)return ""','V::waiting','V::confirm','V::declined','V::expired','actual_font&&actual_font->IsMultibyte()', 'converted.c_str()')
print('MANAGED_NATIVE_SHARED_SLEEP_SOURCE_OK actual original sleep path, explicit two-click+unanimous group vote, one exact native clock and per-owner condition settlement, verified UI cleanup + echo, prior checkpoint retained on uncertain mutation')
