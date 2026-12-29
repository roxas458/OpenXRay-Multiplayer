"""Source-only unified real native PM custody invariants; no build or retail proof."""
import argparse
from pathlib import Path
root=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser();p.add_argument('--engine',type=Path,required=True);args=p.parse_args()
stock=args.engine/'src'
def source(name): return (root/'adapters'/'openxray16'/name).read_text()
def ordered(text,*needles):
    pos=0
    for needle in needles: pos=text.index(needle,pos)+len(needle)
factory=(stock/'xrServerEntities'/'object_factory_register.cpp').read_text(encoding='utf-8-sig')
assert 'CWeaponPM, CSE_ALifeItemWeaponMagazined' in factory
ruck=source('managed_stock_ruck.hpp');unit=ruck[ruck.index('bool unit_ok('):ruck.index('std::optional<TransferReceipt> move_unit(')]
ordered(unit,'u.born.mark().alive()','const bool pm=personal::weapon_kind(u.kind)','(pm&&in_escrow&&(!pending_||!pending_->host_gear||!remote_native_gift::public_carrier_row(*pending_->host_gear)))||(ammo&&in_escrow&&(!pending_||!pending_->host_ammo))','e.m_tClassID!=o.GetClassId()','e.m_bALifeControl','pm_exact(*u.local,e,u.logical)','actual->kind!=u.kind','eat->GetMaxUses()!=1','e.ID_Parent==se_.ID','i.CurrPlace()==eItemPlaceRuck')
prepare=ruck[ruck.index('bool prepare('):ruck.index('static bool managed_state_ok(')]
ordered(prepare,'managed_state_ok(s)','shape_empty()','create_pm_local(row)','create_pm_entity(row)','flags=e->m_flags.get()','e->m_bALifeControl=false','unit_ok(next.back(),false)','pm_exact(*next.back().local,*next.back().entity,row.id)','!(*restored==row)')
link=ruck[ruck.index('bool link('):ruck.index('bool shape(')]
ordered(link,'put(*u.entity,u.born.mark(),u.ticket)','u.local->object().setID(e.ID)','u.local->parent(&actor_)','e.owner=&client_','e.ID_Parent=se_.ID','inv_.m_all.push_back(&i)','inv_.m_ruck.push_back(&i)','se_.children.push_back(e.ID)')
layout=ruck[ruck.index('std::optional<RuckLayout> stock_layout()'):ruck.index('bool change_native_hand(')];assert 'inv_.GetActiveSlot()' in layout and 'inv_.ItemFromSlot(slot)' in layout and 'active!=INV_SLOT_2' in layout
shape=ruck[ruck.index('bool shape('):ruck.index('bool local_shape(')];assert 'layout->all_count()' in shape and 'layout->ruck_count()' in shape and 'unit_ok(u,true,outside,held,worn,belted)' in shape
capture=ruck[ruck.index('std::optional<personal::State> capture_inventory('):ruck.index('private:',ruck.index('std::optional<personal::State> capture_inventory('))]
ordered(capture,'shape(se_)','s.money=money_','actual(*u.entity)','pm_exact(*u.local,*u.entity,u.logical)','s.items.push_back(*row)','managed_checkpoint_state(s)')
assert 'source_' not in capture
for entry,limit in [('std::optional<TransferReceipt> move_unit(', 'public:'),('std::optional<TransferReceipt> transfer_one(', '// A precise inverse'),('std::optional<Withdrawal> begin_withdrawal(', 'bool restore_withdrawal(')]:
    at=ruck.index(entry);assert 'debit::supply(' in ruck[at:ruck.index(limit,at)]
unlink=ruck[ruck.index('bool unlink('):];ordered(unlink,'shape(se_)','exact(*u.entity)','inv_.m_all.clear()','inv_.m_ruck.clear()','se_.children.clear()','u.local->parent(nullptr)','i.m_pInventory=nullptr','e.owner=nullptr','remove(e,*u.ticket)','u.born.retire()','units_.clear()')
projection=source('managed_world_drop.hpp');assert '!supported(kind)||!pending_inventory::managed_state(before)' in projection
profile=(root/'core/include/oxrmp/personal_profile.hpp').read_text();start=profile.index('inline State managed_starter()');starter=profile[start:profile.index('\n}',start)+2];assert 'Kind::pm' not in starter
print('MANAGED_STOCK_PM_SOURCE_OK exact private native creation/snapshot/inverse and protected active slot; no PM supply operations')
