"""Static regression: the destination reader must belong to this party's actual departure."""
from pathlib import Path
root = Path(__file__).resolve().parents[1]
def text(file): return (root / file).read_text(encoding="utf-8-sig")
def ordered(s, tokens):
    for token in tokens:
        at=s.index(token)
        s=s[at+len(token):]
a = "adapters/openxray16/"
ordered(text(a+"pending_inventory_startup.hpp"), ["bool follows_group_departure(", "before.scene", "before.scene!=UINT64_MAX",
        "after.scene==before.scene+1", "before.load", "before.load!=UINT64_MAX", "after.load==before.load+1"])
owner=text(a+"menu_host_route.hpp")
ordered(owner, ["bool group_reader_current(", "if(group_)return pending_inventory::follows_group_departure(group_->source_reader().reader,actual)",
        "if(remote_)", "remote_->source().world", "follows_group_departure({source.scene_birth,source.stock_load},actual)", "return true;",
        "bool same_loaded(", "resident_inventory::same_checkpoint(f.key,key())", "group_reader_current(f.reader)"])
ordered(owner, ["bool current(", "loaded_&&same_loaded(f)&&f.reader==loaded_->reader", "group_current()"])
ordered(owner, ["bool loaded(", "!same_loaded(f)", "graph!=proof_.target.graph||node!=proof_.target.node", "!group_current()",
        "remote_->loaded_first", "carry_dormant_arrival_first", "loaded_=f;phase_=Phase::loaded"])
# Source of these ordinals is the actual CLevel birth and the stock successful load.
ordered(text(a+"private_route_run.hpp"), ["class SceneLife", "next_==UINT64_MAX", "current_={scene,++next_}", "target_=current_", "std::uint64_t serial("])
ordered(text(a+"party_rollback_runtime.inc"), ["ReaderWorld native_reader_world()", "private_route_native::scene_serial(scene)", "managed_scripted_emission::native_load_serial()"])
print("GROUP_TRAVEL_READER_OK ordinary and first-enrollment parties both require the actual next stock load, not just matching checkpoint bytes")
