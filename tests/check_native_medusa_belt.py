"""Read-only anchor proof for actual private native belt and exact stock radiation effect."""
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]
engine=Path(sys.argv[1]) if len(sys.argv)>1 else root/'engines/openxray16'
def read(p):return (root/p).read_text(encoding='utf-8-sig')
def stock(p):return (engine/'src/xrGame'/p).read_text(encoding='utf-8-sig')
def ordered(s,*tokens):
    i=0
    for token in tokens:
        assert token in s[i:],token
        i=s.index(token,i)+len(token)
a='adapters/openxray16/'
actor=stock('Actor.cpp')
ordered(actor,'#define ARTEFACTS_UPDATE_TIME 0.100f','CActor::UpdateArtefactsOnBeltAndOutfit()','static float update_time = 0','update_time < ARTEFACTS_UPDATE_TIME',
        'update_time += conditions().fdelta_time()','f_update_time = update_time','update_time = 0.0f','for (auto& it : inventory().m_belt)',
        'artefact->GetCondition()','conditions().ChangeRadiation((artefact->m_fRadiationRestoreSpeed * art_cond) * f_update_time)')
inv=stock('Inventory.cpp')
ordered(inv,'CInventory::CanPutInBelt','!m_bBeltUseful','!pIItem->Belt()','m_belt.size() >= BeltWidth()','FreeRoom_inBelt(m_belt, pIItem, BeltWidth(), 1)')
native=read(a+'managed_stock_medusa.hpp')
ordered(native,'bool belt_recipe','c.class_id!=cop_class','c.extra!=0.f','c.restore[1]!=-.002f','if(c.protection[hit]!=0.f)return false',
        'bool belt_owner','&owner!=g_actor','OXRMP_NoBoundCallback(GameObject::eItemToBelt)','OXRMP_NoBoundCallback(GameObject::eItemToRuck)',
        'jacket_recipe::sunrise_section','owner.inventory().BeltWidth()==2','owner.inventory().IsBeltUseful()',
        'bool set_private_belt','this->m_pInventory!=&inv','exact(entity,row.id)','inv.m_all[all]!=self','inv.CanPutInBelt(self)',
        'inv.CanPutInRuck(self)','inv.m_ruck.erase','inv.m_belt.push_back(self)','inv.m_belt.clear','inv.m_ruck.insert',
        'eItemPlaceBelt:eItemPlaceRuck','belted_logical_=on?row.id:0','inv.CalcTotalWeight()','exact(entity,row.id)','change(!equip)',
        'private_belt_radiation','logical!=belted_logical_','GetRadiationPower()*this->GetCondition()',
        'private_medusa_belt_rate(const CActor* owner)noexcept','inv.m_belt.empty()','LocalMedusa<CGraviArtefact>','Level().Server->ID_to_entity(owner->ID())',
        'entity->owner!=actor->owner','entity->ID_Parent!=actor->ID','std::count(actor->children.begin()', 'local->private_belt_radiation')
clock=read('core/include/oxrmp/managed_medusa_belt.hpp')
ordered(clock,'threshold=.100f','stock_rate=-.002f','elapsed_bits{},pending_bits{}','valid_short(const Clock&','pending<=0.f','Tick tick{{},managed_wound::value(before.pending_bits)}','if(age<threshold)','age+seconds','native_rate*age')
ruck=read(a+'managed_stock_ruck.hpp')
ordered(ruck,'stock_layout()const','inv_.m_belt.size()>1','private_medusa_belt_rate(&actor_)','layout.belt=n','change_native_medusa_belt',
        'medusa->set_private_belt','shape(se_)&&actual(*u.entity)','medusa->set_private_belt(inv_,*u.entity,*row,!equip','bind_medusa_clock',
        'plan_medusa_tick','private_medusa_belt_rate(&actor_)','managed_medusa_belt::advance','commit_medusa_tick','medusa_clock_!=tick.before','medusa_clock_=tick.next',
        'can_change_medusa_belt','owned(*it->entity,*it->ticket,it->born.mark())','local->belt_owner(actor_)','set_medusa_belt','change_native_medusa_belt(at,equip',
        'expected.belt=equip?row->id:0','expected.medusa_clock=medusa_clock_','*after==expected','change_native_medusa_belt(at,!equip')
wound=read(a+'managed_wound_native.inc')
ordered(wound,'OXRMP_TickWounds','!oxrmp::managed_medusa_belt::valid_due(medusa_due)','if(medusa_due!=0.f)ChangeRadiation(medusa_due)','CEntityCondition::UpdateRadiation()',
        'm_fRadiation+=m_fDeltaRadiation','game_time=level->GetGameTime()', 'plan_medusa_tick(seconds)','OXRMP_TickWounds(actor_,seconds','commit_medusa_tick(*medusa)')
