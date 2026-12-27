"""Read-only source reborrow, independent of old input authorization."""
from pathlib import Path
a=Path(__file__).resolve().parents[1]/'adapters/openxray16'
def ordered(s,*tokens):
    start=0
    for token in tokens:
        start=s.index(token,start)+len(token)
ruck=(a/'managed_stock_ruck.hpp').read_text()
fn=ruck[ruck.index('bool flight_pm_current('):ruck.index('// Native only, no presently admitted caller.')]
ordered(fn,'source.valid()','pending_','shape(se_)','source.actor_id!=se_.ID','source.native_client!=client_.ID.value()','source.actor_entity','stock_layout()','actual(*u.entity)','owned(*u.entity,*u.ticket,u.born.mark())','!personal::weapon_kind(u.kind)','u.entity->ID!=source.weapon_id','source.weapon!=','source.weapon_entity!=','source.child.same(u.born.mark())','unit_ok(u,true,false,layout->held==n)','matched==1&&source.valid()&&shape(se_)')
assert 'rounds' not in fn and 'held_exact' not in fn and 'commit_stock_pop' not in fn
reg=(a/'native_guest_registry.hpp').read_text()
fn=reg[reg.index('bool managed_flight_owner_current('):reg.index('bool managed_projectile_ready(')]
ordered(fn,'frame_active_','birth.valid()','birth.scene','birth.epoch!=scope_.session','lease.world()!=scope_.world','lease.alive()','party_rollback::actions_blocked()','row->lease.same_lifetime(lease)','observer_action::same(row->member,member)','role_life.mark().same(birth.role)','row->birth!=birth.actor_birth','row->id!=birth.actor_id','row->client_id.value()!=birth.native_client','verified_managed_controller_scope(story,controller_witness(h,lease,member))','find(h)','r->participant->actor_->g_Alive()','r->managed->applied_step<birth.step','r->managed->solved->step<birth.step','complete_supply_scene(*r)','exact_supply(*r,e)','owned_supply(*r,e,ticket,mark)','flight_pm_current(birth,actual,owned)')
assert 'acknowledged_motion(' not in fn and 'visit_managed_attention(' not in fn and 'prepare_stock_pm_mirror' not in fn
runtime=(a/'native_guest_host_runtime.hpp').read_text()
fn=runtime[runtime.index('bool managed_flight_owner_current('):runtime.index('bool managed_projectile_ready(')]
ordered(fn,'owner_.owner_thread()','exact_live(lease,member)','owner_.frame(','registry.managed_flight_owner_current(birth,member,lease)','exact_live(lease,member)')
print('MANAGED_FLIGHT_OWNER_SOURCE_OK historical flight reborrows live exact original member/actor/CSE/child custody, no new trigger or ACK requirement')
