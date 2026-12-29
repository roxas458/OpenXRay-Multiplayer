"""Static regression: exact local stock CoP factory aliases for native NPC firearm source."""
from pathlib import Path
import sys
r=Path(__file__).resolve().parents[1]
read=lambda p:(r/p).read_text()
stock=Path(sys.argv[1])/'src'
header=read('adapters/openxray16/managed_npc_fire_stock.hpp')
ai=read('adapters/openxray16/managed_ai_attention_native.hpp')
bullet=read('adapters/openxray16/managed_projectile_native.hpp')
receiver=read('adapters/openxray16/managed_projectile_registry.inc')
def ordered(s,*tokens):
    at=0
    for token in tokens:
        at=s.find(token,at)
        assert at>=0,token
        at+=len(token)
for token in ('OXRMP_SCRIPT_PAIR_WITNESS_PRESENT','OXRMP_MatchesScriptPair','AI_STL_S','se_stalker.se_stalker','script_stalker',
              'source.owns_checked(npc,true,true)','source.birth(npc,true)','scan.agents.same_birth','rtStalkerSmall','CSE_ALifeHumanStalker'):
    assert token in header,token
for alias,typ in (('WP_PM','CWeaponPM'),('WP_LR300','CWeaponLR300'),('WP_AK74','CWeaponAK74'),('WP_GROZA','CWeaponGroza'),('WP_SVD','CWeaponSVD'),('WP_SVU','CWeaponSVU')):
    assert alias in header and typ in header
assert 'se_item.se_weapon_magazined_w_gl' in header and 'm_bGrenadeMode' in header and 'OXRMP_NoRocketCustody()' in header and 'IsGrenadeLauncherAttached()' in header
for text in (ai,bullet,receiver):assert 'managed_npc_fire_stock::' in text
for f in ('WeaponAK74.h','WeaponGroza.h'):
    assert 'public CWeaponMagazinedWGrenade' in (stock/'xrGame'/f).read_text()
    assert 'state_Fire(' not in (stock/'xrGame'/f).read_text()
assert 'else\n        inherited::state_Fire(dt);' in (stock/'xrGame/WeaponMagazinedWGrenade.cpp').read_text()
print('COP_NATIVE_FIREARM_ALIAS_SOURCE_OK')

rocket_patch=read('tools/patch_managed_projectile.py')
assert 'bool OXRMP_NoRocketCustody() const noexcept { return m_rockets.empty() && m_launched_rockets.empty(); }' in rocket_patch
