#!/usr/bin/env python3
"""Read-only pinned source audit of the actual native Lua party area query."""
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]
pin=Path(sys.argv[1]) if len(sys.argv)>1 else root/'engines/openxray16'
level=(pin/'src/xrGame/level_script.cpp').read_text(encoding='utf-8-sig')
stock=(pin/'src/xrGame/script_game_object.cpp').read_text(encoding='utf-8-sig')
patch=(root/'tools/patch_openxray.py').read_text()
runtime=(root/'adapters/openxray16/runtime_impl.hpp').read_text()
source=(root/'adapters/openxray16/managed_shelter_native.hpp').read_text()
helper=(root/'modding/oxrmp_party_conditions.script').read_text()
assert 'module(luaState, "level")' in level and 'def("get_target_obj", &g_get_target_obj)' in level
assert 'return (space_restrictor->inside(sphere));' in stock and 'return (inside(position, EPS_L));' in stock
assert 'coop_files[level_script]=lua_source' in patch and 'oxrmp_party_restrictor_status' in patch
assert 'return managed_shelter_native::party_restrictor_status(id)' in runtime
query=source[source.index('inline int party_restrictor_status('):source.index('inline int original_surge_party_active(')]
assert 'OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE' in query
assert 'def("oxrmp_party_restrictor_status", +[](double id)' in patch
assert 'party_restrictor_status(double id)' in runtime and 'party_restrictor_status(double id)' in query
assert query.index('!std::isfinite(id)||id<1||id>=UINT16_MAX||std::floor(id)!=id') < query.index('static_cast<u16>(id)')

assert 'native::is_host()' in query and 'native::shared_campaign()' in query and 'native::session_ready()' in query
assert 'Level().Objects.net_Find(0)!=g_actor' in query and 'campaign_actions_blocked()' in query
assert 'owned(*target)' in query and 'owned(*exact)' in query
assert 'story_point.P=story->Position()' in query and 'guest_point.P=guest.Position()' in query
assert 'target->inside(story_point)' in query and 'exact->inside(guest_point)' in query
assert 'visit_single_managed_party' in query and 'visit_managed_attention' not in query and 'visit_managed_sensory_party' not in query and 'lease.alive()' in query
assert '*point!=pose.body.position' in query and 'pose.body==solved.body' in query
assert 'same_vec(story->Position(),story_point.P)' in query and 'if(!current||result<0' in query
assert 'result=story_inside&&guest_inside?1:0' in query and '(void)id;return -1' in query
assert not any(x in query for x in ('TransferInfo(', 'SetTaskState(', 'GE_HIT', 'GE_OWNERSHIP', 'g_actor =', 'lua_call('))
# Do not call a first-candidate visitor without proving that this is the
# exact only possible remote party actor. Pending network sockets count too.
registry=(root/'adapters/openxray16/native_guest_registry.hpp').read_text()
sole=registry[registry.index('template<class Visitor>bool visit_single_managed_party('):registry.index('bool managed_projectile_ready(')]
assert 'staging_' in sole and 'prepared_clients_exact()' in sole and '++count!=1' in sole
assert 'row->lease.same_lifetime(expected)' in sole and 'endpoint_.native_guest_only_party_member(expected)' in sole
assert 'visit_managed_attention' in sole and 'visited&&current&&exact()' in sole
host=(root/'adapters/openxray16/native_guest_host_runtime.hpp').read_text()
assert 'peers_.size()!=1' in host and 'registry->visit_single_managed_party(lease' in host
role=(root/'net/src/native_guest_role_endpoint.inc').read_text()
only=role[role.index('bool Endpoint::native_guest_only_party_member('):role.index('bool Endpoint::request_native_guest_role(')]
assert '!p_->members.empty()' in only and 'p_->probes.size()!=1' in only
assert 'p_->host->peerCount' in only and 'ENET_PEER_STATE_DISCONNECTED' in only and 'ENET_PEER_STATE_CONNECTED' in only
assert 'native_guest_role_current(lease)' in only and 'lease.same_lifetime' in only

assert 'level.oxrmp_party_restrictor_status(restrictor_id)' in helper and 'return inside == true' in helper
assert '"unavailable"' in helper and 'db.actor' not in helper
print('PARTY_LUA_API_SOURCE_OK exact local host and admitted native guest stock restrictor geometry; no script mutation')
