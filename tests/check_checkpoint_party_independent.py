#!/usr/bin/env python3
"""Source regression: live independent signed OG rows survive missing OY NPCs."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
read=lambda p:(r/p).read_text()
def ordered(text,*needles):
    at=0
    for needle in needles:
        found=text.find(needle,at);assert found>=0,needle
        at=found+len(needle)
api=read('net/include/oxrmp/endpoint.hpp')
endpoint=read('net/src/checkpoint_native_party_endpoint.inc')
scene=read('adapters/openxray16/remote_npc_display.hpp')
assert 'checkpoint_native_party_view(const native_guest_role::LocalSource&)const' in api
ordered(endpoint,'Endpoint::checkpoint_native_party_view','checkpoint_native_guest_receipt()',
        'checkpoint_scene_guest_open(now)','owner.same(owner)','local.party_subscription','local.party_mirror.fresh(now)',
        'party->names->proposal==local.party_subscription->proposal','party->names->nickname==local.party_subscription->nickname',
        'native_player_names::follows(local.party_subscription->ack,party->names->ack)',
        'remote_live_scene::follows_grant(role,local.acknowledged->grant)')
assert 'scene_mirror' not in endpoint.split('Endpoint::checkpoint_native_party_view',1)[1]
withdraw=scene.split('void withdraw_remote_world()',1)[1].split('void withdraw_remote_party()',1)[0]
for world in ('pool_.clear()','host_={}','deaths_.clear()','corpses_.clear()','ground_.clear()','world_props_.clear()',
              'remote_snapshot_sequence_=0','roster_required_=true','roster_.reset()'):
    assert world in withdraw,world
assert 'companions_.clear()' not in withdraw and 'remote_party_.reset()' not in withdraw
ordered(scene,'void withdraw_remote_party()','companions_.clear()','remote_party_.reset()',
        'void refresh_remote_party','checkpoint_native_party_view(owner)','void show_remote_party_only','withdraw_remote_world()','refresh_remote_party(peer,owner,installed.grant,now)',
        'update_companions(remote_party_->poses','remote_rows_frame_=Device.dwFrame')
update=scene.split('bool update_remote(',1)[1].split('registered_remote_rows(',1)[0]
ordered(update,'remote_scene_owner(peer,offer,owner,installed)','request_checkpoint_native_scene(owner)',
        'if(!image)','show_remote_party_only(peer,owner,installed,now)','return true;','valid_remote_image(*image')
recheck=scene.split('registered_remote_rows(',1)[1].split('void update(const Endpoint& peer',1)[0]
ordered(recheck,'remote_scene_owner(peer,offer,owner,installed)','remote_snapshot_sequence_','checkpoint_native_scene_view(owner)',
        'withdraw_remote_world()','checkpoint_native_party_view(owner)','same_remote_party','withdraw_remote_party()',
        'collect_registered_rows()','!remote_snapshot_sequence_&&!rows->empty()','party_only_rows(*rows)')
fixture=read('tests/checkpoint_transfer_enet.cpp')
ordered(fixture,'=="--og-independent"','!reader.checkpoint_native_scene_view(source_local)',
        'request_checkpoint_native_party(source_local','publish_checkpoint_native_party(true,{},',
        'reader.checkpoint_native_party_view(source_local)!=nullptr',
        'party->poses->frame.rows.empty()','!reader.checkpoint_native_scene_view(source_local)',
        'local_actor.retire();CHECK(!reader.checkpoint_native_party_view(source_local))')
print('CHECKPOINT_PARTY_INDEPENDENT_SOURCE_OK exact signed OG peers remain visible on independent OY loss; world rows withdrawn and registered native pointers rechecked')
