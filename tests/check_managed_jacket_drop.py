#!/usr/bin/env python3
"""Read-only source oracle for actual passive garment promotion and custody."""
from pathlib import Path
import sys
root=Path(__file__).resolve().parents[1]
engine=Path(sys.argv[1])
def read(n):return (root/n).read_text()
def stock(n):return (engine/"src"/n).read_text(encoding="utf-8-sig")
def ordered(s,*tokens):
    start=0
    for token in tokens:
        idx=s.find(token,start);assert idx>=0,token
        start=idx+len(token)
# The exact direct outfit CSE does not override stock ALife registration,
# script callbacks or lifecycle. Ordinary offline->online stock spawning
# remains the same implementation as the existing supported supplies.
h=stock("xrServerEntities/xrServer_Objects_ALife_Items.h")
sub=h.split("class CSE_ALifeItemCustomOutfit : public CSE_ALifeItem")[1].split("class CSE_ALifeItemHelmet")[0]
assert "on_register" not in sub and "on_before_register" not in sub and "on_unregister" not in sub
assert "void CSE_ALifeDynamicObject::on_before_register() {}" in stock("xrGame/alife_dynamic_object.cpp")
ordered(stock("xrGame/physic_item.cpp"),"bool CPhysicItem::net_Spawn", "smart_cast<IKinematics*>(Visual())", "setup_physic_shell()")
ordered(stock("xrGame/PHShellCreator.cpp"),"CPHShellSimpleCreator::CreatePhysicsShell", "phys_shell_verify_object_model(*owner)", "build_FromKinematics")
model=read("adapters/openxray16/managed_stock_jacket.hpp")
ordered(model,"world_model_ready(IRenderVisual& model)","dcast_PKinematics()","native_rig::signature(*k)","LL_GetBoneVisible(root)","get_IK_data().ik_flags.test(SJointIKData::flBreakable)","n!=root","sfNoPhysics","shape.Valid()","bone.get_mass()","bone.get_obb()","GMLib.GetMaterial","case SBoneShape::stBox","case SBoneShape::stSphere","case SBoneShape::stCylinder","public_drop_ready","exact(e,logical)&&model_&&jacket_native::world_model_ready(*model_)")
# No consuming or arbitrary handoff/transfer widening. The new scalar
# projection is only actual passive one-jacket debit into native world.
wd=read("adapters/openxray16/managed_world_drop.hpp")
ordered(wd,"promotion_supported(personal::Kind kind)","supported(kind)||kind==personal::Kind::jacket","project_jacket(const personal::State& before)","managed_state(before)","before.outfit","count_kind(before,personal::Kind::jacket)!=1","jacket_recipe::item(*at)","after.items.erase(at)","box_supported(personal::Kind kind)","movement_receipt","!promotion_supported(kind)","before!=now+1u","result.moved_drop=drop", "valid(const Key& k){return promotion_supported(k.kind)")
ruck=read("adapters/openxray16/managed_stock_ruck.hpp")
ordered(ruck,"(pm&&in_escrow&&(!pending_||!pending_->host_gear||!remote_native_gift::public_carrier_row(*pending_->host_gear)))||(ammo&&in_escrow&&(!pending_||!pending_->host_ammo))","if(in_escrow)return e.ID_Parent==UINT16_MAX","checkout_world(u16 logical","!debit::supply(kind)&&!(passive_world&&(kind==personal::Kind::jacket||kind==personal::Kind::echo))","layout->held==n","pending_.emplace","found->local->parent(nullptr)","found->entity->ID_Parent=UINT16_MAX","begin_withdrawal(u16 logical","!debit::supply(kind)","checkout_world(logical,kind,actual,false)")
ordered(ruck,"select_jacket_drop(const personal::State& expected","capture(actual)","!(*before==expected)","project_jacket(*before)","unit.logical==row->id","owned(*u->entity,*u->ticket,u->born.mark())","jacket_exact","public_drop_ready(*u->entity,u->logical)","debit::Unit{u->logical,u->entity->ID","can_drop_jacket","drop_first(const personal::State& expected","project_jacket(expected)","select_jacket_drop(expected,actual,owned)","checkout_world(wanted.logical,kind,actual,true)","restore_withdrawal(*hold,actual)","wanted.entity==static_cast<const CSE_Abstract*>","shape(se_)&&actual(*u.entity)&&owned","promote(*u.entity","journal().owns_awaiting","u.entity.release()","u.local->object().setID(UINT16_MAX)","units_.erase")
promote=read("adapters/openxray16/managed_world_drop_registry.inc")
ordered(promote,"std::strcmp(section,managed_supply::jacket_recipe::section)","wd::promotion_supported(kind)","owned_supply(r,e,ticket,birth)","e.ID_Parent!=UINT16_MAX","if(jacket)","jacket_native::native_entity(e,*config)","jacket_native::mesh_exists(*config)","typeid(e)!=typeid(CSE_ALifeItem)","e.can_save()||!e.match_configuration()","registry.object(id,true)","ready_promoted(id,kind)","wd::Key key","server_.entities.extract(id)","auto rollback=", "registry.remove(id)","server_.entities.insert(std::move(original))","e.m_bALifeControl=true","sim.register_object(&e,true)","registry.object(id,true)!=&e","gate_->untrack_child","journal().adopted(key)")
for forbidden in (".Process_spawn(",".net_Spawn(",".FreeID(",".entity_Destroy(",".unregister_object("):
    assert forbidden not in promote,forbidden
