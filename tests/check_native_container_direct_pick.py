"""Static regression: host selects the aimed loot source but rechecks custody."""
from pathlib import Path
src=(Path(__file__).resolve().parents[1]/"adapters/openxray16/ground_loot_native.inc").read_text()
offer=src.split("std::optional<BoxOffer> box_offer(CActor& actor,bool include_corpses) noexcept{",1)[1].split("std::optional<pickup::Key> begin_box_pickup",1)[0]
take=src.split("std::optional<pickup::Key> begin_box_pickup(CActor& actor",1)[-1]
def ordered(s,*tokens):
    start=0
    for token in tokens:
        start=s.index(token,start)+len(token)
ordered(offer,"eye.origin=actor.Position()", "actor.cam_FirstEye()->Direction()", "eye.direction.mul(1.f/len)",
        "const IGameObject* aimed_source=nullptr", "if(include_corpses)", "Level().ObjectSpace.RayPick(eye.origin,eye.direction,3.f,collide::rqtBoth,direct,&actor)",
        "std::isfinite(direct.range)", "direct.range>=0.f&&direct.range<=3.f",
        "smart_cast<CInventoryBox*>(direct.O)", "aimed_source=direct.O", "smart_cast<CAI_Stalker*>(direct.O)", "!npc->g_Alive()", "aimed_source=direct.O",
        "list.o_get_by_iterator(n)", "if(aimed_source&&world_object!=aimed_source)continue;",
        "corpse_ruck_anchor(*npc)", "geom::visible", "corpse_loot_offer(*npc,*native)", "if(corpse||selected)return {};",
        "ordinary_box(*box)", "geom::visible", "if(selected||corpse)return {};", "selected->m_items.empty()",
        "box_child(*selected,*container,*obj)", "local_children!=ids", "alife_children!=ids")
# The second selection must see the exact previously offered source and children;
# receiving peers cannot supply an entity ID to force the host pick.
ordered(take,"box_offer(actor,prior!=nullptr)", "!offer->same(*prior)", "Level().Objects.net_Find(selected->id)",
        "item->spawn_time()!=selected->spawned", "entity->ID_Parent!=", "box_item(*box,*container,*item,*recipe)!=entity",
        "pickup::journal().begin_box", "item->DestroyObject()", "pickup::journal().server_returned")
print("DIRECT_NATIVE_CONTAINER_PICK_SOURCE_OK host ray narrows candidate only; roster and debit rechecked")
