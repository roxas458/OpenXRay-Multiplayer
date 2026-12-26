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
update=scene[scene.index('void update(const Endpoint& peer'):];ordered(update,'const bool native_scene_budget=','guest_frontend::native_context(&Level())','if(!bind(peer,verified))return','observe_lifecycle(','ground_.update(','world_props_.update(','if(native_scene_budget)','living_limit=guest_actor::scene_rows::max_native_living;')
assert 'static_assert(sr::max_rows>=' in scene and 'created>=2' in scene
fixture=read('tests/corpse_scene_enet.cpp')
assert 'recipient_rows(' in fixture and 'source_ids(' in fixture and 'distant_peer.corpse_scene_view' in fixture
assert 'contains_exact_source(crowded,near_rows)' in fixture and 'contains_exact_source(changed_source,near_rows)' in fixture
print('CORPSE_RECIPIENT_SCENE_SOURCE_OK actual complete host sleeping corpse candidates, bounded per-recipient stock poses, immutable four-row wire and exact spatial budget')
