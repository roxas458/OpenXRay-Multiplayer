"""Static regression: ordinary stock melee selects and resolves an exact per-owner target."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
read=lambda p:(r/p).read_text()
native=read('adapters/openxray16/managed_ai_attention_native.hpp')
runtime=read('adapters/openxray16/native_guest_host_runtime.hpp')
def ordered(s,*tokens):
    at=0
    for token in tokens:
        at=s.find(token,at)
        assert at>=0,token
        at+=len(token)
assert 'select_monster_threat(' in native
selection=native.split('select_sensory_candidate(CCustomMonster& npc',1)[1].split('bool look_current(',1)[0]
for token in ('visit_managed_sensory_party','exact_frame_body','c.rank.member==pose.member','form->_RayQuery','c.blocked=true','c.focused','policy::better'):
    assert token in selection,token
threat=native.split('select_monster_threat(CBaseMonster& monster)',1)[1].split('bool monster_threat(',1)[0]
ordered(threat,'select_sensory_candidate','monster.EnemyMan.is_enemy(&guest)','managed_melee_species_native::engage','candidate(monster','with_managed_melee_member','registry.managed_melee_role','previous.key.same(key)','strike_reach')
assert 'visit_managed_attention' not in threat
marker=native.split('bool stock_melee_marker(',1)[1]
ordered(marker,'select_monster_threat','current.melee.same(intent.key)','with_managed_melee_member','registry.managed_melee_role','role!=key.role','delta.magnitude()>params.dist','registry.record_managed_melee')
assert 'visit_managed_attention' not in marker
assert 'with_managed_melee_member' in runtime
print('MANAGED_NATIVE_PARTY_MELEE_SOURCE_OK')
