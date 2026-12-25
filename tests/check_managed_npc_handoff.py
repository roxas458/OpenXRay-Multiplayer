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
ground=source('ground_loot_native.inc')
code=ground[ground.index('npc_receiver(CGameObject& npc'):ground.index('void retire_pending_promotion(')]
ordered(code,'psNET_direct_connect','npc.story_id()==INVALID_STORY_ID','eOnItemTake','eItemToRuck','eItemToSlot','eItemToBelt','require_capacity','host_world_row','graph().level().object(npc.ID(),true)',
        'Status poll_npc_handoff(', 'matches(ticket,key)','confirm_promoted','inv.CanTakeItem(item)','journal.taking','wd::journal().visible','target->generate_take_event(obj)',
        'return S::pending;','journal.exact_object','e->ID_Parent!=receiver->id','graph().level().object(key.id,true)','r->children.begin()',
        'item->m_pInventory','carried!=1','item->CurrPlace()!=eItemPlaceRuck','std::count(inv.m_all','std::count(inv.m_ruck','journal.delivered','return S::applied')
for forbidden in ('u_EventGen(', 'Process_event_ownership(', 'CScriptGameObject::TransferItem(', 'net_Spawn(', 'DestroyObject('): assert forbidden not in code
provider=source('managed_ruck_registry.inc')
ordered(provider,'bind_managed_npc_handoff(owner','npc_handoff_active()','debit::same(plan,*fresh)','if(count!=1)','npc_receiver(npc','bag.drop_first','key.kind!=plan.kind','key.entity!=unit.entity','key.id!=unit.native','key.birth.same(unit.birth)','key.bag.same(plan.owner)','nh::journal().begin','poll_npc_handoff(ticket,key','server_.entities','owners==1&&complete_supply_scene')
runtime=source('pending_inventory_native.inc')
ordered(runtime,'world_busy()noexcept{return wd::journal().blocked()||wp::journal().blocked()||nh::journal().blocked()','NpcHandoffOutcome begin_npc(','npc_handoff_active()','plan_debit(exact,plan.before','npc_handoff_.emplace','NpcHandoffOutcome poll_npc(','npc_handoff_active()','poll(exact,npc,ticket,key)','Status::applied,receipt','bool finish_npc(','if(!committed)','poll_npc(exact,npc)','nh::journal().committed','npc_handoff_.reset()')
assert 'void abort_npc()noexcept' in runtime and 'handoff_npc::journal().changing(g_pGameLevel,obj.ID(),&obj,target)' in ground
assert 'handoff_npc::journal().destroying(g_pGameLevel,obj.ID())' in ground
assert 'npc_handoff::journal().removing(registry,local_id)' in source('registry_origin_runtime.inc')
assert 'managed_world_drop_blocked()' in source('party_rollback_runtime.inc')
assert 'key.kind!=personal::Kind::medkit' in provider and 'drop_first(state,personal::Kind::medkit' in provider
assert 'std::strcmp(section,"bandage")==0?personal::Kind::bandage' in source('managed_world_drop_registry.inc')
print('MANAGED_NPC_HANDOFF_SOURCE_OK same CSE native stock take/verified NPC ruck and ALife parent/child, deferred canonical fence')
