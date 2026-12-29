#!/usr/bin/env python3
"""Source regression: short real jump tap survives next input sampling only."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
read=lambda p:(r/p).read_text()
s=read('adapters/openxray16/managed_view_input.hpp')
def ordered(text,*needles):
    at=0
    for needle in needles:
        found=text.find(needle,at);assert found>=0,needle
        at=found+len(needle)
ordered(s,'tap_window=std::chrono::milliseconds(75)','pending_jump_',
        'void clear()','pending_jump_.reset()','void focus','void suspend','pending_jump_.reset()',
        'bool activate','if(!focused_){suspend(true);','void key(Key key,bool down,Clock::time_point now=Clock::now())',
        'if(!down)','if(key==jump&&!armed_)','if(focused_&&armed_&&!(key==jump&&jump_blocked_))',
        'if(key==jump&&!keys_[jump])pending_jump_=now;','keys_[key]=true;',
        'sample(Clock::time_point now=Clock::now())noexcept','const auto tap=pending_jump_;pending_jump_.reset()',
        'if(!armed_||!focused_||!last_)return {};','now>=*tap&&now-*tap<tap_window','keys_[jump]||quick_jump')
remote=read('adapters/openxray16/remote_checkpoint_scene_owner.inc')
local=read('adapters/openxray16/static_surface_native.inc')
ordered(remote,'if(now>=next_input_)','next_input_=now+remote_native_motion::wish_period',
        'const auto intent=movement_allowed()?input_.sample():std::nullopt;','submit_checkpoint_native_motion(*own,intent.value_or(neutral))')
ordered(local,'const auto intended=managed_input_.sample();','persistent_.send_motion(source_,grant_,intended.value_or')
fixture=read('tests/managed_view_input.cpp')
ordered(fixture,'ManagedViewInput tap','tap.key(ManagedViewInput::jump,true,at)','tap.key(ManagedViewInput::jump,false,',
        'tap.sample(at+milliseconds(30))->jump','!tap.sample(at+milliseconds(40))->jump',
        '!tap.sample(at+milliseconds(200))->jump','tap.suspend()','!tap.sample','tap.focus(false)','!tap.sample')
print('MANAGED_QUICK_JUMP_SOURCE_OK single focused native tap survives one actual send attempt, no stale/focus-gap replay')
