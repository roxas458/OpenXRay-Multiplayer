#!/usr/bin/env python3
"""Read-only verification of the explicit native menu-host package owner path."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]
menu=(root/'adapters/openxray16/menu_session.inc').read_text()
assert 'bool native_menu_host_requested()' in menu, 'ordinary Host menu cannot claim a local package'
provision=(root/'adapters/openxray16/remote_host_campaign.hpp').read_text()
for expected in ['FOLDERID_LocalAppData','OXRMP-Host-Private-v1','campaign-','BCryptGenRandom',
                 'cache_detail::private_directory','cache_detail::make_private_directory','campaign.scope',
                 'dropin_local::seeded','io::separate','dropin_local::format::id']:
    assert expected in provision,expected
assert 'std::getenv' not in provision and 'candidate.bin' not in provision
runtime=(root/'adapters/openxray16/party_rollback_runtime.inc').read_text()
assert 'bool host_package_requested()' in runtime and 'host_package_directory()' in runtime
assert 'remote_host_campaign::create(' in runtime and 'loaded_lineage.kind!=dropin_lineage::Kind::unmarked' in runtime
assert 'remote_host_campaign::resolve(' in runtime and 'loaded_lineage.kind==dropin_lineage::Kind::marked' in runtime
assert 'first=may_enroll&&bind()&&host_context().valid()' in runtime
assert 'if(!owner_epoch||!host_package_requested()' in runtime
assert 'CallOfPripyatMode?dropin_lineage::inspect' in runtime
assert 'bool requires_loaded_roster(' in runtime and 'loaded_registry_bad=impl::loaded_lineage.kind==dropin_lineage::Kind::marked&&!exact_registry' in runtime
assert 'if(!r.package||!host_package_requested()' in runtime
assert 'if(host_package_requested()&&native::is_host())' in runtime
assert 'party_rollback::requires_loaded_roster(source.begin(),source.length())' in (root/'tools/patch_save_world_witness.py').read_text()
assert 'party_rollback::menu_host_package_requested()' in (root/'tools/patch_registry_origin.py').read_text()
# Legacy local fixture gates remain exact, no use of remote credential as
# gameplay proof or synthetic inventory state.
bridge=(root/'adapters/openxray16/bridge.cpp').read_text()
assert 'dropin_local::opt_in()&&address=="127.0.0.1"' in bridge
pending=(root/'adapters/openxray16/pending_inventory_native.inc').read_text()
assert 'managed_enrollment_ready(binding,lease' in pending and 'owner.alive()' in pending
print('MENU_HOST_PACKAGE_SOURCE_OK opted-in native stock writer, current-user campaign directory and exact marked lineage; no gameplay elevation')
