"""Exact native OP11 expanded box provider/UI source regression; no build/game."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
a=r/'adapters/openxray16'
def ordered(txt,*tokens):
    i=0
    for token in tokens:
        i=txt.index(token,i)+len(token)
journal=(a/'managed_world_drop.hpp').read_text()
ordered(journal,'bool moved_box{}','movement_receipt(const personal::State& after','bool drop,bool box=false','(box&&(drop||!box_supported(kind)))',
        'if(drop?before!=now+1u:now!=before+1u)','result.moved_kind=kind','result.moved_before','result.moved_drop=drop','result.moved_box=box')
runtime=(a/'pending_inventory_native.inc').read_text()
ordered(runtime,'begin_pickup(const guest_story::Scope& exact','box&&(!wd::box_supported(kind)||!box_available(exact))',
        'begin(exact,*before,kind,box)','bool(key->box)!=box','pickup_=*key','poll_pickup(const guest_story::Scope& exact',
        'poll(exact,key,*current)','status!=wd::Status::applied','after=view(exact)','*after==*expected',
        'movement_receipt(*after,key.kind,wd::count_kind(before,key.kind),false,bool(key.box))','journal().credited','return receipt')
handler=(a/'managed_medkit_registry.inc').read_text()
ordered(handler,'managed_expanded_box_mask(const guest_story::Scope& exact)','managed_world_box_available(exact)','managed_extended_supply_mask(exact)','NativeSupply::private_recipe(native_guest_action::extended_kinds[n])','return mask',
        'world_drop_outcome(', 'if(result.moved_box)','result.moved_drop||kind>=na::extended_kinds.size()',
        'native_box_code=na::expanded_box_code(na::expanded_box_action(kind))','native_box_before=result.moved_before','native_extended_code=na::extended_code',
        'else if(result.moved_box)return {na::Status::recovery}','return value;')
ordered(handler,'if(r->managed->action_receipt)','set_native_guest_expanded_boxes_host(lease,r->managed->action_receipt->status==na::Status::recovery',
        'if(r->managed->drop_pending)','verified_managed_motion_scope','acknowledged_motion','poll_managed_world_drop(*admitted)',
        'if(outcome.status==na::Status::pending)return','managed_medkit_inventory(*r)','complete.extended.counts==outcome.extended.counts',
        'complete.native_box_code=outcome.native_box_code','complete.native_box_before=outcome.native_box_before','box_matches','na::valid(complete)','box_pending!=outcome.native_box_code',
        'outcome.status==na::Status::recovery','managed_world_postcondition_fault','set_native_guest_expanded_boxes_host',
        'r->managed->drop_pending=false','box_pending=0','complete_native_guest_action(lease,outcome)')
ordered(handler,'set_native_guest_expanded_boxes_host(lease,managed_expanded_box_mask(exact_scope))','handle_native_guest_action(lease','accepted.lease().same_lifetime(lease)',
        'accepted.live(managed_action_now())','verified_managed_motion_scope','acknowledged_motion','managed_world_drop_blocked()','nr::follows(req.scope,ack->scope)',
        'const bool expanded_box=na::expanded_box_verb(verb)','managed_expanded_box_mask(*admitted)&na::expanded_box_bit(verb)',
        'na::extended_kinds[na::expanded_box_index(verb)]','extended&&!na::extended_drop(verb)','const bool box=na::box_verb(verb)||expanded_box',
        'managed_world_box_available(*admitted)','begin_managed_box_pickup(*admitted,kind)','begin_managed_world_pickup(*admitted,kind)','drop_pending=outcome.status==na::Status::pending','box_pending=expanded_box&&row->managed->drop_pending?na::expanded_box_code(verb):0','if(outcome.status==na::Status::applied)','managed_world_postcondition_fault(*admitted,owner)')
panel=(a/'managed_action_panel.hpp').read_text()
ordered(panel,'box_held_','cycle_held_=consume_held_=box_held_=jacket_held_=jacket_drop_held_=echo_held_=echo_drop_held_=echo_active_held_=medusa_held_=medusa_belt_held_=jacket_active_held_=weapon_pickup_held_=weapon_cycle_held_=ammo_pickup_held_=weapon_mode_held_=false','view_->extended_mask|view_->consume_mask|view_->box_mask','cycle_extended(bool down)',
        'view_->extended_mask|view_->consume_mask|view_->box_mask','extended_key(bool drop,bool down)','consume_key(bool down)','expanded_box_key(bool down)',
        'if(!down){box_held_=false;return;}if(box_held_)return;box_held_=true','expanded_box_action(selected_)','allowed(verb)&&!queued_')
view=(a/'static_surface_native.inc').read_text()
ordered(view,'SDL_SCANCODE_C||key==SDL_SCANCODE_Z||key==SDL_SCANCODE_L||key==SDL_SCANCODE_O||key==SDL_SCANCODE_Q',
        'motion_receipt()||dialogue_.active()','cycle_extended(down)','SDL_SCANCODE_Q)managed_actions_.expanded_box_key(down)',
        'extended_key(key==SDL_SCANCODE_Z,down)','Verb::take_box_medkit','Verb::take_box_bandage')
display=(a/'managed_action_display.hpp').read_text()
ordered(display,'native_box_code==na::expanded_box_code(*verb)','Taken from box','native_extended_code==na::extended_code(*verb)','view->box_mask',
        'Q: take from nearby box')
print('NATIVE_EXPANDED_BOX_ACTIVATION_SOURCE_OK exact OP11 box count vs ground, full owner readback/recovery, separate C/Q edge and receipt')
