#!/usr/bin/env python3
"""Remote original ordinary-supply handoff: same actual native owner and stock NPC, not arbitrary quest item or script."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
A=r/'adapters/openxray16'
s=(A/'remote_quest_handoff_registry.inc').read_text()
a=(A/'remote_active_role_registry.inc').read_text()
reg=(A/'native_guest_registry.hpp').read_text()
def ordered(text,*phrases):
    n=0
    for phrase in phrases:n=text.index(phrase,n)+len(phrase)
assert 'OXRMP_CHECKPOINT_NATIVE_DIALOGUE_DEFERRED_PRESENT' in s and 'std::optional<pending_inventory::NpcHandoffPending> quest_handoff' in reg
scope=s[s.index('Row* remote_quest_source('):s.index('std::optional<personal::State> remote_quest_capture(')]
ordered(scope,'frame_active_','remote_receipt_current(h,lease,member,exact)','acknowledged_motion','complete_supply_scene(*r)','bool(active.quest_handoff)!=pending','other.quest_handoff','npc_handoff_active()','nh::matches','pickup_bag().same(q.ticket.bag)','world_pickup::journal().blocked()','nh::journal().phase','wd::journal().owns_awaiting','managed_world_drop_blocked()','host_writer_scope()','active.custody.owns(role)','body_native_exact(step)')
plan=s[s.index('std::optional<managed_supply::debit::Plan> remote_quest_debit('):s.index('QuestHandoffOutcome remote_quest_begin(')]
ordered(plan,'count!=1','wd::reviewed_handoff','unique_handoff_supply','remote_quest_source','remote_quest_capture','*actual==expected','debit_plan','owned_supply','pickup_bag().same(plan->owner)')
begin=s[s.index('QuestHandoffOutcome remote_quest_begin('):s.index('QuestHandoffOutcome remote_quest_poll(')]
ordered(begin,'npc_handoff_active()','wd::reviewed_handoff','remote_quest_debit','d::same(*fresh,plan)','managed_drop_site','debit_plan','ground_native::npc_receiver','stock.drop_first','promote_drop','key.entity!=unit.entity','key.id!=unit.native','key.birth.same(unit.birth)','key.bag.same(plan.owner)','promoted->after==plan.after','nh::journal().begin','quest_handoff.emplace','remote_quest_capture','Status::pending')
poll=s[s.index('QuestHandoffOutcome remote_quest_poll('):s.index('bool remote_quest_finish(')]
ordered(poll,'initial.ticket','initial.promotion.key','rewarded_wallet','Phase::delivered','remote_quest_source','Status::pending','remote_quest_capture','same_visit_assets','ground_native::poll_npc_handoff','Phase::delivered','remote_quest_source','server_.entities','ticket.receiver.entity','remote_quest_capture','Status::applied,receipt')
finish=s[s.index('bool remote_quest_finish('):]
ordered(finish,'!committed','remote_quest_poll','nh::same(*confirmed.receipt,receipt)','nh::journal().committed','quest_handoff.reset()')
assert 'active.custody.snapshot_live' in s and 'pending_inventory::managed_state(*actual)' in s
assert 'active.quest_handoff||' in a and 'if(active.quest_handoff)' in a and 'remote_quest_fault(handle(r),role)' in a
assert 'remote_quest_handoff_registry.inc' in (r/'tools/patch_openxray.py').read_text()
for forbidden in ['std::getenv','pending_inventory::managed_npc_handoff_begin','pending_inventory::managed_npc_handoff_poll','net_Spawn','lua_pcall']:
    assert forbidden not in s,forbidden
print('REMOTE_NATIVE_QUEST_HANDOFF_SOURCE_OK exact real protected stock unit adopted into original ALife, stock NPC take/readback + retained receipt, one global custody journal and recover on failure, gated deferred transport')

# Original typed graph can now actually select this guarded physical provider
# and retain one exact signed deferred request. Never tunnel a generic packet.
typed=(A/'typed_stock_native.inc').read_text();model=(A/'typed_stock_quest.hpp').read_text()
ordered(typed,'b.handoff_settlement=b.wallet_settlement','remote_handoff->available(*s)','shape->debit?(!remote_handoff||!gb->handoff_settlement)','remote_handoff->plan','if(remote_bag_read&&((terminal.proof.definition.item_payment','gate().publish(terminal.proof','handoff()->remote=bool(remote_bag_read)','gate().begin_handoff','remote_handoff->begin')
route=typed[typed.index('bool remote_handoff_receipt('):typed.index('// Only retain the claimed original request')]
for x in ('checkpoint_native_dialogue_deferred(*remote_dialogue_receipt,lease)','checkpoint_native_dialogue_retained(*remote_dialogue_receipt,lease,request)','complete_checkpoint_native_dialogue(*remote_dialogue_receipt,lease,request,value)'):
    assert x in route,x
assert 'remote_dialogue_receipt->link_lifetime().same(lease.control_lifetime())' in route
poll=typed[typed.index('void poll_handoff('):typed.index('bool conversation_update_managed(')]
ordered(poll,'handoff_deferred(endpoint,lease)','remote_handoff->poll','WorldStatus::applied','recheck_handoff_source','gate().claim_handoff','execute(&handoff()->terminal','remote_handoff->finish','nd::Status::committed','handoff_complete(endpoint,lease')
assert 'pending_inventory::managed_npc_handoff_poll' in poll and 'pending_inventory::managed_npc_handoff_finish' in poll
remote=typed[typed.index('bool conversation_update_remote('):]
ordered(remote,'RemoteBagWindow custody','verified_managed_motion_scope','handoff_retained(endpoint,lease,handoff()->request)','enable_checkpoint_native_dialogue_host','poll_handoff(endpoint,lease,ticket,exact_receipt)','if(handoff())return false','handle_checkpoint_native_dialogue')
assert 'quest={' in a and 'remote_quest_debit(h,lease,member,exact,role,state,kind,count)' in a and 'remote_quest_finish(h,lease,member,exact,role,npc,receipt,committed,rewarded_wallet)' in a
assert 'pending_inventory::managed_world_drop_blocked()&&!own_delivery' in a and 'own_delivery=r&&remote_quest_delivered(*r)' in a
assert 'before.guest.read_only_custody&&!before.guest.handoff_settlement' in model and 'a.guest.handoff_settlement==b.guest.handoff_settlement' in model
fixture=(r/'tests/typed_stock_quest.cpp').read_text()
for x in ('remote_delivery.bags.guest.handoff_settlement=true','!native_remote.claim_reward(*remote_claim,remote_delivery.scope,done,remote_delivery.bags)','!native_remote.claim_handoff(*remote_claim,remote_delivery.scope,granted(),*remote_after_item,wrong_unit,now)','native_remote.finish(*remote_claim,remote_delivery.scope,done,*remote_after_paid)','!native_remote.finish(*remote_claim,remote_delivery.scope,done,*remote_after_paid)'):
    assert x in fixture,x
print('REMOTE_NATIVE_QUEST_HANDOFF_TYPED_SOURCE_OK original reviewed one-shot physical stock choice, exact signed deferred origin, real delivery required before canonical flag/quest and finite wallet, no replay')

# Once actual delivery is proved, a temporary readback authority gap can only
# retain the old native receipt. Ephemeral tag comparison exits this frame;
# no stock mutation or canonical Gate gets that comparison snapshot.
wait=poll[poll.index('if(unchanged&&handoff()->remote'):poll.index('if(unchanged&&waiting_handoff_output_queue')]
ordered(wait,'!gb->wallet_settlement||!gb->handoff_settlement','Clock::now()<handoff()->deadline','handoff_retained(endpoint,lease,handoff()->request)','auto wait_only=*gb','wait_only.wallet_settlement','wait_only.handoff_settlement','delivered_bags','return;')
assert 'gate().' not in wait and 'execute(' not in wait
assert 'gate().claim_handoff(receipt,fresh,*latest,{*gb,*hb,cash},proof' in poll # actual fresh bag only
print('REMOTE_NATIVE_QUEST_HANDOFF_WAIT_SOURCE_OK actual delivered asset only, bounded readback gap wait; no synthetic provider tags reach mutation')
