"""Check canonical stock client ownership without treating IClient as xrClientData."""
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]
engine=Path(sys.argv[1]) if len(sys.argv)>1 else root/'engines/openxray16'
net=(engine/'src/xrNetServer/NET_Server.h').read_text(encoding='utf-8-sig',errors='strict')
server=(engine/'src/xrGame/xrServer.h').read_text(encoding='utf-8-sig',errors='strict')
assert 'IClient* GetServerClient() const' in net
assert 'class xrClientData : public IClient' in server and 'CSE_Abstract* owner;' in server
assert 'xrClientData* ID_to_client(ClientID ID' in server
p=root/'adapters/openxray16'
expected={
 'managed_sleep_story_native.hpp':('entity->owner!=local||entity->owner->owner!=entity',),
 'party_rollback_runtime.inc':('story->owner!=local||story->owner->owner!=story','story->owner==local&&story->owner->owner==story'),
 'private_route_native.inc':('story->owner!=local||story->owner->owner!=story',),
 'cop_medusa_script.hpp':('entity->owner!=host||entity->owner->owner!=entity',),
 'host_ruck_transfer_source.inc':('actor->owner!=local||actor->owner->owner!=actor',),
 'remote_native_pending_body.hpp':('story->owner==local&&story->owner->owner==story',),
 'remote_native_registry_owner.hpp':('story->owner!=local||story->owner->owner!=story','return Anchor{server,story,story->owner};'),
 'stock_gadget_native.hpp':('parent->owner!=&source->local','parent->owner->owner!=parent'),
 'managed_projectile_native.hpp':('story->owner!=&source->local||story->owner->owner!=story',),
}
for f, checks in expected.items():
 s=(p/f).read_text(encoding='utf-8-sig'); assert all(c in s for c in checks),f
 assert 'GetServerClient()->owner' not in s and 'source->local.owner' not in s,f
print('STOCK_CLIENT_OWNER_TYPE_OK checked base/derived stock pointer identity and exact reverse ownership')

# Inside oxrmp namespaces, unqualified Game() is the protocol enum, not
# the stock global game_cl_GameState accessor (MSVC C2228).
assert 'IC game_cl_GameState& Game()' in (engine/'src/xrGame/Level.h').read_text(encoding='utf-8-sig')
assert '::Game().getTeamSection(a.g_Team())' in (p/'native_host_resources.inc').read_text(encoding='utf-8-sig')
assert '::Game().SendPickUpEvent(g_actor->ID(),source->id)' in (p/'stock_quest_pickup_native.inc').read_text(encoding='utf-8-sig')
