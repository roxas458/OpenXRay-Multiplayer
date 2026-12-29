"""Read-only regression for exact per-recipient native corpse and scene relevance."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
def read(p): return (r/p).read_text()
def ordered(text,*needles):
    at=-1
    for needle in needles: at=text.index(needle,at+1)
core=read('core/include/oxrmp/corpse_pose.hpp')
host=read('adapters/openxray16/campaign_native.hpp')
capture=read('adapters/openxray16/corpse_capture_native.hpp')
transport=read('net/src/corpse_scene_impl.inc')
ep=read('net/src/npc_scene_endpoint.inc')
feedback=read('net/src/observer_control_endpoint.inc')
scene=read('adapters/openxray16/remote_npc_display.hpp')
inventory=read('adapters/openxray16/prepared_guest_scene_rows.hpp')
wire=core[core.index('struct Page{'):core.index('struct Received{')]
assert 'p.total<=max_rows' in wire and 'max_rows=4,max_bones=64' in core
assert 'max_source_rows=source_per_recipient*bootstrap::max_guests' in core
rank=core[core.index('source_ids('):core.index('// No settled result')]
assert 'for(const auto& center:interests)' in rank and 'source_per_recipient' in rank and 'result.size()>max_source_rows' in rank
assert 'recipient_rows(' in rank and 'distance_cm2' in rank and 'max_rows' in rank
assert 'contains_exact_source(' in rank and 'std::lower_bound' in rank and '*found==row' in rank
assert 'actual.size()>max_source_rows' in core
assert 'observed_corpses.size()<corpse_pose::max_rows' not in host
ordered(host,'corpse_pose::sleeping_shell(*obj)','corpse_candidates.emplace','census.commit(complete','if(corpse_scan){','native::corpse_scene_interests()','corpse_pose::source_ids(','objects.net_Find(candidate.local)','corpse_pose::observe(*obj,','corpse_settled.observe')
assert 'GetGlobalTransformDynamic' in capture and 'sleeping_shell(object)' in capture
interest=transport[transport.index('corpse_interest('):transport.index('bool flush_corpse_scene')]
ordered(interest,'observer_lease_current','native_guest_visual_current','identity->body','companion_input::valid','observed_body','observed_body_at')
ordered(feedback,'observer_control_active(lease)','observed_body=body','observed_body_at=now','send_bytes(')
flush=transport[transport.index('bool flush_corpse_scene'):]
ordered(flush,'corpse_grant!=permit->key.serial','corpse_floor=corpse_sequence','corpse_image->sequence<=p.corpse_floor','corpse_pose::recipient_rows','!corpse_pose::contains_exact_source(corpse_image->rows,p.corpse_pending->rows)','corpse_wire_sequence','corpse_pose::Page','send_bytes(')
assert 'corpse_pending_source' in flush and 'corpse_last' in flush
assert 'corpse_pending->rows!=rows' not in flush and 'now-p.corpse_started>=std::chrono::milliseconds(600)' in flush
assert 'now-corpse_observed>=std::chrono::milliseconds(400)){abandon_corpse_pending(p)' in flush
assert 'now-p_->corpse_observed>=std::chrono::milliseconds(400)' in ep and ep.count('p_->abandon_corpse_pending(entry.second)')==2
assert 'p.corpse_ranked_source!=corpse_image->sequence' in flush and '*p.corpse_center!=*center' in flush
assert 'actual.size()>corpse_pose::max_source_rows' in ep and 'campaign.agent(r.id)' in ep and 'agent->life!=AgentLife::dead' in ep
assert 'max_native_living=64' in inventory and 'max_legacy_living=32' in inventory
assert 'guest_actor::scene_rows::max_native_living' in scene and 'guest_frontend::native_context(&Level())' in scene
# Capture exact native context before the owner mutates the old spatial set.
# Looking it up after ground/prop insertions incorrectly drops the native
# living NPC budget to legacy 32 during genuine scene changes.
update=scene[scene.index('void update(const Endpoint& peer'):];living=scene.split('void update_living(')[1].split('bool present_camera_basis(')[0]
ordered(update,'const bool native_scene_budget=','guest_frontend::native_context(&Level())','if(!bind(peer,verified))return','observe_lifecycle(','render_schedule_.frame(Device.dwFrame)','for(const auto lane:order)','update_living(rows,received,actions.get(),combat,shots,creature_cycles,cycle_age_ms,now,created,native_scene_budget)')
assert 'ground_.update(' in update and 'world_props_.update(' in update
ordered(living,'if(native_scene_budget)','living_limit=guest_actor::scene_rows::max_native_living;');assert 'native_context(' not in living
assert 'static_assert(sr::max_rows>=' in scene and 'created>=2' in scene
fixture=read('tests/corpse_scene_enet.cpp')
assert 'recipient_rows(' in fixture and 'source_ids(' in fixture and 'distant_peer.corpse_scene_view' in fixture
assert 'contains_exact_source(crowded,near_rows)' in fixture and 'contains_exact_source(changed_source,near_rows)' in fixture
print('CORPSE_RECIPIENT_SCENE_SOURCE_OK actual complete host sleeping corpse candidates, bounded per-recipient stock poses, immutable four-row wire and exact spatial budget')

# Model identity is not proof of successful native renderer creation.
# If local asset lookup was temporarily unavailable, continue only bounded
# retries for the same current actual model/palette, never a fallback mesh.
assert 'Clock::time_point retry_at{}' in scene, 'missing bounded model retry state'
host_mesh=scene.split('void update_host(')[1].split('void update_companions(')[0]
ordered(host_mesh,'if(host_.model!=h.model&&host_.model)host_={}','if(host_.model!=h.model)host_.model=h.model','!host_.mesh&&created<2&&now>=host_.retry_at','host_.retry_at=now+std::chrono::seconds(2)','npc_scene::host_model(models_.get(h.model))')
companions=scene.split('void update_companions(')[1].split('void update_corpses(')[0]
ordered(companions,'if(e.model!=row.model&&e.model)e={}','if(e.model!=row.model)e.model=row.model','!e.mesh&&created<2&&now>=e.retry_at','e.retry_at=now+std::chrono::seconds(2)','npc_scene::host_model(models_.get(row.model))')
corpse=scene.split('void update_corpses(')[1].split('void update_deaths(')[0]
ordered(corpse,'if(!entry.pose||!corpse_pose::same_rig_layout(*entry.pose,row))','entry={};entry.pose=row',
        'else if(!(*entry.pose==row))','entry.pose=row','entry.mesh&&!entry.mesh->refresh(row)',
        'entry.mesh.reset();entry.retry_at=now+std::chrono::seconds(2)','continue;',
        'if(entry.mesh||created>=2||now<entry.retry_at)continue','entry.retry_at=now+std::chrono::seconds(2)','models_.get(row.model)')
mesh=scene.split('class CorpseMesh final:')[1].split('class Scene final')[0]
ordered(mesh,'bool place(','ready_=false','root_matrix(row,root)','retained?pose_.refresh(*k,row):pose_.bind(*k,row)',
        'spatial_unregister();return false','k->CalculateBones(TRUE)','!pose_.verify(row)',
        'renderable.xform=root','ground_render::place_bounds','&&spatial.node_ptr','if(!ready_)spatial_unregister()',
        '(void)place(row,false)','bool refresh(','ready_&&place(row,true)')
assert 'if(!image){corpses_.clear();return;}' in corpse and 'if(!seen.count(it->first))it=corpses_.erase(it)' in corpse
layout=read('core/include/oxrmp/corpse_pose.hpp').split('inline bool same_rig_layout(')[1].split('using Position=')[0]
assert 'valid(a)&&valid(b)' in layout and 'a.id,a.model,a.rig,a.visible,a.bones,a.root' in layout
fixture=read('tests/corpse_scene_enet.cpp')
assert 'same_rig_layout(a,moved)' in fixture and '!cp::same_rig_layout(a,changed_rig)' in fixture and '!cp::same_rig_layout(a,changed_mask)' in fixture
life=scene.split('void observe_lifecycle(')[1].split('void update_host(')[0]
ordered(life,'npc_life_.observe(row.id,LifePhase::corpse)',
        'row.kind!=visual_overlay::Kind::death||!current_life(row.id,LifePhase::dying)',
        'pool_.find(row.id)','prior->second.model!=row.model','!prior->second.mesh',
        'if(target.mesh)continue','prior->second.mesh->hide()','target={};target.model=row.model',
        'target.mesh=std::move(prior->second.mesh)','retire(pool_,LifePhase::living)')
assert 'target.visual_clip=' not in life, 'reuse must not bypass exact clip/phase proof'
dying=scene.split('void update_deaths(')[1].split('void update_living(')[0]
ordered(dying,'if(e.mesh&&e.visual_clip!=row.clip)','mesh->supports_remote_death(row,*phase)',
        'else e.mesh.reset()','if(e.mesh)e.mesh->place')
ordered(dying,'if(e.model!=row.model)','e.model=row.model','!e.mesh&&created<2&&now>=e.retry_at','e.retry_at=now+std::chrono::seconds(2)','mesh->supports(row)')
ordered(living,'auto& e=pool_[r.id]','if(e.model!=r.model)','e.model=r.model','if(!e.mesh&&created<2&&now>=e.retry_at)','e.retry_at=now+std::chrono::seconds(2)','models_.get(r.model)')
print('NATIVE_NPC_ASSET_RETRY_SOURCE_OK actual scoped model and palette retries, limited per-frame budget')
