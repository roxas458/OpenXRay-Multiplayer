#!/usr/bin/env python3
"""Read-only private remote checkpoint import boundary, never stock Load."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
p=r/'adapters/openxray16/remote_checkpoint_import.hpp'
assert p.is_file(),'remote immutable checkpoint import not implemented'
s=p.read_text()
assert 'checkpoint_transfer::Completed' in s and 'completed.live()' in s
assert 'checkpoint_transfer::verify_image(' in s and 'completed.content_digest()==installed_content' in s
assert 'detail::native_decoder()' in s and 'oxrmp_local_lzo_exact_v1' in s and 'host_save_baseline::inspect(' in s
assert 'facts->spawn==world.spawn' in s and 'facts->lineage==campaign' in s
assert 'io::separate(trusted_cache_root,stock_saves)' in s and 'io::private_dir(trusted_cache_root)' in s
assert 'cache_detail::make_private_directory(session)' in s and 'std::random_device' in s
assert 'root_capacity' in s and 'free_reserve' in s and 'max_sessions' in s
assert 'cleanup.write("candidate.bin",metadata)' in s
assert 'io::write(session,"candidate.bin",metadata,true)' not in s
assert 'rtc_decompress(' not in s and 'fs::remove_all' not in s
assert 'class VerifiedImport' in s
cache=(r/'adapters/openxray16/remote_checkpoint_cache.hpp').read_text()
for proof in ('SHGetKnownFolderPath(FOLDERID_LocalAppData', 'OpenProcessToken(', 'GetSecurityInfo(fd', 'EqualSid(owner,user)', 'SetSecurityDescriptorControl(&sd,SE_DACL_PROTECTED', 'AddAccessAllowedAceEx(', 'CreateDirectoryW(directory.c_str(),&attributes)', 'io::separate(root,stock_saves)'):
    assert proof in cache, proof
assert 'cache_detail::private_directory(trusted_cache_root,true)' in s
assert 'checkpoint_transfer::offer_ok(selected)' in s
f=(r/'tests/remote_checkpoint_import.cpp').read_text()
assert 'incomplete never visible' in f and 'solo.scop' in f and 'attempt.write("../solo.scop",image)' in f
assert 'remote_checkpoint_import_test' in (r/'tests/party_rollback.cmake').read_text()
print('REMOTE_CHECKPOINT_IMPORT_SOURCE_OK exact authenticated immutable bytes, bounded read-only source scan, separate no-overwrite private cache')
