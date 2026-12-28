"""Static regression: a partial, bounded import is quota only, never a package."""
from pathlib import Path
src=(Path(__file__).resolve().parents[1]/"adapters/openxray16/remote_checkpoint_import.hpp").read_text()
stages=src.split("interrupted_import_bytes(",1)[1].split("inline bool room(",1)[0]
for guard in ('extension()!=".writing"', 'cache_detail::private_directory(stage,false)',
              'base=="campaign.id"', 'base=="lineage.claim"', 'base=="candidate.bin"',
              'dropin_local::owned_stem(', 'packed_max+sizeof(checkpoint_file::Header)',
              'filename()!="payload"', 'single_cache_file(', 'size>cap'):
    assert guard in stages,guard
for forbidden in ("io::read(", "io::write(", "fs::remove", "io::equal_bytes(", "fs::rename"):
    assert forbidden not in stages,forbidden
room=src.split("inline bool room(",1)[1].split("class Attempt",1)[0]
for guard in ('++stages>1', 'interrupted_import_bytes(', '++entries>7', 'size>root_capacity-used', 'used+=size'):
    assert guard in room,guard
print("REMOTE_IMPORT_INTERRUPTED_QUOTA_SOURCE_OK counts bounded stale stages without reuse or deletion")
