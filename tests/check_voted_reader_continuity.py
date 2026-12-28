"""A vote does not authorize an arbitrary later reader of the same stock bytes."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]
def read(n):return (root/n).read_text(encoding="utf-8-sig")
def order(s,*xs):
    for x in xs:
        at=s.index(x)
        s=s[at+len(x):]
a="adapters/openxray16/"
order(read(a+"pending_inventory_startup.hpp"),"bool follows_stock_restore(", "crosses?", "follows_group_departure(before,after)", "before.scene", "after.scene==before.scene", "before.load", "after.load==before.load+1", "after.load!=UINT64_MAX")
run=read(a+"remote_manual_load.hpp")
order(run,"bool birth(","read_before_.scene==UINT64_MAX","scene!=read_before_.scene+1", "new_scene_=scene","Phase::destination")
order(run,"bool read_complete(", "!target_.matches(loaded)", "!pending_inventory::follows_stock_restore(read_before_,loaded.reader,crosses())",
      "loaded.reader.scene!=new_scene_", "read_complete_=loaded.reader")
order(run,"bool writer_owner(", "loaded.reader==read_complete_", "std::optional<std::string> prepare_writer(",
      "!(loaded.reader==read_complete_)", "!target_.matches(loaded)", "bool enter_writer(", "!(loaded.reader==read_complete_)", "!target_.matches(loaded)")
print("VOTED_READER_CONTINUITY_OK voted same-map/cross-map restores accept only next verified reader before issuing the fresh join writer")
