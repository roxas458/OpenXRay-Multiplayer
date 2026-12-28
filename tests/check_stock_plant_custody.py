"""Pinned native path for the one original host-owned Jupiter plant PDA."""
import sys
from pathlib import Path
repo=Path(__file__).resolve().parents[1]
src=Path(sys.argv[1])/'src'/'xrGame'
adapter=repo/'adapters'/'openxray16'
def ordered(s,*tokens):
    i=0
    for token in tokens: i=s.index(token,i)+len(token)
def read(p): return p.read_text(encoding='utf-8-sig')
native=read(adapter/'stock_plant_custody_native.inc')
engine=read(src/'script_game_object_inventory_owner.cpp').split('void CScriptGameObject::TransferItem(',1)[1]
ordered(engine,'GE_TRADE_SELL','u_EventSend','GE_TRADE_BUY','u_EventSend')
ordered(read(src/'Actor_Events.cpp'),'case GE_TRADE_SELL','inventory().DropItem(GO, just_before_destroy, dont_create_shell)')
ordered(read(src/'ai/stalker/ai_stalker_events.cpp'),'case GE_TRADE_BUY','inventory().CanTakeItem','H_SetParent(this)','inventory().Take(_O, true, false)','on_after_take(_O)')
for k in ('CPda','CSE_ALifeItemPDA','S_PDA   ','jup_b206_plant','jup_b6_scientist_biochemist','se_pda','generic_physics_binder','OXRMP_EmptyItemDropCallback','eOnItemTake','npc_inventory.CanTakeItem','GetItemFromInventory','GetOriginalOwnerID','registered.objects()','m_pInventory','ID_Parent','receipt->bought','receipt->sold'):
    assert k in native,k
assert native.count('->TransferItem(')==1
ordered(native[native.index('bool begin('):],'source_ready','active()=t.state','issued=true','->TransferItem(')
ordered(native[native.index('Result observe('):],'receipt->sold','receipt->bought','destination_ready','receipt->delivered=true')
for token in ('spawn_item(', 'OnReceiveInfo(', 'GiveInfoPortion(', 'personal::Kind::', 'DestroyObject(', 'H_SetParent('):
    assert token not in native,token
patch=read(repo/'tools'/'patch_ground_loot.py')
assert 'GE_TRADE_SELL' in patch and 'stock_plant_custody::sold' in patch
patch=read(repo/'tools'/'patch_native_guest_runtime.py')
assert 'GE_TRADE_BUY' in patch and 'stock_plant_custody::bought' in patch
gl=read(adapter/'ground_loot_native.inc')
for token in ('stock_plant_custody_native.inc','stock_plant_custody::checkpoint_blocked','stock_plant_custody::destroying'):
    assert token in gl
print('STOCK_PLANT_CUSTODY_SOURCE_OK pinned GE_TRADE_SELL/BUY, exact original PDA and owner readback')
