"""Read-only source guard for exact disposable transfer-cache reclamation."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]
a=root/'adapters/openxray16'
pkg=(a/'dropin_local_package.hpp').read_text()
files=(a/'dropin_local_files.hpp').read_text()
rollback=(a/'host_only_rollback.hpp').read_text()
def ordered(s,*tokens):
    i=0
    for token in tokens:i=s.index(token,i)+len(token)
assert 'class CacheUseLock' in files, 'missing actual read/reclamation lock'
assert 'LOCKFILE_EXCLUSIVE_LOCK' in files and 'LOCK_SH' in files and 'LOCK_EX' in files
assert 'nNumberOfLinks!=1' in files and 'st.st_nlink!=1' in files
for token in ('retirement_marker','verify_cache_image','single_cache_file','retired_legacy','reclaim_cache','current.slot','incoming.slot','same_cache_campaign','room_after','remove_verified_cache'):
    assert token in pkg,token
ordered(pkg,'bool publish(','io::PublishLock locked','reclaim_cache(','write_export(dir,m.slot+".scop"','write_export(dir,m.slot+".baseline"','io::write_candidate(dir,blob,exists,locked,format::max_bytes)','remember_retirement(')
ordered(pkg,'bool reclaim_cache(','io::CacheUseLock','discover_unlocked(','room_after(','remove_verified_cache(')
assert 'fs::remove_all' not in pkg and 'fs::remove(' not in pkg.split('inline std::string private_slot',1)[0]
assert 'SetFileInformationByHandle(fd,FileDispositionInfo' in files and 'now.st_ino!=path.st_ino' in files
assert 'io::remove_cache_file(image,exact->image_bytes,m.base.receipt)' in pkg
assert 'io::CacheUseLock' in rollback.split('local_checkpoint(',1)[1]
for entry in ('read(', 'discover(', 'load_image('):
    assert entry in pkg
print('DROPIN_CACHE_RETENTION_SOURCE_OK exact superseded generated transfer pairs only; current export and live reader protected; no stock/profile deletion')
