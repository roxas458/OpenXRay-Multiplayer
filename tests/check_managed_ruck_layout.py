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
assert 'n-(escrow&&*escrow<n?1u:0u)' in layout and 'all_before(n)-(held&&*held<n?1u:0u)' in layout
ordered(ruck,'stock_layout()const','inv_.GetActiveSlot()','inv_.GetNextActiveSlot()!=active','active!=INV_SLOT_2','inv_.ItemFromSlot(active)','inv_.ItemFromSlot(slot)','u.kind!=personal::Kind::pm','layout.held=n','layout.valid()')
change=ruck[ruck.index('bool change_native_hand('):ruck.index('std::optional<TransferReceipt> move_unit(')];ordered(change,'shape(se_)','stock_layout()','pm_exact','layout->ruck_before(at)','pm->set_hand(inv_,*u.entity,expected,equip,offset)','shape(se_)','pm->set_hand(inv_,*u.entity,expected,!equip,offset)')
link=ruck[ruck.index('bool link('):ruck.index('bool shape(')];ordered(link,'source_.hand&&!actual','attached_=true','source_.hand','change_native_hand(unit-units_.begin(),true,*row,actual)','unlink(remove,actual)')
shape=ruck[ruck.index('bool shape('):ruck.index('bool local_shape(')];ordered(shape,'stock_layout()','inv_.m_all.size()!=layout->all_count()','inv_.m_ruck.size()!=layout->ruck_count()','unit_ok(u,true,outside,held)','layout->all_before(n)','layout->ruck_before(n)','!held&&inv_.m_ruck[r]')
for expression in ('source_ruck','target_ruck','ruck_at'):
    assert 'm_ruck.begin()+'+expression in ruck,expression
for stale in ('m_ruck.begin()+n','m_ruck.begin()+at','m_ruck.begin()+ammo_at','m_ruck[ammo_at]','m_ruck[k]'):
    assert stale not in ruck,stale
capture=ruck[ruck.index('std::optional<personal::State> capture('):ruck.index('// Plan from the actual original native bag.')];ordered(capture,'shape(se_)','stock_layout()','if(layout->held)s.hand=units_[*layout->held].logical','pm_exact(');assert 'source_.hand' not in capture
hand=ruck[ruck.index('hand::Outcome set_carried_pm_hand('):ruck.index('// Genuine PRIVATE owner-frame refill.')];ordered(hand,'capture(actual)','hand::project','owned(*it->entity','pm_exact','change_native_hand(at,equip','capture(actual)','*after==*projected','change_native_hand(at,!equip','restored=capture(actual)')
unlink=ruck[ruck.index('bool unlink('):];ordered(unlink,'shape(se_)','exact(*u.entity)','stock_layout()','change_native_hand(at,false,*row,exact)','inv_.m_all.clear()','inv_.m_ruck.clear()','se_.children.clear()','u.local->parent(nullptr)')
provider=source('managed_ruck_registry.inc');assert 'bag->link(put,remove,exact)' in provider
pm=source('managed_stock_pm.hpp');ordered(pm,'bool slot_exact()','GetActiveSlot()!=target','m_ruck.size()+(equipped_?1u:0u)==inv->m_all.size()','bool set_hand(','inv.m_ruck.erase','inv.m_slots[INV_SLOT_2].m_pIItem','inv.SetActiveSlot','SetState(state)','entity->wpn_state=state','exact(base,expected.id)')
print('MANAGED_RUCK_LAYOUT_SOURCE_OK exact stock slot, hand restore/capture/inverse and every actual ruck offset')
