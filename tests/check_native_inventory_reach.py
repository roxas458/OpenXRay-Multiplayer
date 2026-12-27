"""Source regression for independent native item reach and canonical drop placement."""
from pathlib import Path
import argparse
r=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser()
p.add_argument('--engine',type=Path,required=True)
a=p.parse_args()
def read(path):return (r/path).read_text()
def ordered(s,*tokens):
    i=0
    for t in tokens:
        at=s.find(t,i);assert at>=0,t;i=at+len(t)
src='adapters/openxray16/'
placement=read(src+'managed_world_drop_registry.inc')
origin=placement[placement.index('managed_interaction_origin(Row& r)'):placement.index('bool managed_pickup_origin(')]
ordered(origin,'r.managed->solved','&Level()!=scope_.scene','Level().Server!=&server_','solved.grounded',
        'solved.support_contact','solved.step!=solved.body_step','r.participant->actor_->Position()','g_actor->Position()',
        'solved.body.position','sim.graph().actor()','local->owner!=sim.graph().actor()','story_foot.distance_to_sqr(host)>1.f',
        'point.distance_to_sqr(from_wire)>.0004f','GetBoundingVolume().contains(point)','WorldInteractionOrigin{point,story_foot}')
assert 'point.distance_to_sqr(host)' not in origin and 'online_distance()' not in origin and 'graph.vertex_id' not in origin
pick=placement[placement.index('bool managed_pickup_origin('):placement.index('managed_drop_site(Row& r)')]
assert 'return managed_interaction_origin(r).has_value()' in pick and 'online_distance()' not in pick
drop=placement[placement.index('managed_drop_site(Row& r)'):placement.index('promote_drop(Row& r')]
ordered(drop,'managed_interaction_origin(r)','get_level_graph','get_game_graph','get_cross_table',
        'point.distance_to(origin->canonical_host)+1.f>=sim.online_distance()','graph.valid_vertex_position(point)',
        'graph.vertex_id(point)','graph.inside(node,point)','cross.vertex(node)','game.vertex(g)->level_id()','WorldDropSite')
assert 'point.distance_to_sqr(host)' not in placement
bind=read(src+'managed_ruck_registry.inc')
ordered(bind,'const auto drop_owner=','managed_body_current','verified_managed_motion_scope','acknowledged_motion','complete_supply_scene',
        'bind_managed_world_drop','managed_drop_site(*row)','drop_first(state,kind','bind_managed_world_pickup',
        'managed_pickup_origin(*row)','bag.can_pickup(state','ground_native::begin_box_pickup','ground_native::begin_pickup',
        'pickup_bag().same(key.bag)','ground_native::poll_pickup','bag.grant_removed_supply','bind_managed_npc_handoff','managed_drop_site(*row)')
handler=read(src+'managed_medkit_registry.inc')
ordered(handler,'bool managed_echo_ready','managed_pickup_origin(*r)','bool managed_medusa_ready','managed_pickup_origin(*r)',
        'bool managed_echo_drop_ready','managed_drop_site(*r)')
ground=read(src+'ground_loot_native.inc')
ordered(ground,'begin_pickup(CActor&','actor.cam_FirstEye()','eye.foot=eye.origin=actor.Position()',
        'geom::in_range(eye,obj->Position())','geom::visible','selected->DestroyObject()',
        'box_offer(CActor&','eye.foot=eye.origin=actor.Position()','geom::in_range(eye,box->Position())','geom::visible','begin_box_pickup(CActor&','offer->same(*prior)','item->DestroyObject()')
reach=read(src+'pending_observer_reach.hpp')
assert 'reach_metres=2.f' in reach and 'eye.foot.distance_to_sqr(target_foot)<=reach_metres*reach_metres' in reach
stock=(a.engine/'src/xrGame/alife_dynamic_object.cpp').read_text()
ordered(stock,'void CSE_ALifeDynamicObject::try_switch_online()', 'alife().graph().actor()->o_Position.distance_to(o_Position) > alife().online_distance()', 'alife().switch_online(this)')
print('NATIVE_INVENTORY_REACH_SOURCE_OK own solved guest reach, actual loaded native object, and separate stock online-radius/navgraph drop proof; no arbitrary host three-metre tether')
