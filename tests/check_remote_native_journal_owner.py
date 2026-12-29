#!/usr/bin/env python3
"""Remote native journal UI is complete host-only readback, not player quest input."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
s=(r/'adapters/openxray16/remote_checkpoint_scene_owner.inc').read_text()
def ordered(text,*phrases):
    n=0
    for phrase in phrases:n=text.index(phrase,n)+len(phrase)
assert 'OXRMP_CHECKPOINT_NATIVE_JOURNAL_PRESENT' in s and 'observer_journal_display::View journal_' in s
focus=s[s.index('void journal_focus('):s.index('bool remote_movement_frame(')]
ordered(focus,'input_.focus(false)','input_.focus(input_active_&&motion_accepted_&&!shown&&!closing_)','dialogue_.blur()','inventory_actions_.focus(false)','journal_.clear()','persistent_.motion_receipt()','if(!was&&dialogue_.active())return true','journal_.key(key)','journal_focus(journal_.visible())')
frame=s[s.index('bool remote_movement_frame('):s.index('void keyboard(')]
ordered(frame,'persistent_.remote_acknowledged(exact->grant,exact->body)','request_checkpoint_native_journal(*own)','journal_.update(source_.socket->checkpoint_native_journal_view(*own))','dialogue_.update','journal_.visible()&&dialogue_.active()','journal_.key(SDL_SCANCODE_J)','if(!journal_.visible())','dialogue_.take()','submit_checkpoint_native_dialogue')
assert '&&!journal_.visible()' in frame and 'persistent_.stationary_managed_wish(now)' in frame
assert 'clear_journal(); // exact installed authority absent' in s
render=s[s.index('void OnRender()override'):s.index('void IR_OnKeyboardPress(')]
assert 'if(journal_.visible()){journal_.draw();UI().RenderFont();return;}' in render
assert 'journal_.draw(journal_top,1u)' in render
key=s[s.index('void IR_OnKeyboardPress('):s.index('void IR_OnDeactivate(')]
ordered(key,'if(journal_press(key))return;','if(key==SDL_SCANCODE_ESCAPE)','dialogue_.key(9,true','keyboard(key,true)','IR_OnKeyboardRelease','keyboard(key,false)','IR_OnActivate','input_.focus(movement_allowed())')
assert 'journal_.clear()' in s[s.index('void clear()noexcept'):]
for forbidden in ['GameTaskManager','TransferInfo','SetTaskState','lua_pcall']:
    assert forbidden not in focus and forbidden not in frame,forbidden
print('REMOTE_NATIVE_JOURNAL_OWNER_SOURCE_OK complete fresh host journal via exact native OR owner, J page neutral movement/blocked other input and modal dialogue precedence, gap/teardown withdrawal')