reg=read("adapters/openxray16/managed_ruck_registry.inc")
ordered(reg,"bind_managed_world_drop","promotion_supported(kind)","managed_drop_site(*row)","drop_first(state,kind","promotion_supported(key.kind)","registry.object(key.id,true)","e->m_bOnline","if(key.kind==personal::Kind::jacket)return ground_native::confirm_promoted_jacket","return ground_native::confirm_promoted(")
ground=read("adapters/openxray16/ground_loot_native.inc")
confirm=ground.split("bool confirm_promoted_jacket(")[1].split("#include \"host_ruck_transfer_source.inc\"")[0]
ordered(confirm,"birth.alive()","actual_registry.object(id,true)","Level().Server->ID_to_entity(id)!=exact_cse","Level().Objects.net_Find(id)","ordinary_jacket_source(*obj,*item,at)","static_cast<const CSE_Abstract*>(entity)!=exact_cse","within_cm(origin,at,300)","native_world_props::confirm_loose_jacket")
assert "stock_admit(" not in confirm and "make_projection_room(" not in confirm and "actual_visual(" not in confirm
props=read("adapters/openxray16/native_world_props_capture.hpp")
ordered(props,"confirm_loose_gear(CActor& actor","kind!=SourceKind::jacket&&kind!=SourceKind::echo","source->host.ID_to_entity(obj.ID())!=&expected","prove(*source,obj,kind)","root(obj)","prior->second.birth==*birth","Slot slot", "observe(obj,slot,*cm)","row->kind!=Kind::physical","owner.slots.insert_or_assign(obj.ID(),slot)","confirm_loose_jacket(CActor& actor","confirm_loose_gear(actor,obj,expected,epoch,world,SourceKind::jacket)")
# Exact new common save/retirement identity only AFTER real world and bag
# postconditions, not because a claimed carried row disappeared.
runtime=read("adapters/openxray16/pending_inventory_native.inc")
ordered(runtime,"jacket_drop_available(const guest_story::Scope& exact)","return drop_begin_&&drop_poll_&&actual&&actual->class_id==CLSID_EQUIPMENT_STALKER&&jacket_available(exact)","wd::Outcome poll_pickup","after=view(exact)","!(*after==*expected)","journal().credited(key", "custody_.note_jacket_world(owner,std::nullopt,*after,receipt)","wd::Outcome begin_drop", "promotion_supported(kind)","!jacket_drop_available(exact)","wd::Outcome poll_drop","poll(exact,drop_->key)","stage!=wd::Status::applied","after=view(exact)","after->items!=expected.items","movement_receipt(*after,drop_->key.kind,*drop_count_before_,true)","journal().visible(drop_->key", "custody_.note_jacket_world(view_life_,drop_jacket_before_,*after,receipt)")
handoff=read("adapters/openxray16/managed_supply_checkpoint.hpp")
ordered(handoff,"const std::optional<personal::Item>* jacket_expected=nullptr","bool(*jacket_expected)!=(jacket!=audited.items.end())","jacket_expected_=jacket==next.items.end()","note_jacket_world(lifetime::Mark owner","!owns(owner)","!(prior==jacket_expected_)","receipt.moved_kind!=personal::Kind::jacket","receipt.moved_before!=unsigned(bool(jacket_expected_))","receipt.moved_drop!=bool(jacket_expected_)","jacket_expected_=carried?","closed_pm_continuity(captured_?*captured_:base_->member.state,audited,&jacket_expected_,&echo_expected_)","closed_pm_continuity(captured_?*captured_:base_->member.state,audited,&jacket_expected_,&echo_expected_)")
assert "novice_outfit" not in read("core/include/oxrmp/ground_loot.hpp")
print("MANAGED_JACKET_DROP_SOURCE_OK real same-CSE protected jacket promotion, exact native public pose, no legacy tokens or generic debit, commit-only custody continuity")
