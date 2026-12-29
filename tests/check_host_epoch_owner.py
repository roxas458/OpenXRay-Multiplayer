#!/usr/bin/env python3
"""Monotonic local host process epochs: no remote or wall-clock authority."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]; a=r/'adapters/openxray16'
def order(s,*xs):
    n=0
    for x in xs:n=s.index(x,n)+len(x)
h=(a/'host_epoch_owner.hpp').read_text()
order(h,'struct Scope','party_profile::World','std::string manifest','bool valid(', 'seeded(s.transfer)','marker(s.transfer)','private_directory(', 'host-epochs-v1','class Owner','CacheUseLock','std::optional<std::uint64_t> prior_floor','discover_unlocked','verify_cache_image','remote_common_archive::decode','recorded_floor','std::unique_ptr<Owner> acquire','CacheUseLock','prior_floor','recorded_floor','bool issue_initial','floor_','issue(','std::optional<std::uint64_t> reserve','!verified_history_','std::max','issue(')
assert 'FlushFileBuffers' in h and 'io::write(root_,name,record)' in h and 'fs::remove(' not in h
b=(a/'bridge.cpp').read_text()
order(b,'bool connection_present()','bool prepare_host_connection_epoch','if(endpoint','native_menu_host_requested','next<=epoch','epoch=next-1')
p=(a/'party_rollback_runtime.inc').read_text(encoding='utf-8-sig')
order(p,'bool prepare_menu_host_epoch','menu_host_package_requested()','loaded_lineage.kind','native::connection_present()','private_loaded.current','host_epoch::Owner::acquire','has_history()','host_epoch_owner->reserve(native::connection_epoch())','native::prepare_host_connection_epoch')
order(p,'std::optional<dropin_lineage::Payload> local_lineage_for_write','loaded_lineage.kind==dropin_lineage::Kind::marked','host_epoch_current','remote_host_campaign::create','dropin_local::claim','host_epoch::Owner::acquire','issue_initial','dropin_lineage::encode(*id)')
order(p,'bool publish_local()','host_epoch_current','dropin_local::publish')
run=(a/'runtime_impl.hpp').read_text()
order(run,'void shutdown(', 'native::stop();','release_menu_host_epoch()','void frame(', 'prepare_menu_host_epoch','native::tick(diagnostic, level')
assert 'host_epoch_owner.hpp' in (r/'tools/patch_openxray.py').read_text()
# The first durable issue is part of the one-use lineage claim itself.
# Neither an interrupted immutable-record write nor failed exclusive owner
# acquisition may convert an unmarked playable world into an unusable
# marked campaign with no actual native epoch or completed loaded reader.
order(p,'remote_host_campaign::create','std::unique_ptr<host_epoch::Owner> provisional','dropin_lineage::bind(loaded_lineage,allocated->campaign,true','if(!dropin_local::claim','host_epoch::Owner::acquire','issue_initial','witness_initial_host_connection_epoch','return true;','if(!id){report_save_gate("lineage/private claim or durable epoch");return {};}','host_epoch_owner=std::move(provisional)','host_package_directory()!=allocated->transfer','dropin_lineage::encode(*id)')
lineage=(a/'dropin_lineage.hpp').read_text()
order(lineage,'template<class Claim>','!enroll||!claim())return {}','loaded={Kind::marked,configured}')
# A cold host must accept every transfer directory still within the export
# writer's entry budget, but decode at most the allowed number of labels.
scan=h[h.index('unsigned visited',h.index('prior_floor()')):h.index('const auto archive=',h.index('prior_floor()'))]
order(scan,'++visited>dropin_local::max_cache_entries','extension()!=".baseline"','owned_stem','++labels>dropin_local::max_exports','single_cache_file','format::decode','m->base.epoch')
print('HOST_EPOCH_OWNER_SOURCE_OK actual protected campaign, exclusive owner and durable monotone local native epoch, no replay floor weakening')
