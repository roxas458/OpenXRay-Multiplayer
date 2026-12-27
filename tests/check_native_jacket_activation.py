"""Read-only actual owner jacket pickup activation and explicit passive receipt."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
def read(n):return (r/n).read_text()
def ordered(s,*tokens):
    start=0
    for token in tokens:
        at=s.find(token,start);assert at>=0,token
        start=at+len(token)
reg=read('adapters/openxray16/managed_medkit_registry.inc')
ordered(reg,'known_supply_outcome','!count.jacket_known','outcome.jacket_known=true;outcome.jacket_carried=count.jacket_carried','managed_world_jacket_available(exact)','managed_jacket_ready','managed_action_context()','managed_world_drop_blocked','verified_managed_motion_scope','acknowledged_motion','role_life.mark().same(owner)','medkit.active','managed_medkit_inventory','!state->outfit','count_kind(*state,personal::Kind::jacket)','managed_carry_units(*state)<personal::capacity','managed_world_jacket_available(exact)','world_drop_outcome','value.jacket_known=result.jacket_known','moved_kind==personal::Kind::jacket','!result.jacket_known','if(result.moved_drop)','value.native_jacket_drop=true','result.moved_before!=0','!result.jacket_carried','value.native_jacket_pickup=true','return value;')
ordered(reg,'set_native_guest_jacket_host','poll_managed_world_drop(*admitted)','if(outcome.status==na::Status::pending)return','managed_medkit_inventory(*r)','known_supply_outcome(outcome.status,*state)','complete.jacket_carried==outcome.jacket_carried','complete.native_jacket_pickup=outcome.native_jacket_pickup','na::matches_verb(na::Verb::pickup_jacket,complete)','na::valid(complete)','jacket_pending!=outcome.native_jacket_pickup','managed_world_postcondition_fault(*admitted,mark)','jacket_pending=false','set_native_guest_jacket_host','handle_native_guest_action','if(verb==na::Verb::pickup_jacket)','!denied.jacket_known||denied.jacket_carried','managed_jacket_ready','begin_managed_world_pickup(*admitted,personal::Kind::jacket)','jacket_pending=row->managed->drop_pending','managed_world_postcondition_fault(*admitted,owner)')
registry=read('adapters/openxray16/native_guest_registry.hpp');assert 'drop_pending{},jacket_pending{}' in registry
panel=read('adapters/openxray16/managed_action_panel.hpp');ordered(panel,'jacket_held_','jacket_key(bool down)','if(jacket_held_)return','allowed(Verb::pickup_jacket)','queued_=Verb::pickup_jacket')
ui=read('adapters/openxray16/static_surface_native.inc');ordered(ui,'persistent_mode_&&key==SDL_SCANCODE_0','motion_receipt()||dialogue_.active()','jacket_key(down)','SDL_SCANCODE_P:actions_.key(ActionPanel::pair','SDL_SCANCODE_I:actions_.key(ActionPanel::inventory')
display=read('adapters/openxray16/managed_action_display.hpp');assert all(x in display for x in ('native_jacket_pickup','Outfit picked up (carried)','carried, not worn','0: pick up supported nearby outfit'))
# The separate native provider from the prior stage remains authoritative;
# no new stock outfit slot/model operation is permitted by this UI.
stock=read('adapters/openxray16/managed_stock_jacket.hpp');assert 'CurrPlace()==eItemPlaceRuck' in stock and 'ApplySkinModel(' not in stock
assert 'state.outfit||(state.detector&&state.hand)' in read('adapters/openxray16/pending_inventory_activation.hpp')
print('NATIVE_JACKET_ACTIVATION_SOURCE_OK per-exact-role native provider, real before-absent/after-carried, full post-bag receipt, separate 0 input, no armor/worn assertion')
