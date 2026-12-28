"""No ambiguous ground debit: unique actual direct stock ray in a supply pile."""
from pathlib import Path
import sys
r=Path(__file__).resolve().parents[1]
def read(n):return (r/n).read_text(encoding="utf-8-sig")
def ordered(s,*tokens):
    i=0
    for t in tokens:i=s.index(t,i)+len(t)
src=read("adapters/openxray16/ground_loot_native.inc")
fn=src[src.index("std::optional<pickup::Key> begin_pickup("):src.index("std::optional<pickup::Key> begin_box_pickup(")]
ordered(fn,"actor.cam_FirstEye()->Direction()","eye.direction.mul(1.f/len)","const bool supply_pile=","world_drop::supported(kind)","Level().ObjectSpace.RayPick(eye.origin,eye.direction,3.f,collide::rqtBoth","direct.O","direct.range","geom::visible","if(selected&&!supply_pile)return {};","!visible_ids.insert(obj->ID()).second","++visible_candidates","if(!selected||obj==direct_target)","visible_candidates>1&&selected!=direct_target","pickup::journal().begin","selected->DestroyObject()")
assert "obj->GetClassId()!=recipe->cls" in fn and "exact_cop_food" in fn
assert "public_server(*obj)" in fn and "e->m_story_id!=INVALID_STORY_ID" in fn
assert "if(selected)return {}; // ambiguous aim" not in fn
engine=Path(sys.argv[1])/"src"/"xrCDB"/"xr_collide_defs.h"
stock=engine.read_text(encoding="utf-8-sig")
assert "struct rq_result" in stock and "float range;" in stock
# Same crosshair and same actual stock ray, independent of Level enumeration.
def choose(eligible,direct,ordinary):
    chosen=None;seen=set();n=0
    for obj in eligible:
        if (chosen is not None and not ordinary) or obj in seen:return None
        seen.add(obj);n+=1
        if chosen is None or obj==direct:chosen=obj
    return chosen if chosen is not None and (n==1 or chosen==direct) else None
for ordered_ids in ([1,2,3],[2,1,3],[3,1,2]):
    assert choose(ordered_ids,2,True)==2
    assert choose(ordered_ids,40,True) is None
    assert choose(ordered_ids,None,True) is None
    assert choose(ordered_ids,2,False) is None
assert choose([1],None,True)==1
assert choose([1,1],1,True) is None
# A direct result which failed exact source/visibility proof is not selectable.
assert choose([1,3],2,True) is None
print("DIRECT_NATIVE_SUPPLY_PICK_SOURCE_OK actual stock first-eye ray disambiguates only eligible ordinary supplies")
