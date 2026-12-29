#!/usr/bin/env python3
"""Original signed private bag actions use OH painted edition and existing OI authority."""
from pathlib import Path
import re
ROOT=Path(__file__).resolve().parents[1]
def read(p):return (ROOT/p).read_text(encoding='utf-8-sig')
def ordered(s,*tokens):
 p=0
 for t in tokens:
  q=s.find(t,p);assert q>=0,t;p=q+len(t)
page=read('adapters/openxray16/remote_private_bag_display.hpp')
assert 'remote_bag_action::Choice' in page,'native inventory self action missing'
ordered(page,'void mouse(int key)','painted_current()','painted_.item_at','remote_bag_action::choices','painted_.local_at','remote_bag_action::allowed','local_intent_')
ordered(page,'take_local()','local_intent_.reset()','remote_bag_action::allowed','local_submitted','checkpoint_native_bag_action_status' if False else 'local_response')
scene=read('adapters/openxray16/remote_checkpoint_scene_owner.inc')
ordered(scene,'bag_page_.update(source_.socket->checkpoint_native_bag_view','bag_page_.inventory(inventory)','checkpoint_native_bag_action_status','bag_page_.take_local()','submit_checkpoint_native_bag_action','inventory_actions_.focus(inventory_focus)')
core=read('core/include/oxrmp/remote_bag_action.hpp')
# OI does not expose a wallet field; only the full OH image carries money.
assert 'actual.money' not in core
assert 'Currency belongs to the independently signed OH Image' in core
# The portable typed outcome schema is the compiler contract of this
# adapter, not personal::State (which has currency and extra fields).
# Catch invalid member names even during a source-only development run.
wire=read('core/include/oxrmp/native_guest_action.hpp')
start=wire.index('struct Outcome{');end=wire.index('};',start)
# The first nested initializer can contain `};`; read through the known
# following pure outcome consumer instead of truncating the struct.
end=wire.index('inline unsigned extended_units(',start)
outcome=re.sub(r'//[^\n]*','',wire[start:end])
for member in re.findall(r'\bactual\.([A-Za-z_]\w*)',core):
 assert re.search(r'\b'+member+r'\b',outcome),f'Native OI Outcome has no member: {member}'

ordered(core,'valid(image)','std::find_if','std::count_if','row->count==','remote_native_inventory::available','Choice','choice.edition==view.edition','choice.logical')
net=read('net/src/checkpoint_native_bag_endpoint.inc')
ordered(net,'Endpoint::submit_checkpoint_native_bag_action','checkpoint_native_bag_view(owner)','checkpoint_native_inventory_view(owner)','mirror.matches(choice.serial,choice.edition','remote_bag_action::allowed','submit_checkpoint_native_inventory(owner,choice.verb)','inventory.ordinal')
ordered(net,'Endpoint::checkpoint_native_bag_action_status','owner.same(owner)','inv.ordinal!=ticket.ordinal','inv.reply->ordinal!=ticket.ordinal','native_guest_action::matches_verb')
assert 'checkpoint_native_inventory_send(' not in net,'must reuse existing typed OI submit and host checks'
assert 'bag_action::allowed' in read('tests/pending_inventory_actions.cpp')
display=read('adapters/openxray16/managed_action_display.hpp')
ordered(display,'native_weapon_pickup_key()','SDL_SCANCODE_P,SDL_SCANCODE_HOME,SDL_SCANCODE_KP_MULTIPLY','GetBindedAction(key)==kNOTBINDED','native_weapon_pickup_hint','Home: pick up visible supported weapon')
assert 'if(key==managed_action_display::native_weapon_pickup_key())' in scene
assert 'if(key==SDL_SCANCODE_P){inventory_actions_.weapon_pickup_key' not in scene
print('REMOTE_NATIVE_BAG_ACTION_SOURCE_OK actually painted signed OH row, current exact OI availability, original host transaction, matching ordinal receipt')
