#!/usr/bin/env python3
"""Read-only pinned exact local stock info removal and queue/one-shot delta fences."""
from pathlib import Path
import sys
r=Path(__file__).resolve().parents[1]
e=Path(sys.argv[1])
def read(p):return (r/p).read_text()
def ordered(text,*need):
    offset=0
    for item in need:offset=text.index(item,offset)+len(item)

inventory=(e/'src/xrGame/inventory_owner_info.cpp').read_text()
remove=inventory[inventory.index('void CInventoryOwner::OnDisableInfo('):inventory.index('bool CInventoryOwner::HasInfo(')]
ordered(remove,'CFindByIDPred(info_id)','known_info.erase(it)','void CInventoryOwner::TransferInfo','GE_INFO_TRANSFER','u_EventSend(P)','OnDisableInfo(info_id)')
actor=(e/'src/xrGame/actor_communication.cpp').read_text()
disable=actor[actor.index('void CActor::OnDisableInfo('):actor.index('void CActor::ReceivePhrase(')]
ordered(disable,'wasPresent = HasInfo(info_id)','CInventoryOwner::OnDisableInfo(info_id)','eInventoryInfoRemoved','NeedUpdateQuestions')
phrase=(e/'src/xrGame/PhraseScript.cpp').read_text()
transfer=phrase[phrase.index('void CDialogScriptHelper::TransferInfo('):phrase.index('pcstr CDialogScriptHelper::GetScriptText(')]
assert 'Actor()->TransferInfo(info_id, false)' in transfer and 'm_DisableInfo' in transfer
script=(e/'src/xrGame/script_game_object_inventory_owner.cpp').read_text()
assert 'pInventoryOwner->TransferInfo(info_id, false)' in script[script.index('bool CScriptGameObject::DisableInfoPortion('):]
# Pinned local GE_INFO_TRANSFER has no additional stock server-specific
# handler; server case is broadcast, owner event is the same stock removal.
server=(e/'src/xrGame/xrServer_process_event.cpp').read_text()
ordered(server,'case GE_INFO_TRANSFER:','SendBroadcast(BroadcastCID, P, MODE)')
assert 'else\n            OnDisableInfo(info_id);' in inventory
assert 'case GE_INFO_TRANSFER:' in inventory
all_handlers={p.name for p in (e/'src').rglob('*.cpp') if 'GE_INFO_TRANSFER' in p.read_text(errors='ignore')}
assert all_handlers=={'xrServer_process_event.cpp','inventory_owner_info.cpp','UIActorMenuDeadBodySearch.cpp','InfoDocument.cpp'}
level=(e/'src/xrGame/Level_network.cpp').read_text()
assert 'if (psNET_direct_connect)' in level and 'Server->OnMessage(P, _clid);' in level
sends=(e/'src/xrGame/xrServer.cpp').read_text()
assert 'Level().OnMessage(data, size);' in sends and '!tmp_client->net_Accepted' in sends
for name,lock,unlock in (('NET_Client.cpp','Lock()','Unlock()'),('empty/NET_Client.cpp','LockQ()','UnlockQ()')):
    receive=(e/'src/xrNetServer'/name).read_text()
    ordered(receive[receive.index('void IPureClient::OnMessage('):],'net_Queue.'+lock,'net_Queue.Create()','P->construct(data, size)','net_Queue.'+unlock)
patch=read('tools/patch_typed_stock_metadata.py')
assert 'OXRMP_ReadyEmpty()' in patch and 'ready.empty()' in patch and 'OXRMP_StockReceiveIdle()' in patch
assert 'OXRMP_DisableInfos() const noexcept { return m_DisableInfo; }' in patch
metadata=read('adapters/openxray16/typed_stock_metadata.hpp')
assert 'disable=sequence(xml,n,"disable_info")' in metadata and 'disable->size()>1' in metadata
assert 'd=strings(helper.OXRMP_DisableInfos())' in metadata and 'n.info,n.action,n.disable,n.more_info,n.more_actions)' in metadata
assert 'known.emplace_back(row.info_id.c_str(),row.receive_time)' in metadata
graph=read('adapters/openxray16/stock_dialogue_graph.hpp')
assert '!n.disable.empty()&&(!tq::id(n.disable)||n.disable==n.info||' in graph
assert '(!n.action.empty()&&(n.action!="dialogs.break_dialog"||!n.next.empty()))' in graph
assert 'n->disable.empty()||d.give_info!=n->disable' in graph
assert 'info_effect(*reply)' in graph and 'info_effect(*terminal)' in graph
shape=read('adapters/openxray16/stock_script_shape_lua.hpp')
assert 'InfoGive{id,returned,true}' in shape and 'a:disable_info_portion' in shape
native=read('adapters/openxray16/typed_stock_native.inc')
queue=native[native.index('bool stock_story_queue_idle('):native.index('template<class Indexed>')]
for s in ('psNET_direct_connect','Level().game_events->queue.empty()','host.GetServerClient()','host.ID_to_client(local->ID)==local',
          'story->owner!=local','host.ForEachClientDo(inspect)','client->flags.bConnected','net_Accepted','recipients==1','OXRMP_StockReceiveIdle()'):
    # Guard uses != for return-false comparisons.
    assert s.replace('host.ID_to_client(local->ID)==local','host.ID_to_client(local->ID)!=local') in queue,s
assert 'OXRMP_NoBoundCallback(GameObject::eInventoryInfoRemoved)' in queue
assert 'if(disable)return {}; // never change a currently active task predicate' in native
execute=native[native.index('Status execute('):native.index('bool journal_unchanged(')]
ordered(execute,'expected_removed_info=metadata::remove_info_row','gate().prepare_progress','EffectWindow effect',
        'if(!removal_callbacks_clear(*story)||!stock_story_queue_idle(*story))','story->OnDisableInfo(d.give_info.c_str())',
        'canonical_info_rows(*story)==expected_removed_info','gate().confirm_progress','gate().finish')
assert 'TransferInfo(d.give_info.c_str(),false)' not in execute
model=read('adapters/openxray16/typed_stock_quest.hpp')
assert 'd.kind==Kind::story_disable' in model and 'after.size()+1!=before.size()' in model
assert 'std::includes(before.begin(),before.end(),after.begin(),after.end())' in model
assert 'd.info_action->disable!=disable' in model
fixture=read('tests/typed_stock_quest.cpp')
assert 'removal_receipt' in fixture and 'regrant_receipt' in fixture
print('STOCK_STORY_DISABLE_SOURCE_OK original XML/direct prototype, direct-local stock removal with no stale self-echo, exact record delta, no other root/custody change')
