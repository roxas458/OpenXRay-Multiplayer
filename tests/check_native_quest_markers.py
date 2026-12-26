#!/usr/bin/env python3
"""Read-only pinned native marker proof + optional OV14 journal projection."""
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]
engine=Path(sys.argv[1])
def read(p): return (root/p).read_text(encoding="utf-8-sig")
device=(engine/'src/xrEngine/device.cpp').read_text()
frame=device[device.index('void CRenderDevice::ProcessFrame()'):device.index('void CRenderDevice::ProcessEvent')]
assert frame.index('FrameMove();')<frame.index('TaskScheduler->AddTask')<frame.index('TaskScheduler->Wait(processSeqParallel)')
assert 'seqParallel[pit]()' in frame
level=(engine/'src/xrGame/Level.cpp').read_text()
assert 'm_map_manager, &CMapManager::Update' in level and 'MapManager().Update();' in level
stock=(engine/'src/xrGame/map_location.cpp').read_text()
assert 'm_position_global = m_owner_se_object->draw_level_position();' in stock
assert 'm_position_global = pObject->Position();' in stock
assert 'm_cached.m_updatedFrame = Device.dwFrame;' in stock
assert 'm_cached.m_Position.set(m_position_global.x, m_position_global.z)' in stock
patch=read('tools/patch_typed_stock_metadata.py')
for s in ('m_cached.m_updatedFrame == frame-1','m_cached.m_Actuality','!m_flags.test(ePosToActor)','m_actual_time >= now','SpotEnabled() && !IsUserDefined()'):
    assert s in patch
capture=read('adapters/openxray16/native_quest_marker_capture.hpp')
assert 'OXRMP_MapLocationRows()' in capture and 'OXRMP_MapDeferredDestroy()' in capture
assert capture.index('registered==locations.end()')<capture.index('spot->ObjectID()')
for s in ('refs[spot]!=1','owner->ID!=native.object_id','owner->m_flags.test(CSE_ALifeObject::flVisibleForMap)',
          'spot->GetLevelName()!=Level().name()','owner->m_tGraphID','Level().Server->ID_to_entity',
          'spot->GetLastPosition()','!Level().ObjectSpace.GetBoundingVolume().contains(pos)',
          'key.occurrence=ordinals','phase!=row.phase','task->GetTaskState()!=eTaskStateInProgress'):
    assert s in capture
assert all(x not in capture for x in ('AddMapLocation(', 'RemoveMapLocation(', 'SetTaskState(', 'TransferInfo(', 'CalcPosition();'))
native=read('adapters/openxray16/stock_quest_native.inc')
assert native.index('capture_quest_markers(*rows,*book)')<native.index('const auto after=canonical_context()')<native.index('observe_canonical_journal(*publication')<native.index('observe_canonical_quest_markers(*publication')
core=read('core/include/oxrmp/native_quest_markers.hpp')
assert "'O','V',14" in core and 'root->phase!=QuestPhase::active' in core
assert 'b->epoch==f.ack.scope.world&&b->revision==f.revision' in core
assert 'f.sequence<=frame_->sequence' in core and 'now<received_' in core and 'current.op==nr::Op::acknowledge' in core and 'ttl_ms-frame_->age' in core and 'book==book_' in core and 'f.available&&!edition(f,book)' in core
net=read('net/src/native_quest_markers_impl.inc')
for s in ('host_role_live(peer,p,now)','r.ack_sequence!=r.acknowledged->frame.sequence',
          'source.book==journal_host.book()', 'source.book==p.observer_journal.sent',
          'source.book->epoch==ground_generation','native_guest_dialogue::same_ack(f->ack,*ack)',
          'observer_journal_mirror.view()', 'action_guest_retained(f->ack)', 'native_guest_role_mirror.view()', 'native_quest_marker_mirror.apply(*native_quest_marker_request,*retained,*f,book','probe_scene_room(peer,bytes.size())'):
    assert s in net
api=read('net/src/native_quest_markers_endpoint.inc')
assert 'native_guest_role_view(verified,local,grant,owner)' in api
assert 'dropin_journal_view(verified)' in api and 'book!=p_->journal_host.book()' in api
receive=net.split('if(e.peer!=remote||!native_quest_marker_request)return true;')[1]
assert 'dialogue_guest_ack(now)' not in receive
assert 'const auto ack=p_->dialogue_guest_ack(now)' in api
assert 'native_quest_marker_mirror.fresh(*ack,dropin_journal_view(verified)' in api
view=read('adapters/openxray16/observer_journal_display.hpp')
assert 'native_quest_markers::selected(markers_,book_,*chosen)' in view and 'if(next!=book_)markers_.reset()' in view
assert 'Host map target' in view and 'X %.1f / Z %.1f' in view
assert 'position_.reset()' in view and 'native_quest_markers::follows(markers_->ack,*role)' in view
assert 'role->scope.actor_sequence>position->sequence' in view
assert 'map_guidance(body.position[0],body.position[2],body.yaw,marker->x_cm,marker->z_cm)' in view
assert 'm straight' in view
math=read('adapters/openxray16/observer_journal_view.hpp')
assert 'std::atan2(dx,dz)-double(yaw)*rad' in math and 'std::hypot(dx,dz)*.01' in math

viewer=read('adapters/openxray16/static_surface_native.inc')
assert 'if(!owner||!installed||!source_.link)' in viewer and 'quest_marker_frame();' in viewer
fixture=read('tests/native_quest_markers.cpp')
for phrase in ('mirror.apply(ack,later_grant,frame,book,1200)', '!mirror.fresh(later_grant,book,29,1201)', 'mirror.fresh(later_ack,book,29,2699)', '!mirror.apply(ack,later_grant,frame,book,1199)', '!mirror.fresh(later_ack,book,29,1301)'):
    assert phrase in fixture
assert 'check_native_quest_markers.py' in read('tools/check_managed_sources.py')
assert 'native_quest_markers_codec' in read('tests/observer_control.cmake')
print('NATIVE_QUEST_MARKERS_SOURCE_OK actual completed stock map cache, canonical quest identity/revision, role ACK, bounded read-only J target')
