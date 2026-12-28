"""Known interrupted immutable export stages are usage only, not authority."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
a=r/"adapters/openxray16"
p=(a/"dropin_local_package.hpp").read_text()
io=(a/"dropin_local_files.hpp").read_text()
def ordered(s,*tokens):
    for token in tokens:
        at=s.index(token)
        s=s[at+len(token):]
ordered(p,'export_stage_cap(', 'rfind(".writing")', 'suffix', 'owned_stem(', 'retired')
ordered(p,'bool write_export(', 'locked.owns(dir)', 'data.size()>*cap', 'attempt<16', 'fs::symlink_status(stage,ec)',
        'fs::file_type::not_found', 'io::write_staged(dir,generated,stage,data,false)', 'interrupted_stage_bytes(stage,*cap)')
ordered(p,'CacheUsage> cache_usage(', 'export_stage_cap(', 'interrupted_stage_bytes(', 'u.bytes+=*partial',
        'if(ext!=".scop"')
ordered(p,'bool write_retirement(', 'publisher.owns(dir)', 'write_export(dir,m.slot+".retired"', 'retirement_marker(file)')
ordered(p,'bool publish(', 'io::PublishLock locked', 'reclaim_cache(', 'write_export(dir,m.slot+".scop"', 'write_export(dir,m.slot+".baseline"',
        'write_candidate(dir,blob,exists,locked,format::max_bytes)', 'remember_retirement(dir,*old,m,locked)')
ordered(io,'interrupted_stage_bytes(', 'private_dir(stage)', 'directory_iterator(stage)', '++entries>1', 'filename()!="payload"',
        'ordinary(item.path(),false)', 'fs::hard_link_count(item.path())!=1', 'size>cap', 'return size')
body=io.split("interrupted_stage_bytes(",1)[1].split("bool interrupted_candidate_stage(",1)[0]
for forbidden in ("read(", "write(", "remove(", "rename(", "ofstream"):
    assert forbidden not in body,forbidden
print("IMMUTABLE_EXPORT_RESTART_SOURCE_OK exact locked no-clobber retries, stale bytes counted and never trusted")
