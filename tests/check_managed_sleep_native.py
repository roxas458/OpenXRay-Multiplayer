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
ordered(req,'!menu_session::wants_campaign()&&!native::shared_campaign()','input_phase(false)','echo_idle()', 'native_write_blocked()', 'sleep_prepare(', 'sleep_request(', 'gate.propose(', 'return 0;', 'current_role(', 'sleep_vote(', 'Vote::consented', 'sleep_prepare(', 'sleep_begin(', 'gate.begin(', 'return ok&&accepted?2:0;')
ordered(native,'bool time_begin(double value)', 'input_phase(true)', 'executing(', 'gate.authorize(', 'int clock_prepare(', 'Phase::authorized', 'sleep_prepare(lease,hours_,before,true)', 'prepared_=std::move(plan)', 'gate.prepare_clock(', 'return 1;', 'bool clock_applied(', 'gate.clock_matches(', 'sleep_commit(', 'gate.applied(', 'settled_step_=prepared_->step;prepared_.reset();return true;', 'bool time_end(', 'sleep_post_clock_current(', 'gate.end_clock(', 'void stock_ui_finished()', 'completed_flags()', 'callback2_seen_=true', 'void tick()', 'gate.ui_finished(', 'echo_idle()', 'sleep_finish(lease,ticket_,true)', 'gate.finish(')
assert 'zone_->same_scope(*actual)' in native and 'package->base==zone->lease.offer().base' in native and 'proof->data->party.members!=std::vector<std::uint64_t>{1}' in native
reg=a('managed_sleep_registry.inc')
ordered(reg,'visit_single_managed_party(', 'solved.grounded', 'guest_motion::Box::standing', 'sleep_reborrow(', 'sleep_effect_clear(', 'sleep_prepare(', 'body_native_exact(step)', 'sleep_reborrow(', 'managed_medkit_inventory(', 'sleep_reborrow(', 'prepare_sleep(', 'sleep_reborrow(', 'cancel_sleep()', 'sleep_commit(', 'body_native_exact(step)', 'sleep_reborrow(', 'commit_sleep(', 'sleep_reborrow(', 'living_health(', 'set_health(', 'managed_medkit_inventory(', 'sleep_reborrow(', 'expected.health=*hp;expected.metabolism=actual->metabolism', '*actual==expected')
rollback=a('party_rollback_runtime.inc');assert 'if(menu_session::wants_campaign()&&managed_sleep::busy())return true;' in rollback and 'managed_sleep::faulted()' in rollback
assert rollback.count('managed_sleep::reset_stock_world()')==1
ordered(rollback[rollback.index('void managed_emission_native_history_loaded()'):],'managed_scripted_emission::native_load_completed();','managed_clock_change::reset_stock_world();','managed_sleep::reset_stock_world();')
# Pending sleep must NOT tear down the actual managed owner through the
# generic resident/action barrier. Separate save/travel and native action gates.
assert 'managed_sleep::busy()' not in rollback[rollback.index('bool blocks_travel()'):rollback.index('bool loot_snapshot_only()')]
assert '!managed_sleep::busy()' in a('managed_medkit_registry.inc')
assert 'managed_sleep_native::tick();' in a('runtime_impl.hpp')
assert 'managed_sleep_state COMMAND oxrmp_managed_sleep_state' in r('CMakeLists.txt')
print('MANAGED_NATIVE_SHARED_SLEEP_SOURCE_OK actual original sleep path, explicit two-click+vote gate, one exact native clock/condition settlement, verified UI cleanup + echo, prior checkpoint retained on uncertain mutation')
