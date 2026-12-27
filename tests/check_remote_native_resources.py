#!/usr/bin/env python3
"""Actual stock participant and excluded private bag pre-admission."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
A=r/'adapters/openxray16'
p=(A/'remote_prepared_ruck.hpp').read_text()
for w in ['custody.origin==Origin::pristine_first','if(custody.restored)return {}','personal::managed_armed_starter()',
          'custody.restored->expected_revision','custody.restored->state','stock.wounds.reset()','stock.metabolism.reset()',
          'stock.psy_health_bits.reset()','stock.survival.reset()']:
    assert w in p,w
assert '.join(' not in p and '.seal_checkpoint(' not in p and '.update(' not in p
s=(A/'native_guest_registry.hpp').read_text()
for w in ['RemotePrepared','host_participant_requested()','host_resources_requested()',
          'prepare_remote_member','retire_remote_prepared','remote_stock_ready','remote_pending_mode_',
          'remote_prepared->bag','sync_participant(h)','checkpoint_native_pending_feedback_current']:
    assert w in s,w
n=(A/'remote_prepared_ruck_registry.inc').read_text()
for w in ['remote_prepared_ruck::plan','participant->actor_witness()','controller_resource_witness()',
          'resources_intact()','std::make_unique<managed_supply::StockRuck>','bag->prepare','bag->link',
          'assign_supply','remove_supply','complete_supply_scene','remote_prepared_ruck::inventory_only',
          'SetfHealth','set_health','managed_admission_preflight','bag.unlink']:
    assert w in n,w
for forbidden in ['Store::','seal_checkpoint(','activate_body(','claim_managed(','approve_checkpoint_native_guest(', 'publish_native_guest_role(']:
    assert forbidden not in n,forbidden
g=(A/'native_guest_game_host.hpp').read_text()
assert 'capture_authenticated(' in g and 'checkpoint_native_pending_feedback_current' in g
o=(A/'remote_native_registry_owner.hpp').read_text()
assert 'native_guest_game_host::capture_authenticated' in o
assert 'OXRMP_CHECKPOINT_NATIVE_ROLE_TRANSPORT_PRESENT' in s and 'endpoint_.publish_guest_actor(*proof)' in s
print('REMOTE_NATIVE_RESOURCES_SOURCE_OK real stock participant resources, excluded private returning/transient first bag and exact native clock/actor evidence, no role or durable mint')

assert 'managed_checkpoint_state(custody.restored->state)' in p
assert 'if(stock.native_worn){stock.outfit=0;stock.hand=0;stock.native_worn.reset();}' in p
assert 'bag->prepare(remote_prepared_ruck::inventory_only(prepared->plan))' in n
assert 'equipped_plan->state==worn' in (r/'tests/remote_native_owner_startup.cpp').read_text()
