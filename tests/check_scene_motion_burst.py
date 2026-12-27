"""Read-only regression for the native detached scene's interpolation clock."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
track=(r/'core/include/oxrmp/scene_motion.hpp').read_text()
view=(r/'adapters/openxray16/remote_npc_display.hpp').read_text()
accept=track[track.index('bool accept('):track.index('Pose sample(')]
assert 'received_' in track and 'now<received_' in accept and 'now-received_' in accept
# A distinct newer image of the same actual target extends network order,
# not the renderer's in-progress blend clock or gait.
repeat=accept[accept.index('same_pose(to_,next)'):accept.index('const auto prev=')]
assert 'received_=now' in repeat and 'sequence_=seq' in repeat and 'return true' in repeat
assert 'at_=now' not in repeat and 'moving_=' not in repeat and 'blend_=' not in repeat
assert 'cadence_' in accept and 'spacing>=.04f' in accept and 'spacing<=.32f' in accept
assert 'distance_sq(prev,next)' in accept and 'next.metres[0]-from_.metres[0]' in accept
assert 'row.moving&&e.pose.moving(now)' not in view
assert 'host_.pose.accept(shot->sequence,h,shot->received,now,shot->nominal)' in view and 'shown->moving,shown->direction' in view
assert 'camera_track_={}' in view and 'companions_.clear()' in view and 'link_.same(live)' in view
assert 'if(!shot){host_={};return;}' in view and 'if(!image){companions_.clear();return;}' in view
fixture=(r/'tests/npc_scene_lifetime.cpp').read_text()
assert 'burst' in fixture and 'heartbeat' in fixture
# Single transient reliable ACK enqueue failure is not a new lifetime. A
# fresh retained role may stay neutral; no fake ACK or input is admitted.
ticket=(r/'adapters/openxray16/static_surface_ticket.hpp').read_text()
owner=(r/'adapters/openxray16/persistent_guest_owner.inc').read_text()
ack=ticket[ticket.index('enum class NativeAckProgress'):ticket.index('bool subscribe_native_dialogue(')]
assert 'NativeAckProgress::pending' in ack and 'NativeAckProgress::lost' in ack and 'NativeAckProgress::accepted' in ack
assert 'native_guest_motion::exact_scope' in ack and 'actual->sequence==installed.sequence' in ack and 'actual->solved==installed.solved' in ack
assert ack.index('binding_still_current()')<ack.index('socket_->acknowledge_native_guest_role(')<ack.index('NativeAckProgress::pending')
assert 'socket_->poll()' not in ack and '!current()' not in ack and 'socket_->poll()' not in ack
managed=owner[owner.index('bool managed_frame('):owner.index('void release_managed(')]
assert managed.index('managed_current_=false')<managed.index('NativeAckProgress::pending')<managed.index('managed_current_=true')
assert 'if(ack==Ticket::NativeAckProgress::pending)return context(&level_)' in managed
assert 'if(!role)return managed_role_?reject()' in managed
assert 'return managed()&&solved_current_' in owner and 'return own&&motion_receipt()' in owner
fixture=(r/'tests/persistent_guest_owner.py').read_text()
assert 'p.link->ack_pressure=true' in fixture and 'owner.motion_receipt()->role.sequence==p.link->role_sequence' in fixture
print('SCENE_MOTION_BURST_SOURCE_OK actual target continuity, independent receipt/blend clock, no idle glide/rewind, source lifetime unchanged')
