#!/usr/bin/env python3
"""Pinned direct first-speaker read patterns; exact own native relation/custody only."""
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]
engine=Path(sys.argv[1]) if len(sys.argv)>1 else root/'engines/openxray16'
stock=(engine/'src/xrGame/script_game_object_inventory_owner.cpp').read_text()
assert 'return pInventoryOwner->CharacterInfo().Community().id().c_str();' in stock
stock3=(engine/'src/xrGame/script_game_object_script3.cpp').read_text()
assert '.def("character_community", &CScriptGameObject::CharacterCommunity)' in stock3
stock2=(engine/'src/xrGame/script_game_object_script2.cpp').read_text()
assert '(&CScriptGameObject::GetObjectByName)' in stock2
stockobj=(engine/'src/xrGame/script_game_object3.cpp').read_text()
assert 'l_tpInventoryOwner->inventory().GetItemFromInventory(caObjectName)' in stockobj
assert 'const TIItemContainer& l_list = m_all;' in (engine/'src/xrGame/Inventory.cpp').read_text()
shape=(root/'adapters/openxray16/stock_script_shape_lua.hpp').read_text()
assert 'std::optional<CommunityTest> community_test' in shape, 'missing exact first-speaker native faction condition'
assert 'detail::matches(scratch.vm,*actual,"return a:character_community()"+op+literal)' in shape
assert 'detail::matches(scratch.vm,*actual,"return "+literal+op+"a:character_community()")' in shape
assert 'valid_community_id(id)' in shape and 'predicate.community_test=CommunityTest{id,equals}' in shape
assert 'predicate.absent=k' in shape and '"return "+object+" == nil"' in shape
native=(root/'adapters/openxray16/typed_stock_native.inc').read_text()
start=native.index('std::optional<std::string> managed_member_community(')
end=native.index('std::optional<Contact> contact(',start)
reader=native[start:end]
for proof in ('managed_host_participant','host.actor==g_actor','host.actor!=s.actor','host.inventory_owner!=s.info_owner','host.entity->ID!=s.native_actor','host.entity->owner!=s.native_owner','Level().Server->ID_to_entity(s.native_actor)!=host.entity','managed_relation::source(*host.entity)','managed_relation::matches(*host.inventory_owner,*seed)','community.index()!=seed->community','community.id()','valid_community_id'):
    assert proof in reader,proof
assert 'community.index()<0' in reader and 'CHARACTER_COMMUNITY::OXRMP_IndexCount()' in reader
assert 'const auto community=managed_member_community(*host)' in native
assert 'community!=managed_member_community(*check)' in native
assert 'community!=p.terminal.member_community' in native
assert 'community_matches(v->member_community' in native
assert 'community_matches(terminal.member_community' in native
assert 'community_read(*checked->community_test,community)' in native
assert 'if(!member||!verified_supply_bag(stamped))return {};' in native
assert 'return member->count(*checked->absent)==0;' in native
assert 'p.absent||p.community_test' in native
assert 'p.absent||p.community_test' in (root/'adapters/openxray16/personal_currency_native.inc').read_text()
print('STOCK_MEMBER_PREDICATES_SOURCE_OK exact bound read shapes, own CSE/native faction, complete absent custody and stale transaction denial')
