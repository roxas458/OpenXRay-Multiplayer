"""Source oracle for real stock NPC custody, not retail gameplay proof."""
import argparse
from pathlib import Path
root=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser();p.add_argument('--engine',type=Path,required=True);args=p.parse_args()
stock=args.engine/'src'/'xrGame'
def source(name): return (root/'adapters'/'openxray16'/name).read_text()
def ordered(text,*needles):
    pos=0
    for needle in needles: pos=text.index(needle,pos)+len(needle)
stalker=(stock/'ai/stalker/ai_stalker_events.cpp').read_text(encoding='utf-8-sig')
ordered(stalker,'case GE_TRADE_BUY:', 'case GE_OWNERSHIP_TAKE:', 'inventory().CanTakeItem','O->H_SetParent(this)','inventory().Take(_O, true, false)','on_after_take(_O)','GE_OWNERSHIP_REJECT')
ordered(stalker[stalker.index('void CAI_Stalker::generate_take_event('):], 'GE_OWNERSHIP_TAKE, ID()', 'packet.w_u16(object->ID())','u_EventSend(packet)')
server=(stock/'xrServer_process_event_ownership.cpp').read_text(encoding='utf-8-sig')
ordered(server,'if (0xffff != e_entity->ID_Parent)','game->OnTouch(id_parent, id_entity, bForced)','e_entity->ID_Parent = id_parent','e_parent->children.push_back(id_entity)','SendBroadcast')
attach=(stock/'game_sv_single.cpp').read_text(encoding='utf-8-sig')
ordered(attach[attach.index('BOOL game_sv_Single::OnTouch('):],'graph().level().object','alife().objects().object(e_who->ID','objects().object(e_what->ID','alife().graph().attach')
graph=(stock/'alife_graph_registry.cpp').read_text(encoding='utf-8-sig')
ordered(graph[graph.index('void CALifeGraphRegistry::attach('):],'level().remove(smart_cast<CSE_ALifeDynamicObject*>(item))','dynamic_object->attach(item, alife_query, add_children)')
# The actual native client gate is inserted before stock parent/inventory
# mutation. Invalid identities never execute the stock take callback path.
patch=(root/'tools'/'patch_native_guest_runtime.py').read_text()
ordered(patch,'stalker="ai/stalker/ai_stalker_events.cpp"','npc_handoff_client_take(*this, id, _O, type)','handoff == HandoffDecision::fault) break','handoff != HandoffDecision::reject && inventory().CanTakeItem','npc_handoff_skip_unlinked_reject(*this, id, O, type)')
inventory=(stock/'Inventory.cpp').read_text(encoding='utf-8-sig')
ordered(inventory[inventory.index('bool CInventory::DropItem('):],'VERIFY(pIItem->m_pInventory)','VERIFY(pIItem->m_pInventory == this)')
assert 'void CInventoryOwner::OnEvent' in (stock/'inventory_owner_info.cpp').read_text(encoding='utf-8-sig')
ground=source('ground_loot_native.inc')
client=ground[ground.index('struct HandoffEventRows'):ground.index('std::optional<handoff_npc::Receiver> npc_receiver(CGameObject& npc')]
ordered(client,'actual_handoff_event(', 'obj->H_Parent()', 'item->m_pInventory', 'sim.objects().object(t.id,true)', 'e->ID_Parent!=r->ID',
        'npc_handoff_client_take(', 'journal.pending_client', 'D::ordinary', 'actual_handoff_event(*ticket,npc,item,true)', 'journal.client_take(*ticket,item,false,false',
        'eOnItemTake','eItemToRuck','eItemToSlot','eItemToBelt','CanTakeItem','journal.client_take(*ticket,item,true,safe',
        'npc_handoff_skip_unlinked_reject(', 'journal.expected_reject','actual_handoff_event(*ticket,npc,item,false)','journal.detached_reject','gone(id)')
assert 'client_admitted_' in source('managed_world_drop.hpp') and 'reject_expected_' in source('managed_world_drop.hpp')
code=ground[ground.index('npc_receiver(CGameObject& npc'):ground.index('void retire_pending_promotion(')]
ordered(code,'psNET_direct_connect','npc.story_id()==INVALID_STORY_ID','eOnItemTake','eItemToRuck','eItemToSlot','eItemToBelt','require_capacity','host_world_row','graph().level().object(npc.ID(),true)',
        'Status poll_npc_handoff(', 'matches(ticket,key)','confirm_promoted','inv.CanTakeItem(item)','journal.taking','wd::journal().visible','target->generate_take_event(obj)',
        'return S::pending;','journal.exact_object','e->ID_Parent!=receiver->id','graph().level().object(key.id,true)','r->children.begin()',
        'item->m_pInventory','carried!=1','item->CurrPlace()!=eItemPlaceRuck','std::count(inv.m_all','std::count(inv.m_ruck','journal.delivered','return S::applied')
for forbidden in ('u_EventGen(', 'Process_event_ownership(', 'CScriptGameObject::TransferItem(', 'net_Spawn(', 'DestroyObject('): assert forbidden not in code
provider=source('managed_ruck_registry.inc')
ordered(provider,'bind_managed_npc_handoff(owner','npc_handoff_active()','debit::same(plan,*fresh)','if(count!=1)','npc_receiver(npc','bag.drop_first','key.kind!=plan.kind','key.entity!=unit.entity','key.id!=unit.native','key.birth.same(unit.birth)','key.bag.same(plan.owner)','nh::journal().begin','poll_npc_handoff(ticket,key','server_.entities','owners==1&&complete_supply_scene')
runtime=source('pending_inventory_native.inc')
ordered(runtime,'world_busy()noexcept{return wd::journal().blocked()||wp::journal().blocked()||nh::journal().blocked()','NpcHandoffOutcome begin_npc(','npc_handoff_active()','plan_debit(exact,plan.before','npc_handoff_.emplace','NpcHandoffOutcome poll_npc(','npc_handoff_active()','poll(exact,npc,ticket,key)','Status::applied,receipt','bool finish_npc(','if(!committed)','poll_npc(exact,npc,rewarded_wallet)','nh::journal().committed','npc_handoff_.reset()')
wait=runtime[runtime.index('NpcHandoffOutcome poll_npc('):runtime.index('bool finish_npc(')]
ordered(wait,'const auto retained','npc_available(exact)','nh::journal().phase','if(!retained())return npc_fault()','current=view(exact)','if(!retained())return npc_fault()','if(!current)return {wd::Status::pending}','current->items!=after.items','poll(exact,npc,ticket,key)','if(!retained())return npc_fault()','status!=wd::Status::applied','rechecked=view(exact)','if(!retained())return npc_fault()','if(!rechecked)return {wd::Status::pending}','rechecked->items!=current->items','Status::applied,receipt')
assert 'void abort_npc()noexcept' in runtime and 'handoff_npc::journal().changing(g_pGameLevel,obj.ID(),&obj,target)' in ground
assert 'handoff_npc::journal().destroying(g_pGameLevel,obj.ID())' in ground
assert 'npc_handoff::journal().removing(registry,local_id)' in source('registry_origin_runtime.inc')
assert 'managed_world_drop_blocked()' in source('party_rollback_runtime.inc')
assert 'world_drop::promotion_supported(key.kind)' in provider and 'drop_first(state,kind' in provider
assert 'std::strcmp(section,"bandage")==0?personal::Kind::bandage' in source('managed_world_drop_registry.inc')
print('MANAGED_NPC_HANDOFF_SOURCE_OK same CSE native stock take/verified NPC ruck and ALife parent/child, deferred canonical fence')
