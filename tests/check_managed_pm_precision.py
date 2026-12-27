"""Actual native binary32 PM condition materialization and no fake discharge."""
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]
engine=Path(sys.argv[1]) if len(sys.argv)>1 else root/'engines/openxray16'
stock=(engine/'src/xrGame/WeaponFire.cpp').read_text(encoding='utf-8-sig')
method=stock[stock.index('void CWeapon::FireTrace('):stock.index('void CWeapon::StopShooting()')]
def ordered(s,*tokens):
    start=0
    for token in tokens:start=s.index(token,start)+len(token)
ordered(method,'m_magazine.back()','ChangeCondition(-GetWeaponDeterioration() * l_cartridge.param_s.impair)','FireBullet(','m_magazine.pop_back()','--iAmmoElapsed')
recipe=(root/'adapters/openxray16/managed_pm_recipe.hpp').read_text();assert 'personal::condition_float(row).has_value()' in recipe
pm=(root/'adapters/openxray16/managed_stock_pm.hpp').read_text()
ordered(pm,'personal::condition_float(row_)','this->SetCondition(*wear)','std::optional<personal::Item> exact(','personal::condition_float(row_)','personal::condition_word(this->GetCondition())','actual_wear!=personal::condition_word(*materialized)','personal::condition_permille(*actual_wear)','personal::condition_word(e.m_fCondition)!=actual_wear','e.a_elapsed!=this->GetAmmoElapsed()','personal::Item observed','row_.condition_bits&&!personal::exact_pm_condition(observed,this->GetCondition())','observed==row_','create_pm_entity(','personal::condition_float(row)','entity->m_fCondition=*wear')
assert 'row_.condition*.001f' not in pm and 'row.condition*.001f' not in pm
ammo=(root/'adapters/openxray16/managed_stock_ammo.hpp').read_text();assert '!row.condition_bits' in ammo
# Neither the hand nor magazine change rewrites known wear: the complete
# actual observed Item remains the witness, not just its rounded display.
rounds=pm[pm.index('bool set_rounds(CSE_ALifeItem& base'):pm.index('bool set_hand(CInventory& inv')]
assert 'expected==row_' in rounds and 'row_.rounds=count' in rounds and 'row_.condition=' not in rounds and 'SetCondition(' not in rounds
hand=pm[pm.index('bool set_hand(CInventory& inv'):pm.index('public:\n    ~LocalStock')]
assert 'expected==row_' in hand and 'SetCondition(' not in hand and 'row_.condition=' not in hand
# No new firing or generic hit action. Wear must be mirrored only after a
# separately proven genuine stock pop; this stage does not invoke FireTrace.
for forbidden in ('->FireTrace(', '->FireStart(', 'FireBullet(', '->AddBullet('): assert forbidden not in '\n'.join(line.split('//',1)[0] for line in pm.splitlines())
readback=pm[pm.index('std::optional<std::uint32_t> observed_condition_word('):pm.index('// Reading the same private native slot/item/real CSE')]
ordered(readback,'exact(entity,row_.id)','condition_word(this->GetCondition())','condition_word(entity.m_fCondition)==word')
for forbidden in ('exact_pm_condition(', 'SetCondition(', 'SetAmmoElapsed(', 'row_.condition_bits='):assert forbidden not in readback,forbidden
profile=(root/'core/include/oxrmp/personal_profile.hpp').read_text();start=profile.index('inline State managed_armed_starter()');starter=profile[start:profile.index('\n}',start)+2]
assert '{1,Kind::pm,1,1000,0}' in starter and 'condition_bits' not in starter and 'exact_pm_condition' not in starter
print('MANAGED_PM_PRECISION_SOURCE_OK exact native binary32 condition/CSE and unchanged legacy materialization; no firing')
