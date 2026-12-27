"""Static regression: actual stock NPC projectile contact selects exact native owner."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
read=lambda p:(r/p).read_text()
native=read('adapters/openxray16/managed_projectile_native.hpp')
runtime=read('adapters/openxray16/native_guest_host_runtime.hpp')
def ordered(s,*tokens):
    at=0
    for token in tokens:
        at=s.find(token,at)
        assert at>=0,token
        at+=len(token)
assert 'std::vector<Frame> hints' in native
selection=native.split('select_private_contact(',1)[1].split('bool nearest(',1)[0]
ordered(selection,'visit_managed_sensory_party','target_current','geometry','seen','std::min_element','i->hit.range<=best->hit.range+.001f')
assert 'visit_managed_attention' not in selection
probe=native.split('std::optional<Candidate> probe(',1)[1].split('bool hit_impl(',1)[0]
assert 'select_private_contact' in probe and 'with_managed_projectile_member' in probe and 'registry.managed_projectile_ready' in probe
hit=native.split('bool hit_impl(',1)[1]
ordered(hit,'select_private_contact','same_candidate','nearest','with_managed_projectile_member','registry.managed_projectile_ready','geometry','stock_hit(context','registry.record_managed_projectile')
assert 'visit_managed_attention' not in hit and 'with_managed_projectile_member' in runtime
ai=read('adapters/openxray16/managed_ai_attention_native.hpp')
permit=read('adapters/openxray16/managed_ai_attention_hooks.hpp')
ray=ai.split('std::optional<ShotPermit> actual_ray(',1)[1].split('std::optional<ShotPermit> fire_parameter_proof(',1)[0]
ordered(ray,'visit_managed_sensory_party','exact_frame_body','stock_ray_geometry','std::min_element','!best->hostile','RayPick','with_managed_projectile_member','registry.managed_projectile_ready','captured=ShotPermit')
assert 'visit_managed_attention' not in ray and 'i->hit.range<=best->hit.range+.001f' in ray
assert 'native_client==b.native_client' in permit and 'live->same_source(permit)' in ai
assert 'return cohort_stalker_sight(npc,point,purpose)' in ai
print('MANAGED_NATIVE_PARTY_PROJECTILE_SOURCE_OK')
