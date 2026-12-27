"""Read-only source oracle for actual native PM pop MIRROR, not shot admission."""
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]
engine=Path(sys.argv[1]) if len(sys.argv)>1 else root/'engines/openxray16'
stock=engine/'src/xrGame'
def ordered(s,*tokens):
    start=0
    for token in tokens:start=s.index(token,start)+len(token)
fire=(stock/'WeaponFire.cpp').read_text(encoding='utf-8-sig').split('void CWeapon::FireTrace(',1)[1].split('void CWeapon::StopShooting()',1)[0]
ordered(fire,'m_magazine.back()','ChangeCondition(-GetWeaponDeterioration() * l_cartridge.param_s.impair)','FireBullet(','m_magazine.pop_back()','--iAmmoElapsed')
mag=(stock/'WeaponMagazined.cpp').read_text(encoding='utf-8-sig')
assert 'return (m_iShotNum == 1) ? conditionDecreasePerShot : conditionDecreasePerQueueShot;' in mag
change=(stock/'inventory_item.cpp').read_text(encoding='utf-8-sig').split('void CInventoryItem::ChangeCondition(',1)[1].split('void CInventoryItem::Hit(',1)[0]
ordered(change,'m_fCondition += fDeltaCondition','clamp(m_fCondition, 0.f, 1.f)')
pm=(root/'adapters/openxray16/managed_stock_pm.hpp').read_text()
receipt=pm[pm.index('struct StockPop {'):pm.index('virtual CWeaponMagazined& stock_weapon')]
proof=receipt+pm[pm.index('std::optional<StockPop> prepare_stock_pop(const CSE_ALifeItem& base'):pm.index('// StockRuck must prove the current owned bag')]
prepare,finish=proof.split('std::optional<personal::Item> mirror_stock_pop(',1)
ordered(prepare,'prior;','condition_before{},condition_after{},frame{}','const LocalPM* object','const CSE_ALifeItem* entity','const IGameObject* parent','const xrClientData* client','std::vector<CCartridge> magazine','prepare_stock_pop(', 'fire_resources_intact()', 'exact(base,row_.id)', 'observed_condition_word(base)','m_magazine.back()', 'conditionDecreasePerShot*round.param_s.impair', 'expected+=delta;clamp(expected,0.f,1.f)','condition_word(expected)','Device.dwFrame','this,&base,this->H_Parent(),base.owner', 'm_magazine.begin(),this->m_magazine.end()')
ordered(finish,'proof.frame!=Device.dwFrame','proof.object!=this','proof.entity!=&base','proof.native!=this->ID()', 'proof.parent!=this->H_Parent()', 'proof.client!=base.owner', 'proof.prior==row_', 'm_iShotNum!=1', 'GetAmmoElapsed()!=int(row_.rounds)-1', 'm_magazine.size()+1u!=proof.magazine.size()', 'condition_word(this->GetCondition())', '*actual_wear!=proof.condition_after','condition_word(base.m_fCondition)', 'entity->a_elapsed!=row_.rounds', 'same_cartridge(this->m_magazine[n],proof.magazine[n])','observed.rounds=u8(this->GetAmmoElapsed())','exact_pm_condition(observed,this->GetCondition())','entity->a_elapsed=observed.rounds','entity->m_fCondition=this->GetCondition()','row_=observed','exact(base,old.id)','row_=old;entity->a_elapsed=old.rounds;entity->m_fCondition=old_wear')
ruck=(root/'adapters/openxray16/managed_stock_ruck.hpp').read_text()
bag=ruck[ruck.index('struct StockPopProof {'):ruck.index('// Read-only, short-lived native shot SOURCE prerequisite.')]
ordered(bag,'lifetime::Mark owner,bag,child','Gate::ChildTicket ticket','lifetime::Owner transaction','StockPopProof(const StockPopProof&)=delete','~StockPopProof()','reload::journal().owns(transaction.mark())','reload::journal().fail()', 'prepare_stock_pm_mirror(', 'reload::journal().blocked()', 'before=capture(actual)', 'stock_layout()', 'owned(*u.entity,*u.ticket,u.born.mark())','prepare_stock_pop(*u.entity)','current=capture(actual)', '*current==proof->before','retained.ticket->same(proof->ticket)','reload::journal().begin(proof->transaction.mark(),proof->owner)', 'proof->armed=true','actual_stock_projectile(actor_', 'stock_pm_mirror_current(', 'proof.source.same(source)', 'reload::journal().owns(proof.transaction.mark())','proof.bag.same(identity_.mark())','proof.child.alive()', 'stock_layout()', 'u.entity.get()!=proof.native.entity','u.ticket->same(proof.ticket)', 'u.born.mark().same(proof.child)', 'owned(*u.entity,*u.ticket,proof.child)', 'settle_stock_pm_mirror(', 'std::unique_ptr<managed_projectile::GuestDischargeReceipt> receipt','expected=proof.before','stock_pop_ready(*u.entity,proof.native)','receipt->claim(source,proof.transaction.mark(),Device.dwFrame','proof.settlement_attempted=true','commit_stock_pop(*u.entity,proof.native,shot.draft.bullet','*row=*observed','CalcTotalWeight()','InvalidateState()', 'after=capture(actual)', '*after==expected', 'retained.ticket->same(proof.ticket)','proof.settled=*after','finish_stock_pm_mirror(', 'stock_pm_mirror_current(proof,source,actual,owned)','reload::journal().finish(proof.transaction.mark())', 'proof.armed=false','cancel_stock_pm_mirror(','proof->settlement_attempted||proof->settled','stock_pm_mirror_current(*proof,source,actual,owned)','reload::journal().finish(proof->transaction.mark())')
# No generic stock discharge or fake receipt. The only native magazine
# mutation invokes the exact extracted stock tracer/wear+pop after a sealed
# actual receiver token, keeping the gear transaction through ledger commit.
for block in (proof,bag):
    code='\n'.join(line.split('//',1)[0] for line in block.splitlines())
    for forbidden in ('SetAmmoElapsed(', 'set_rounds(', 'SetCondition(', 'ChangeCondition(', 'FireTrace(', 'FireBullet(', 'AddBullet(', 'm_magazine.pop_back(', 'Hit(', 'Status::applied'):
        assert forbidden not in code,forbidden
registry=(root/'adapters/openxray16/native_guest_registry.hpp').read_text()
dispatch=(root/'adapters/openxray16/managed_medkit_registry.inc').read_text()
assert 'prepare_stock_pm_mirror(' in dispatch and 'settle_stock_pm_mirror(' in dispatch and 'finish_stock_pm_mirror(' in dispatch
assert 'private:\n    friend class oxrmp::native_guest::Registry;' in ruck
print('MANAGED_STOCK_POP_MIRROR_SOURCE_OK same native one-pop and observed binary32 wear, CSE/profile-only mirror, exact bag/owner fault fence; no live discharge')