codec=read('core/include/oxrmp/personal_profile.hpp')
ordered(codec,'std::uint16_t belt{}','medusa_clock{}','a.belt==b.belt','(!before.medusa_clock||after.medusa_clock.has_value())','(!s.belt||sunrise)',
        'belt_clock?13:ammo?12','detail::put(b,r.state.belt,2)','r.state.medusa_clock->elapsed_bits','r.state.medusa_clock->pending_bits','belt_version=b[4]==13','r.state.belt=u16()','managed_medusa_belt::valid(clock)','r.state.medusa_clock=clock')
frame=read(a+'native_guest_managed_frame.inc')
ordered(frame,'bind_medusa_clock(seed.medusa_clock)','worn_without_belt.belt=0','p.jacket_skin_preflight','stock.capture_medusa_clock()','actual->medusa_clock=*clock','*actual==worn_without_belt','stock.set_medusa_belt(worn_without_belt,true,exact,owned)','*belt.state==worn_without_hand','stock.restore_saved_worn_hand','*readback==expected')
h=read(a+'managed_supply_checkpoint.hpp')
ordered(h,'belt_expected_=next.belt','bool medusa_belt_source','personal::OutfitSection::sunrise','before.belt!=belt_expected_','note_medusa_belt','projected.belt=equip?medusa_expected_->id:0','projected==after','belt_expected_=after.belt','audited.belt!=belt_expected_')
registry=read(a+'remote_inventory_registry.inc')
ordered(registry,'remote_medusa_belt_ready','remote_inventory_mutation_ready','active.custody.medusa_belt_source','can_change_medusa_belt','value.medusa_belt_available=remote_medusa_belt_ready',
        'remote_medusa_belt_slot','gear::journal().owns(role)','m.ruck->set_medusa_belt','active.custody.note_medusa_belt','remote_inventory_gear','gear::journal().begin(role)','remote_medusa_belt_slot','same_independent_equipment_peers','gear::journal().finish(role)','reply.native_medusa_belt=','na::matches_verb','na::medusa_belt_verb(verb))return remote_inventory_gear')
wire=read('core/include/oxrmp/native_guest_action.hpp')
ordered(wire,'belt_medusa,unbelt_medusa','medusa_belt_verb','medusa_belt_active{}','native_medusa_belt{}','medusa_belt_active&&o.jacket_activation_available',
        'medusa_belt_available(Verb','medusa_belt_verb(v)?','v==Verb::belt_medusa?o.native_medusa_belt','const bool primary_extension=belt||','start(provider_repair?29:repair?28:typed_box?27:sixth_reserve?26:mode_extension?25:fifth_reserve?24:belt?23:primary_extension?22',
        'for(unsigned n=0;n<3;++n)','r.value.weapon.reserves[3]','if(belt||fifth_reserve||mode_extension||sixth_reserve)c::put','ack=read(d,n,22)','ack=read(d,n,23)','native_belt?1:0','!native_belt&&!out.value.weapon.reserves[3]','out.value.medusa_belt_active')
ordered(read(a+'managed_pm_hand.hpp'),'project_worn','passive.belt=0','project(passive,equip)','auto after=before','after.hand=hand->hand')
assert 'stock.capture_medusa_clock()' in registry and 'actual->medusa_clock=*clock' in registry
assert 'projected.medusa_belt_active=reply.value.medusa_belt_active' in read('core/include/oxrmp/remote_native_inventory.hpp')
bag=read('core/include/oxrmp/remote_native_bag.hpp')
ordered(bag,'std::uint16_t belt{}','a.belt==b.belt','s.belt=i.belt','std::uint8_t(belt?5:ammo?4','if(belt)c::put(b,i.belt,2)','has_belt=d[2]==5','image.belt=std::uint16_t(r.get(2))','canonical=payload(f)')
assert 'row->id!=image.belt' in read('core/include/oxrmp/remote_native_gift.hpp')
assert 'inventory_actions_.medusa_belt_key(down)' in read(a+'remote_checkpoint_scene_owner.inc')
assert 'belt_receipt' in read('tests/native_guest_action.cpp') and 'due_after_inverse' in read('tests/personal_pm_condition.cpp')
print('NATIVE_MEDUSA_BELT_SOURCE_OK exact V13/OH5/OV23 composition, native same-unit Sunrise belt/inverse and independent pending stock radiation effect; no general artifact or retail runtime claim')
