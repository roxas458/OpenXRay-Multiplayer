"""Ground pickup: select the exact host-ray item or one unique eligible source."""
from itertools import permutations
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]
src=(root/'adapters/openxray16/ground_loot_native.inc').read_text(encoding="utf-8-sig")
fn=src.split('std::optional<pickup::Key> begin_pickup(',1)[1].split('std::optional<pickup::Key> begin_box_pickup(',1)[0]
def ordered(s,*tokens):
    i=0
    for t in tokens:i=s.index(t,i)+len(t)
ordered(fn,"actor.cam_FirstEye()->Direction()","eye.direction.mul(1.f/len)","Level().ObjectSpace.RayPick(eye.origin,eye.direction,3.f,collide::rqtBoth",
        "!std::isfinite(direct.range)||direct.range<0.f||direct.range>3.f","direct.O&&smart_cast<CInventoryItem*>(direct.O)","direct_item=direct.O",
        "if(direct_item&&obj!=direct_item)continue;", "auto* kit=smart_cast<CInventoryItem*>(obj)",
        "ordinary_weapon_source(*obj,*kit,at):ordinary_ammo_source(*obj,*kit,at)","ordinary_jacket_source(*obj,*kit,at,this_outfit)",
        "ordinary_echo_source(*obj,*kit,at)","ordinary_medusa_source(*obj,*kit,at)",
        "public_server(*obj)","e->m_story_id!=INVALID_STORY_ID","exact_cop_food","geom::visible",
        "if(selected||list.net_Find(obj->ID())!=obj)return {};","selected=obj;entity=e;position=at;chosen_weapon=this_weapon;",
        "if(!selected||!entity)return {};","weapon_preflight(*chosen_weapon)","source->first!=entity||!(source->second==*chosen_weapon)||checked!=position",
        "source.weapon=weapon?chosen_weapon","source.ammo=ammo?chosen_weapon","pickup::journal().begin","selected->DestroyObject()")
stock=(Path(sys.argv[1])/'src/xrCDB/xr_collide_defs.h').read_text(encoding='utf-8-sig')
ordered(stock,'struct rq_result','IGameObject* O;','float range;')
# Role/world geometry and class/graph/stock/placement rules determine eligible.
# Check the selection policy independently of order, source family or profile.
def pick(eligible,aimed,registered):
    chosen=None
    for obj in eligible:
        if aimed is not None and obj!=aimed:continue
        if chosen is not None or obj not in registered:return None
        chosen=obj
    return chosen
for rows in permutations(('left','front','right')):
    assert pick(rows,'front',set(rows))=='front'
    assert pick(rows,None,set(rows)) is None
    assert pick(rows,'quest-item',set(rows)) is None
assert pick(['bread'],'quest-item',{'bread'}) is None       # never take an off-target item
assert pick(['ammo'],None,{'ammo'})=='ammo'                 # unique cone fallback
assert pick(['ammo'],'ammo',set()) is None                  # replaced registry identity
assert pick(['ammo','ammo'],'ammo',{'ammo'}) is None        # duplicated local pointer
print('DIRECT_NATIVE_GROUND_PICK_SOURCE_OK exact ordinary stock supplies or gear, no protected-target substitution, preflight before debit')
