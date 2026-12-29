"""Read-only real ground custody remains independent from bounded presentation."""
from pathlib import Path
a=Path(__file__).resolve().parents[1]/'adapters/openxray16'
def ordered(s,*tokens):
    start=0
    for token in tokens:start=s.index(token,start)+len(token)
ground=(a/'ground_loot_native.inc').read_text()
tracking=(a/'ground_loot_tracking.hpp').read_text()
ordered(tracking,'std::size_t size()const noexcept','nearest_fair(','std::sort(centers.begin()','std::unique(centers.begin()','const double bound','excluded.begin()','queue.size()==limit','queue.insert(pos,key)','queue.size()>limit','while(rows.size()<limit)','for(std::size_t n=0;n<ranked.size()','std::find(rows.begin(),rows.end()','rows.push_back(queue[i++].second)')
room=ground[ground.index('bool projection_room_possible('):ground.index('bool ready_promoted(')]
ordered(room,'s.items.size()<ground_loot::max_drops','s.stock_births.begin()','entry.first!=id','bool make_projection_room','s.items.binding(entry.first)','recent_current(s,row->local,now)','row->token<victim->token','gone(victim->local)','bool remember_promoted','s.public_items.get(id)','life->birth.alive()','row->token,life->birth,now+std::chrono::seconds(3)')
for forbidden in ['DestroyObject','ID_to_entity','entity_Destroy','FreeID','register_object','H_SetParent','GE_']:
    assert forbidden not in room
ready=ground[ground.index('bool ready_promoted('):ground.index('bool exact_antirad(')]
assert 'projection_room_possible(s,id)' in ready and 's.stock_births.size()<' not in ready
drop=ground[ground.index('std::optional<std::uint32_t> confirm_promoted('):ground.index('namespace pickup=')]
ordered(drop,'actual_registry.object(id,true)','public_server(*obj)','actual(id,section,at)','make_projection_room(id)','stock_admit(id)','actual_visual(id,section,at)','remember_promoted(id)','row->token')
pickup=ground[ground.index('std::optional<pickup::Key> begin_pickup('):ground.index('CSE_ALifeItem* box_item(')]
ordered(pickup,'geom::visible','if(selected||list.net_Find(obj->ID())!=obj)return {};','if(!selected||!entity)return {};','make_projection_room(selected->ID())','stock_admit(selected->ID())','actual_visual','pickup::journal().begin','selected->DestroyObject()')
scan=ground[ground.index('void discover_stock('):ground.index('void clear()')]
ordered(scan,'protected_count','limit=ground_loot::max_drops-protected_count','s.recent.begin()','recent_current(s,id,now)','candidates.begin()','pins.emplace_back','std::sort(pins.rbegin()','nearest_fair(candidates,centers,limit-selected.size(),radius,selected)','gone(id)','stock_admit(id)')
assert 'state().stock_births.erase(id);state().recent.erase(id)' in ground and 's.stock_births.clear();s.recent.clear()' in ground
print('GROUND_PROJECTION_ADMISSION_SOURCE_OK dense scene visual budget never implies item stock loss; actual drops retain short exact priority; fair bounded relevance')

# Rendering interpolates exact same actual visible host drop and never its
# stock custody/pickup coordinates. Unknown visual destroys old track.
core=(a.parents[1]/'core/include/oxrmp/native_ground_scene.hpp').read_text()
display=(a/'native_ground_display.hpp').read_text()
assert 'class VisualTrack final' in core, 'ground items still snap to each actual host sample'
for fact in ('row.token','row.section','row.visual->model','corpse_pose::blend_rotation','if(!valid(row)||!row.visual)','from_.reset()'):
    assert fact in core,fact
assert 'e.track.accept(row,now)' in display and 'e.track.sample(now)' in display
assert 'if(!row.visual)continue;' in display and 'if(!seen.count(it->first))it=entries_.erase(it)' in display
print('GROUND_VISUAL_CADENCE_SOURCE_OK')

# The exact current host ground mesh is also a read-only hover label. A
# nearer unlabeled body/prop/ground model must mask the old name; no
# through-wall label and no local stock pickup authority is created.
scene=(a/'remote_npc_display.hpp').read_text()
choose=scene.split('void choose_npc_name(')[1].split('std::uint64_t last_reported_')[0]
ordered(choose,'aimed_item_section_=0','pick_render_mesh','closest=*t;aimed=nullptr;item_section=0','ground_loot::allowed(section)','test(host_.mesh.get()','world_props_.registered','ground_.registered_targets','RayPick(eye,direction,closest+.01f,collide::rqtStatic','aimed_item_section_=item_section;aimed_frame_=Device.dwFrame')
assert 'if(!names||!poses)return;' not in choose
assert 'native_ground_scene_view' in scene and 'registered_targets' in display
label=scene.split('void draw_npc_name(')[1].split('void draw_census_status(')[0]
ordered(label,'aimed_frame_!=Device.dwFrame','aimed_item_section_','ground_loot::local_section','pSettings->line_exist(section,"inv_name")','StringTable().translate','dialogue_view::label','dialogue_view::for_font')
assert 'SendHit(' not in choose and 'DestroyObject(' not in choose and 'send_native_guest_action' not in choose
print('NATIVE_GROUND_HOVER_SOURCE_OK actual exact visible detached mesh label, occlusion, no mutation')

# The host and current private companion body are different native visual
# identity domains. A role label comes only from exact current scene row,
# not an NPC ID or an unrelated legacy player roster/nickname.
ordered(choose,'host_view,const std::optional<observer_scene::Frame>& companion_view','pick_render_mesh','closest=*t;aimed=nullptr;item_section=0;player_role=PlayerRole::none','test(host_.mesh.get()','host_view->actor.model==host_.model','companion_view->rows','r.visual==id&&r.model==e.model','PlayerRole::companion','RayPick(eye,direction,closest+.01f,collide::rqtStatic','aimed_player_=player_role')
assert 'identities()' not in choose and 'peer_name(' not in choose
assert 'peer.npc_host_view(verified),\n            peer.observer_scene_view(verified)' in scene
ordered(choose,'RayPick(eye,direction,closest+.01f,collide::rqtStatic','player_name(player_visual,player_model)','aimed_player_=player_role');assert 'return peer.native_player_name(verified,player_visual,player_model);' in scene;assert 'if(!name.empty()&&!player_role_name.empty())role_line=player_role_name' in label
assert 'aimed_player_==PlayerRole::host' in label and 'PlayerRole::companion' in label
print('NATIVE_PLAYER_HOVER_SOURCE_OK exact current host and companion body role, no invented nickname/faction')
