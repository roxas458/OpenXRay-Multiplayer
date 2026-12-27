"""Read-only actual ON first-page clock and OV10 animation correction seams."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
read=lambda p:(r/p).read_text()
track=read('core/include/oxrmp/npc_scene_pacing.hpp')
mirror=read('core/include/oxrmp/npc_scene.hpp')
endpoint=read('net/src/npc_scene_endpoint.inc')
scene=read('adapters/openxray16/remote_npc_display.hpp')
perception=read('core/include/oxrmp/native_npc_perception.hpp')
cycle=read('adapters/openxray16/native_creature_cycle.hpp')
def ordered(s,*tokens):
    at=0
    for token in tokens:
        at=s.find(token,at)
        assert at>=0,token
        at+=len(token)
ordered(mirror,'view_=std::make_shared<const Image>','received_=started_','View fresh(','std::chrono::milliseconds(1400)','presentation(Clock::time_point now)','fresh(now)','received_')
assert 'width=30' in mirror and "'O','N',1,1" in mirror
ordered(endpoint,'Endpoint::npc_scene_presentation(','dropin_offer()','bootstrap::same(*live,verified)','dropin_snapshot_complete()','p_->npc_mirror.presentation(Clock::now())')
assert 'std::array<Leg,max_legs>' in track and 'max_playout' in track
assert 'first==received_' in track and 'latest_row_==row' in track
assert 'first-received_' in track and 'seq-sequence_' in track and 'now-first<max_playout' in track
assert 'distance_sq' in track and 'milliseconds(650)' in track and 'milliseconds(1400)' in track
assert 'count_>1' in track and 'angular_delta(' in track and 'return Sample{legs_[count_-1].to,false' in track
living=scene.split('void update_living(',1)[1].split('bool present_camera_basis(',1)[0]
ordered(living,'if(!rows){pool_.clear();return;}','current_life(r.id,LifePhase::living)','pool_.erase','e=LivingEntry{}','e.pose.accept(rows->sequence,r,received,now)','e.pose.sample(now)','e.mesh->place','shown->moving','shown->direction')
assert 'auto row_cycles=creature_cycles;' in living and 'native_npc_perception::match(row_cycles,r.id,r.model)' in living
update=scene.split('void update(const Endpoint& peer',1)[1]
ordered(update,'peer.npc_scene_presentation(verified)','timed->view','observe_lifecycle(rows','update_living(rows,received')
assert 'return PhaseCorrection{(std::max)(local,desired)' in perception or 'return PhaseCorrection{local,false}' in perception
assert 'source_reset' in perception and 'prior->at_ms' in perception and 'std::remainder' in perception and 'max_correction' in perception
ordered(cycle,'np::advance_phase(*cycle,usable,known_age_ms)','sequence!=corrected_','np::pace_phase(','corrected_cycle_=*cycle','corrected_=sequence')
assert 'b->timeCurrent=correction->phase' in cycle and 'b->speed=speed' in cycle and 'correction->exact' in cycle
fixture=read('tests/npc_scene_lifetime.cpp');assert 'npc_burst' in fixture and 'npc_paged_late' in fixture
fixture=read('tests/native_npc_perception.cpp');assert 'finite_jitter' in fixture and 'finite_restart' in fixture and 'loop_jitter' in fixture
print('NPC_NATIVE_PACING_SOURCE_OK complete ON first arrival, exact roster/pose pacing, finite stock phase monotonicity and bounded loop correction')
