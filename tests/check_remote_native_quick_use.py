#!/usr/bin/env python3
"""Original bound quick-use slots route existing authenticated native actions, not fake consumption."""
from pathlib import Path
import sys,zipfile,re
ROOT=Path(__file__).resolve().parents[1]
def read(p):return (ROOT/p).read_text(encoding='utf-8-sig')
def ordered(s,*tokens):
 p=0
 for token in tokens:
  q=s.find(token,p);assert q>=0,token;p=q+len(token)
panel=read('adapters/openxray16/managed_action_panel.hpp')
assert 'quick_press(' in panel,'stock quick-use physical edge path missing'
ordered(panel,'quick_held_','release_quick(int key)','quick_press(int key','if(!down)','release_quick','std::find(quick_held_','native_quick_use::supported','allowed(verb)','queued_=verb')
scene=read('adapters/openxray16/remote_checkpoint_scene_owner.inc')
ordered(scene,'GetBindedAction(key)','kQUICK_USE_1','kQUICK_USE_4','if(!movement_allowed())inventory_actions_.update({},false)','ACTOR_DEFS::g_quick_use_slots','native_quick_use::section','inventory_actions_.quick_press')
ordered(scene,'void IR_OnKeyboardRelease','inventory_actions_.release_quick(key)','inventory_actions_.box_visible()')
ordered(scene,'const bool inventory_focus=input_active_','&&!dialogue_.active()','&&!watch_.joined()','inventory_actions_.focus(inventory_focus)')
stock=(Path(sys.argv[1])/'src/xrGame/ActorInput.cpp').read_text(encoding='utf-8-sig')
ordered(stock,'case kQUICK_USE_1:','case kQUICK_USE_4:','g_quick_use_slots[cmd - kQUICK_USE_1]','inventory().GetAny(item_name.c_str())','inventory().Eat(itm)')
helper=read('core/include/oxrmp/native_quick_use.hpp')
for want in ('"medkit"','"bandage"','"antirad"','"bread"','"kolbasa"','"conserva"','std::nullopt'):
 assert want in helper,want
for forbidden in ['F_entity_Create(','ClientEat(','inventory().Eat(','GetAny(']:assert forbidden not in helper
wire=read('core/include/oxrmp/native_guest_action.hpp');definition=wire[wire.index('enum class Verb:'):wire.index('};',wire.index('enum class Verb:'))]
for verb in re.findall(r'\bVerb::(\w+)',helper):assert re.search(r'\b'+verb+r'\b',definition),f'Unknown OI verb: {verb}'

assert 'native_quick_use::section' in read('tests/pending_inventory_actions.cpp')
if len(sys.argv)>2:
 with zipfile.ZipFile(sys.argv[2]) as z:
  s=z.read('configs/default_controls.ltx').decode('cp1251');assert all(f'slot_{i} {name}' in s for i,name in enumerate(('medkit','bandage','antirad','conserva')))
print('REMOTE_NATIVE_QUICK_USE_SOURCE_OK original local stock quick slot names and bindings, edge only, exact existing OI action')
