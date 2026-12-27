"""Source oracle for slot-aware real managed bag lifecycle and all indexed edits."""
import argparse
from pathlib import Path
root=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser();p.add_argument('--engine',type=Path,required=True);args=p.parse_args()
def source(name): return (root/'adapters'/'openxray16'/name).read_text()
def ordered(text,*needles):
    pos=0
    for needle in needles: pos=text.index(needle,pos)+len(needle)
ruck=source('managed_stock_ruck.hpp');layout=source('managed_ruck_layout.hpp')
# The native NO_ACTIVE_SLOT sentinel is NOT a valid stock ItemFromSlot
# argument. Its pinned accessor VERIFYs; only real slot IDs are queried.
stock=(args.engine/'src/xrGame/Inventory.cpp').read_text(encoding='utf-8-sig')
method=stock[stock.index('PIItem CInventory::ItemFromSlot('):stock.index('void CInventory::SendActionEvent(')]
assert 'VERIFY(NO_ACTIVE_SLOT != slot)' in method and 'ItemFromSlot(NO_ACTIVE_SLOT)' not in ruck

assert 'n-(escrow&&*escrow<n?1u:0u)' in layout and 'all_before(n)-(held&&*held<n?1u:0u)' in layout
ordered(ruck,'stock_layout()const','inv_.GetActiveSlot()','inv_.GetNextActiveSlot()!=active','active!=INV_SLOT_2','inv_.ItemFromSlot(active)','inv_.ItemFromSlot(slot)','(pm?!personal::weapon_kind(u.kind):u.kind!=personal::Kind::echo)','layout.held=n','layout.valid()')
change=ruck[ruck.index('bool change_native_hand('):ruck.index('std::optional<TransferReceipt> move_unit(')];ordered(change,'shape(se_)','stock_layout()','pm_exact','layout->ruck_before(at)','pm->set_hand(inv_,*u.entity,expected,equip,layout->all_before(at),offset)','shape(se_)','pm->set_hand(inv_,*u.entity,expected,!equip,layout->all_before(at),offset)')
link=ruck[ruck.index('bool link('):ruck.index('bool shape(')];ordered(link,'(source_.hand||source_.detector)&&!actual','attached_=true','source_.hand','change_native_hand(unit-units_.begin(),true,*row,actual)','unlink(remove,actual)')
shape=ruck[ruck.index('bool shape('):ruck.index('bool local_shape(')];ordered(shape,'stock_layout()','inv_.m_all.size()!=layout->all_count()','inv_.m_ruck.size()!=layout->ruck_count()','unit_ok(u,true,outside,held,worn,belted)','layout->all_before(n)','layout->ruck_before(n)','!held&&!worn&&!belted&&inv_.m_ruck[r]')
for expression in ('source_ruck','target_ruck','ruck_at'):
    assert 'm_ruck.begin()+'+expression in ruck,expression
for stale in ('m_ruck.begin()+n','m_ruck.begin()+at','m_ruck.begin()+ammo_at','m_ruck[ammo_at]','m_ruck[k]'):
    assert stale not in ruck,stale
capture=ruck[ruck.index('std::optional<personal::State> capture_inventory('):ruck.index('// Plan from the actual original native bag.')];ordered(capture,'shape(se_)','stock_layout()','if(personal::weapon_kind(held.kind))s.hand=held.logical','s.detector=held.logical','pm_exact(');assert 'source_.hand' not in capture
hand=ruck[ruck.index('hand::Outcome set_carried_pm_hand('):ruck.index('// Genuine PRIVATE owner-frame refill.')];ordered(hand,'capture(actual)','hand::project','owned(*it->entity','pm_exact','change_native_hand(at,equip','capture(actual)','*after==*projected','change_native_hand(at,!equip','restored=capture(actual)')
unlink=ruck[ruck.index('bool unlink('):];ordered(unlink,'shape(se_)','exact(*u.entity)','stock_layout()','change_native_hand(at,false,*row,exact)','inv_.m_all.clear()','inv_.m_ruck.clear()','se_.children.clear()','u.local->parent(nullptr)')
provider=source('managed_ruck_registry.inc');assert 'bag->link(put,remove,exact)' in provider
pm=source('managed_stock_pm.hpp');ordered(pm,'bool slot_exact()','active!=NO_ACTIVE_SLOT&&active!=INV_SLOT_2','m_ruck.size()+(held||detector?1u:0u)+(outfit?1u:0u)==inv->m_all.size()','bool set_hand(','inv.m_ruck.erase','inv.m_slots[config_.native_slot].m_pIItem','inv.SetActiveSlot','SetState(state)','entity->wpn_state=state','exact(base,expected.id)')
runtime=source('pending_inventory_native.inc');ordered(runtime,'bind_hand(lifetime::Mark owner','custody_.owns(owner)','hand_context(const guest_story::Scope& exact)','!world_busy()','!typed_stock_quest::native::transaction_active()','HandOutcome hand_pm(','hand_context(exact)','view(exact)','ph::project(*before,equip)','rl::journal().begin(owner)','apply(exact,*before,equip)','rl::journal().owns(owner)','current=view(exact)','*current==*projected','rl::journal().finish(owner)')
registry=source('managed_ruck_registry.inc');ordered(registry,'const auto drop_owner=','verified_managed_motion_scope','acknowledged_motion','bind_managed_hand(owner','managed_action_context()','rl::journal().owns(owner)','drop_owner(exact)','bag.set_carried_pm_hand','exact_supply','owned_supply','row=find(h)','complete_supply_scene(*row)')
dispatcher=source('managed_medkit_registry.inc');ordered(dispatcher,'weapon_state(state)','managed_pm_hand_provider_available(exact)','na::equip_pm_cap|na::holster_pm_cap','managed_medkit_inventory(*r)','known_supply_outcome(outcome.status,*state)','if(na::weapon_verb(verb))','pending_inventory::managed_pm_hand(*admitted,verb==na::Verb::equip_pm)','native_result.state','weapon_follows(verb,source,applied')
print('MANAGED_RUCK_LAYOUT_SOURCE_OK exact stock slot, hand restore/capture/inverse and every actual ruck offset')
