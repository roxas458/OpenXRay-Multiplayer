#!/usr/bin/env python3
"""Source assertions for real host-collision pending bodies, no synthetic lease."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
src=(r/'adapters/openxray16/remote_native_pending_body.hpp').read_text()
for required in [
 'OXRMP_CHECKPOINT_NATIVE_PENDING_LINK_PRESENT','class AuthenticatedPendingBodies final',
 'endpoint.checkpoint_native_guest_requests()','bank.source(request)','endpoint.checkpoint_native_pending_links()',
 'endpoint.prepare_checkpoint_native_link(request,writer,true)','link.socket.same(request.link_lifetime())',
 'remote_member_continuity::matched_offer','remote_native_owner_startup::inspect(endpoint,listener',
 'Device.Paused()','IsMainMenuActive()','&endpoint!=authority.endpoint','story->ID!=0',
 'sim.objects().object(story->ID,true)!=story','Level().Objects.net_Find(story->ID)!=actor',
 'dynamic_walk::nearby_spawn','Body::at_host(*spawn,story->m_tClassID)','dynamic_walk::host_allows',
 'reserved.add(*spawn)','book_.sync(scope,verified,create','book_.lease(link.offer.token)',
 'endpoint.arm_checkpoint_native_pending_control','endpoint.checkpoint_native_pending_control_current',
 'owner_thread_','Device.dwFrame','book_.observe(*lease','same_lifetime']:
    assert required in src,required
for forbidden in ['std::getenv','setenv(','approve_checkpoint_native_guest','native_guest_seed::Nomination',
                  'observer_control::Lease(','new CActor','acquire_managed','personal::Store','publish_native_guest_actor']:
    assert forbidden not in src,forbidden
pending=(r/'adapters/openxray16/pending_resident_actor.hpp').read_text()
assert 'AuthenticatedPendingBodies authenticated_pending_' in pending
assert 'void clear_authenticated_pending()' in pending and 'prepare_authenticated(' in pending
runtime=(r/'adapters/openxray16/runtime_impl.hpp').read_text()
assert 'host_transfer().visit_native_owner' in runtime and 'pending_residents().prepare_authenticated' in runtime
assert 'if(!prepared)' in runtime and 'clear_authenticated_pending();' in runtime
print('REMOTE_NATIVE_PENDING_BODY_SOURCE_OK real host stock collision and Book-issued exact pending lease, no role/feedback bypass')
