"""Pinned source contract for the ordinary stock CSE adoption and public-ACK fence.
No native engine build/playtest is implied by this audit.
"""
from pathlib import Path
import argparse

parser = argparse.ArgumentParser()
parser.add_argument("--engine", type=Path, required=True)
args = parser.parse_args()
root = Path(__file__).resolve().parents[1]
def adapter(p): return (root / "adapters" / "openxray16" / p).read_text(encoding="utf-8")
def source(p): return (args.engine / "src" / "xrGame" / p).read_text(encoding="utf-8", errors="replace")
def ordered(text, *tokens):
    at = 0
    for tok in tokens: at = text.index(tok, at) + len(tok)

stock = source("alife_simulator_base2.cpp")
reg = stock[stock.index("void CALifeSimulatorBase::register_object("):stock.index("void CALifeSimulatorBase::unregister_object(")]
ordered(reg, "object->on_before_register()", "objects().add(object)", "graph().update(object)",
        "scheduled().add(object)", "story_objects().add", "smart_terrains().add", "groups().add",
        "setup_simulator(object)", "object->on_register()")
assert "object->on_unregister()" in stock
dyn = source("alife_dynamic_object.cpp")
assert "void CSE_ALifeDynamicObject::on_before_register() {}" in dyn
on = dyn[dyn.index("void CSE_ALifeDynamicObject::on_register()"):dyn.index("void CSE_ALifeDynamicObject::on_before_register()")]
assert "graph().level().object(object->ID, true)" in on and "clear_client_data()" in on
assert "_G.CSE_ALifeDynamicObject_on_unregister" in dyn
online = source("alife_switch_manager.cpp")
online = online[online.index("void CALifeSwitchManager::add_online("):online.index("void CALifeSwitchManager::remove_online(")]
ordered(online, "object->m_bOnline = true", "server().entity_Destroy(l_tpAbstract)", "Process_spawn", "object->add_online")
graph = source("alife_graph_registry.cpp")
ordered(graph[graph.index("void CALifeGraphRegistry::add("):], "!object->m_bOnline", "objects().add(object->ID, object)", "level().add(object)")
assert "if (!schedulable)" in source("alife_schedule_registry.cpp")
assert "if (id == INVALID_STORY_ID)" in source("alife_story_registry.cpp")
assert "if (!zone)" in source("alife_smart_terrain_registry.cpp") and "if (!group)" in source("alife_group_registry.cpp")
# Type-closed exact native transaction, no stock packet or local GO spawn.
promotion = adapter("managed_world_drop_registry.inc")
ordered(promotion, "solved.grounded", "solved.support_contact", "sim.online_distance()", "graph.vertex_id(point)",
        "owned_supply(r,e,ticket,birth)", "typeid(e)!=typeid(CSE_ALifeItem)", "ready_promoted(id)", "journal().begin(key",
        "server_.entities.extract(id)", "auto rollback=", "level.remove(&e)", "graph.remove(&e,site.game,false)", "registry.remove(id)",
        "entities.insert(std::move(original))", "e.m_bALifeControl=true", "sim.register_object(&e,true)",
        "registry.object(id,true)!=&e", "level.object(id,true)!=&e", "gate_->untrack_child", "journal().adopted(key)")
for call in ("server_.FreeID(", "server_.entity_Destroy(", ".Process_spawn(", ".net_Spawn(", ".unregister_object("):
    assert call not in promotion, call
ruck = adapter("managed_stock_ruck.hpp")
drop = ruck[ruck.index("std::optional<world_drop::Promotion> drop_first("):ruck.index("bool unlink(")]
ordered(drop, "begin_withdrawal(", "restore_withdrawal(*hold", "owned(*u.entity", "promote(*u.entity",
        "journal().owns_awaiting", "u.entity.release()", "u.local->object().setID(UINT16_MAX)", "units_.erase")
assert "remove(" not in drop and "FreeID(" not in drop
runtime = adapter("pending_inventory_native.inc")
poll = runtime[runtime.index("wd::Outcome poll_drop("):runtime.index("std::optional<DebitPlan> plan_debit(")]
ordered(poll, "same_owner_scope", "journal().pending", "poll(exact,drop_->key)", "stage!=wd::Status::applied",
        "after=view(exact)", "movement_receipt(*after,drop_->key.kind,*drop_count_before_,true)", "receipt.status!=wd::Status::applied", "journal().visible", "return receipt")
ground = adapter("ground_loot_native.inc")
visible = ground[ground.index("std::optional<std::uint32_t> confirm_promoted("):ground.index("void stock_parent_changing(")]
ordered(visible, "actual_registry.object(id,true)", "Level().Objects.net_Find(id)", "public_server(*obj)",
        "within_cm(origin,at,300)", "stock_admit(id)", "actual_visual(id,section,at)", "row->token")
assert "stock_transition(&registry,obj.ID()" in ground and "retire_pending_promotion(obj);stock_scope()" in ground
assert "managed_world_drop_blocked()" in adapter("party_rollback_runtime.inc")
assert "managed_world_drop_blocked()" in adapter("typed_stock_native.inc")
assert "world_busy())return {CaptureState::blocked" in runtime
origin = adapter("registry_origin_runtime.inc")
ordered(origin, "world_drop::journal().registry_gone(registry)", "world_drop::journal().removing(registry,local_id)")
print("MANAGED_WORLD_DROP_SOURCE_OK exact stock offline ALife promotion, ordinary online appearance, no duplicate spawn or premature receipt")
