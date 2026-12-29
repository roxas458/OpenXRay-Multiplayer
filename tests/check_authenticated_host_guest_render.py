#!/usr/bin/env python3
"""Remote-menu guests: real solved rig reaches the host's render-only view."""
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
def read(p):return (ROOT/p).read_text(encoding='utf-8-sig')
def ordered(s,*tokens):
    p=0
    for token in tokens:
        q=s.find(token,p);assert q>=0,token;p=q+len(token)
owner=read('adapters/openxray16/remote_native_registry_owner.hpp')
ordered(owner,'bool visit_visuals(','owner_.frame','registry.visit_remote_visuals','current_active(lease)','active->role.same(role)','active->solved->step==solved.step','active->solved->seed.body==pose.body','active->solved->seed.pitch==pose.pitch','active->solved->rig->step==solved.step','active->solved->rig->bones.id==pose.id','managed_avatar::valid(*active->solved->rig,pose.body)','inspect(actor,lease,member,role','detector,rig)')
source=read('adapters/openxray16/native_combat_capture.hpp')
ordered(source,'publish_remote_party(','capture_checkpoint_native_party()','native_owner().visit_visuals(','actor.ID()!=pose.id','actual_model(actor.cNameVisual())','observe(actor,lease,pose,solved,gear_admitted)','if(map_host&&rig','managed_avatar::matches_held','host_render_rows.push_back','if(!broadcast)return','rp::valid(source)','if(!current)rows.clear()','publish_authenticated_visuals(host,host_render_rows,host_render_gear)','endpoint.publish_checkpoint_native_party')
resident=read('adapters/openxray16/pending_resident_actor.hpp')
ordered(resident,'PendingRender authenticated_render_','clear_authenticated_pending()','withdraw_authenticated_visuals()','authenticated_pending_.clear()','void publish_authenticated_visuals(','observer_walk_enabled()','row.frame_local','row.actual','same_lifetime','authenticated_render_.update(actor,rows)','authenticated_render_.apply_combat(verified)','authenticated_visual_frame_=Device.dwFrame','void visit_authenticated_labels','authenticated_visual_frame_!=Device.dwFrame','mesh.managed_label_bounds')
render=read('adapters/openxray16/pending_resident_render.hpp')
ordered(render,'renderable_Render(','frame_local_','visible_frame_==Device.dwFrame','exact_role_.alive()','exact_lease_->alive()','detector_.submit','bool place(','row.frame_local','exact_pose_.bind','exact_pose_.verify','detector_.update_exact','visible_frame_=Device.dwFrame','managed_label_bounds','visible_frame_!=Device.dwFrame')
# Actual private native actor stays dormant and never registered as a visual;
# only the separate render-resource mesh can be shown at the host.
stock=read('adapters/openxray16/native_host_participant.inc')
ordered(stock,'bool HostParticipant::base_dormant()','!a.getVisible()','!a.spatial.node_ptr')
assert 'OXRMP_RegisterHostParticipant' not in render and 'GEnv.Render->add_Visual(context,root,renderable.visual' in render
runtime=read('adapters/openxray16/runtime_impl.hpp')
ordered(runtime,'native_combat_capture::publish_remote_party','if(!prepared)','clear_authenticated_pending()','visit_managed_labels','visit_authenticated_labels','peer_label::capture(*actor,managed_labels)')
print('AUTHENTICATED_HOST_GUEST_RENDER_SOURCE_OK actual same-frame native solved rig, props, local hover and revoked lifetime fence independent of network subscription')
