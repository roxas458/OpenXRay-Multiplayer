"""Read-only composition audit: same stock source, sealed receiver-only debit."""
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]
engine=Path(sys.argv[1]) if len(sys.argv)>1 else root/'engines/openxray16'
sys.path.insert(0,str(root/'tools'))
import patch_managed_projectile as patch
import patch_managed_ai_attention as attention
edits=patch.edits(engine,attention.edits(engine,{}))
def contents(name):return (engine/'src/xrGame'/name).read_text(encoding='utf-8-sig')
def patched(name):return edits[engine/'src/xrGame'/name].decode('utf-8-sig').replace('\r\n','\n')
def ordered(s,*tokens):
    start=0
    for token in tokens:start=s.index(token,start)+len(token)
def body(s,a,b):return s.split(a,1)[1].split(b,1)[0].strip()
old=contents('WeaponFire.cpp');new=patched('WeaponFire.cpp')
prior=body(old,'void CWeapon::FireTrace(const Fvector& P, const Fvector& D)\n{','\n}\n\nvoid CWeapon::StopShooting()')
ordinary=body(new,'void CWeapon::FireTrace(const Fvector& P, const Fvector& D)\n{','\n}\n\nvoid CWeapon::OXRMP_StockTracePrepare')
prepare=body(new,'void CWeapon::OXRMP_StockTracePrepare(CCartridge& l_cartridge)\n{','\n}\n\nvoid CWeapon::OXRMP_StockTracePop()')
pop=body(new,'void CWeapon::OXRMP_StockTracePop()\n{','\n}\n\nvoid CWeapon::StopShooting()')
ordered(ordinary,'block_private_discharge','OXRMP_StockTracePrepare(l_cartridge);','GetFireDispersion(true)','FireBullet(','StartShotParticles()','Light_Start()','OXRMP_StockTracePop()')
# Reconstruct the original ordinary body by replacing extracted calls. The
# only semantic change is the pre-existing private entry guard.
restored=ordinary.split('return;',1)[1].replace('OXRMP_StockTracePrepare(l_cartridge);',prepare).replace('OXRMP_StockTracePop();',pop)
assert [l.strip() for l in restored.splitlines() if l.strip()]==[l.strip() for l in prior.splitlines() if l.strip()]
header=patched('Weapon.h');assert 'private:\n    friend class oxrmp::managed_supply::LocalPM;\n    template<class> friend class oxrmp::managed_supply::LocalStock;\n    void OXRMP_StockTracePrepare(CCartridge&);' in header
assert 'private:' in header and 'void OXRMP_StockTracePop();' in header
dispersion=patched('WeaponDispersion.cpp')
ordered(dispersion,'GetConditionDispersionFactor() const','OXRMP_StockConditionDispersionAt(GetCondition())','1.f + fireDispersionConditionFactor * (1.f - condition)','GetBaseDispersion(float cartridge_k)','OXRMP_StockBaseDispersionAt(cartridge_k,GetCondition())','fireDispersionBase * cur_silencer_koef.fire_dispersion * cartridge_k * OXRMP_StockConditionDispersionAt(condition)')
receipt=(root/'adapters/openxray16/managed_projectile_receipt.hpp').read_text()
ordered(receipt,'class GuestDischargeReceipt final','friend class oxrmp::managed_projectile_native::GuestDischargeReceiver','friend class oxrmp::managed_supply::StockRuck','GuestDischargeReceipt(GuestTargetProbe target','GuestDischargeReceipt(GuestBirth source','bool claim(','claimed_||!receiver_serial_','source_.same(source)','transaction_.same(tx)','wear_before_!=before','wear_after_!=after','if(source_only_)','!flight_.alive()','flight_.same(tx)','flight_.same(source.role)','flight_.same(source.child)','target_.kind!=2','target_.source.same(source)','target_.frame!=frame','claimed_=true','public:','GuestDischargeReceipt(const GuestDischargeReceipt&)=delete','GuestDischargeReceipt(GuestDischargeReceipt&&)=delete')
ruck=(root/'adapters/openxray16/managed_stock_ruck.hpp').read_text()
transaction=ruck[ruck.index('struct StockPopProof {'):ruck.index('// Read-only, short-lived native shot SOURCE prerequisite.')]
ordered(transaction,'GuestBirth source','prepare_stock_pm_mirror(const managed_projectile::GuestBirth& source','source.scene!=reinterpret_cast','source.actor_id!=actor_.ID()','source.actor_entity!=reinterpret_cast','source.native_client!=client_.ID.value()','source.weapon_id!=u.entity->ID','source.weapon_entity!=reinterpret_cast','source.child.same(u.born.mark())','prepare_stock_pop(*u.entity)','stock_pop_ready(*u.entity,*native)','reload::journal().begin(proof->transaction.mark(),proof->owner)','actual_stock_projectile(actor_','stock_pm_mirror_current(', 'proof.source.same(source)','reload::journal().owns(proof.transaction.mark())','settle_stock_pm_mirror(','unique_ptr<managed_projectile::GuestDischargeReceipt> receipt','!receipt','stock_pm_mirror_current(proof,source,actual,owned)','stock_pop_ready(*u.entity,proof.native)','receipt->claim(source,proof.transaction.mark(),Device.dwFrame','pm->commit_stock_pop(*u.entity,proof.native','after=capture(actual)','*after==expected','proof.settled=*after','finish_stock_pm_mirror(','reload::journal().finish(proof.transaction.mark())')
pm=(root/'adapters/openxray16/managed_stock_pm.hpp').read_text()
commit=pm[pm.index('bool stock_pop_ready(const CSE_ALifeItem& base'):pm.index('// StockRuck must prove the current owned bag')]
ordered(commit,'proof.frame!=Device.dwFrame','exact(base,row_.id)','GetConditionMisfireProbability()!=0.f','observed_condition_word(base)','same_cartridge(this->m_magazine[n],proof.magazine[n])','stock_shot_clock_ready(','commit_stock_pop(','stock_pop_ready(base,proof)','m_iShotNum=0;++this->m_iShotNum','OXRMP_StockTracePrepare(this->m_magazine.back())','OXRMP_StockTracePop()','mirror_stock_pop(base,proof)')
for forbidden in ('SetAmmoElapsed(', 'SetCondition(', 'ChangeCondition(', '->FireTrace(', '->FireStart(', 'FireBullet(', 'AddBullet(', 'm_magazine.pop_back(', 'CheckForMisfire(', 'SwitchState('):
    assert forbidden not in '\n'.join(l.split('//',1)[0] for l in commit.splitlines()),forbidden
preview=pm[pm.index('inspect_stock_projectile(const CActor& owner'):pm.index('return StockProjectileDraft')]
ordered(preview,'prepare_stock_pop(base)','stock_pop_ready(base,*wear)','GetFireDispersion(round.param_s.kDisp,false)','OXRMP_StockBaseDispersionAt(round.param_s.kDisp,self.GetCondition())','OXRMP_StockBaseDispersionAt(round.param_s.kDisp,managed_wound::value(wear->condition_after))','SBullet bullet(')
# Only the managed Registry dispatch owns the source transaction, and the
# sole real receiver may create its actual sealed token.
for path in (root/'adapters/openxray16').glob('*'):
    if path.is_file() and path.name not in ('managed_projectile_receipt.hpp','managed_projectile_native.hpp'):
        data=path.read_bytes()
        assert b'new GuestDischargeReceipt(' not in data and b'make_unique<GuestDischargeReceipt>' not in data,path
        if path.name not in ('managed_stock_ruck.hpp','managed_medkit_registry.inc'):assert b'finish_stock_pm_mirror(' not in data,path
print('MANAGED_CONTROLLED_STOCK_POP_SOURCE_OK ordinary stock body preserved; sealed receiver-only actual native pop; exact gear journal through ledger commit')
