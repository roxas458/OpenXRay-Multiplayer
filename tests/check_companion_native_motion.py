"""Read-only actual provider -> bounded per-player native rendered motion seam."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
read=lambda p:(r/p).read_text()
track=read('core/include/oxrmp/companion_scene_motion.hpp')
scene=read('adapters/openxray16/remote_npc_display.hpp')
wire=read('core/include/oxrmp/observer_scene.hpp')
transport=read('net/src/observer_control_endpoint.inc')
receive=read('net/src/dropin_impl.inc')
def ordered(s,*tokens):
    at=0
    for token in tokens:
        at=s.find(token,at)
        assert at>=0,token
        at+=len(token)
assert 'constexpr std::size_t header=49,row_size=32' in wire # no wire protocol change
ordered(receive,'if(observer_scene::wire::prefix(d,n))','companion_scene_mirror.apply(','companion_scene_received=now;')
view=transport.split('Endpoint::observer_scene_presentation(',1)[1]
ordered(view,'observer_scene_view(verified)','p_->companion_scene_received','now<received','std::chrono::milliseconds(750)','TimedFrame')
assert 'std::array<Leg,max_legs>' in track and 'max_playout' in track
ordered(track,'row.visual','row.model','row.moving','row.direction')
assert 'received<received_' in track and 'seq<sequence_' in track and 'seq==sequence_' in track
assert 'latest_row_==row' in track and 'received==received_' in track
assert 'duration_cast' in track and 'seq-sequence_' in track and 'received-received_' in track
assert 'now+max_playout' in track and 'count_>1' in track and 'angular_delta(' in track
assert 'distance_sq' in track and 'milliseconds(650)' in track
assert 'from.moving||to.moving' in track and 'to.moving?to.direction:from.direction' in track
assert 'return Sample{legs_[count_-1].to.pose,false' in track # no extrapolation or running in place
comp=scene.split('void update_companions(',1)[1].split('void update_corpses(',1)[0]
ordered(comp,'if(!image){companions_.clear();return;}','if(row.visual==image->frame.grant)','if(e.model!=row.model&&e.model)e={}','if(e.model!=row.model)e.model=row.model','e.pose.accept(image->frame.sequence,row,image->received,now,image->source_age_ms,image->nominal)','e.pose.sample(now)','host_body_visible(target,camera)','host_body_visible(shown->pose,camera)','e.mesh->place(position(shown->pose),shown->pose.yaw,shown->moving,shown->direction','update_companions(peer.observer_scene_presentation(verified)')
assert 'e.pose.direction(now)' not in comp and 'e.pose.moving(now)' not in comp
assert 'if(!seen.count(it->first))it=companions_.erase(it)' in comp
assert 'CompanionEntry' in scene and 'observer_scene::presentation::Track pose' in scene
fixture=read('tests/npc_scene_lifetime.cpp')
for fact in ('companion_burst','companion_gap','actual_gait','companion_teleport','companion_withdraw'):
    assert fact in fixture,fact
# A missing signed OG image may leave a fully completed leg idle.
# Replaying that already elapsed idle as another stretched leg would
# permanently enlarge the playout lag after a single dropped packet.
ordered(track,'settled_at_','void drain(','settled_at_=legs_[0].end','if(!continuous)','settled_at_={}',
        'drain(now)','const auto gap=seq-sequence_','gap>1','!count_','nominal_>minimum_leg',
        'const auto idle_since=(std::max)(settled_at_,received_)','received>idle_since',
        'duration=(std::max)(floor,duration-(received-idle_since))','if(count_==max_legs||begin+duration>horizon)')
assert 'party_loss_recovery' in fixture and 'party_loss_queued' in fixture
# Independent arithmetic oracle. The previous leg completed at 200ms;
# arrivals at 300 and 400 must return to the ordinary one-leg horizon
# instead of inheriting the gap into every later endpoint. Zero extrapolation.
def new_end(previous_receipt,received,finished,nominal,gap,active_end=None):
    begin=active_end if active_end is not None else received
    duration=min(220,nominal*min(gap,3))
    if nominal>80 and gap>1 and active_end is None and finished is not None:
        idle=max(0,received-max(finished,previous_receipt))
        duration=max(nominal,duration-idle)
    return begin+duration
assert new_end(100,300,200,100,2)==400
assert new_end(300,400,400,100,1)==500
assert new_end(100,400,200,100,3)==500
assert new_end(100,150,None,100,2,200)==400
assert new_end(0,200,None,100,3)==420 # first sample had no completed leg
assert new_end(80,240,160,80,2)==400 # legacy ON pacing unchanged
assert new_end(100,230,200,100,2)==400 # only 30ms earned idle, still bounded
print('COMPANION_NATIVE_MOTION_SOURCE_OK actual per-visual receipt clock, bounded real-pose playout, source gait and lifecycle fences; unchanged wire')
