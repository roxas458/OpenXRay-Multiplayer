"""Static regression: exact inherited stock large-creature condition and alias fence."""
from pathlib import Path
import sys,re
r=Path(__file__).resolve().parents[1]
read=lambda p:(r/p).read_text()
stock=Path(sys.argv[1])/'src'
species=read('adapters/openxray16/managed_mutant_species_native.hpp')
native=read('adapters/openxray16/managed_projectile_native.hpp')
for name,folder,file,manager in (('CChimera','chimera','chimera','CStateManagerChimera'),
                               ('CPseudoGigant','pseudogigant','pseudo_gigant','CStateManagerGigant')):
    h=(stock/'xrGame/ai/monsters'/folder/(file+'.h')).read_text()
    cpp=(stock/'xrGame/ai/monsters'/folder/(file+'.cpp')).read_text()
    assert f'class {name} : public CBaseMonster' in h
    for method in ('Hit','Die','PHHit','HitSignal'):
        assert not re.search(r'\b'+method+r'\s*\(',h),method
        assert not re.search(r'\b'+name+r'::'+method+r'\s*\(',cpp),method
    assert f'StateMan = xr_new<{manager}>(this)' in cpp
    assert f'typeid(*body.StateMan)==typeid({manager})' in species
for fact in ('SM_CHIMS','SM_GIANT','OXRMP_MatchesScriptPair','se_monster.se_monster','direct(body)','scripted(body)','no native terminal alias'):
    assert fact in species,fact
assert 'if(direct(body)!=species||species==Species::none)return false;' in species
alias=species.split('inline bool scripted_contact_ready(',1)[1].split('inline bool scripted_body_ready(',1)[0]
for token in ('PhysicsRefObject()!=&body','RestrictionType()!=rtMonsterMedium','physics->CastAICharacter()','spatial.node_ptr'):
    assert token in alias,token
strict=species.split('inline bool scripted_body_ready(',1)[1].split('inline bool terminal(',1)[0]
assert 'scripted_contact_ready(body)&&body.OXRMP_NoCombatCallbacks()' in strict
chimera=species.split('if(species==Species::chimera)switch(',1)[1].split('switch(body.StateMan->get_state_type())',1)[0]
assert 'eStateAttack_' not in chimera and 'default:return false;' in chimera
assert 'void critical_finalize();' in (stock/'xrGame/ai/monsters/chimera/chimera_attack_state.h').read_text()
assert 'phase==Phase::living&&mutant_species::scripted(*body)' in native
assert 'owner->owns_checked(*body,false,true)' in native
assert 'OXRMP_NoCombatCallbacks()' in native
assert 'phase!=Phase::living&&!mutant_species::terminal(*body)' in native
print('MANAGED_LARGE_MUTANT_TARGET_SOURCE_OK')
