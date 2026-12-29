"""Read-only actual passive stock novice outfit, custody/restore and no equip."""
import argparse
from pathlib import Path
p=argparse.ArgumentParser();p.add_argument('--engine',type=Path,required=True);a=p.parse_args();r=Path(__file__).resolve().parents[1]
def read(n):return (r/n).read_text()
def ordered(s,*tokens):
    start=0
    for token in tokens:
        at=s.find(token,start);assert at>=0,token
        start=at+len(token)
stock=a.engine/'src/xrGame';entities=a.engine/'src/xrServerEntities'
assert 'ADD(CStalkerOutfit, CSE_ALifeItemCustomOutfit, CLSID_EQUIPMENT_STALKER' in (entities/'object_factory_register.cpp').read_text(encoding='utf-8-sig')
base=(stock/'CustomOutfit.cpp').read_text(encoding='utf-8-sig')
ordered(base,'void CCustomOutfit::Load(LPCSTR section)','inherited::Load(section)','burn_protection','hit_fraction_actor','actor_visual','ef_equipment_type','additional_inventory_weight','health_restore_speed','full_icon_name','bones_koeff_protection','void CCustomOutfit::ReloadBonesProtection','Level().CurrentViewEntity()','void CCustomOutfit::OnMoveToSlot','ApplySkinModel(pActor, true, false)','pActor->ChangeVisual(NewVisual)')
assert 'm_ef_equipment_type = pSettings->r_u32(caSection, "ef_equipment_type")' in (entities/'xrServer_Objects_ALife_Items.cpp').read_text(encoding='utf-8-sig')
recipe=read('adapters/openxray16/managed_jacket_recipe.hpp');assert 'novice_outfit' in recipe and 'row.kind==personal::Kind::jacket&&row.count==1&&row.condition==1000&&!row.rounds&&!row.condition_bits' in recipe
h=read('adapters/openxray16/managed_stock_jacket.hpp')
ordered(h,'Config','cartridge_recipe::jacket_class(r,section)','c.class_id=*cls','"visual"','"actor_visual"','"immunities_sect"','OUTFIT_SLOT-1','"additional_inventory_weight"','"health_restore_speed"','burn_protection','burn_immunity','"hit_fraction_actor"','"bones_koeff_protection"','native_entity','CSE_ALifeItemCustomOutfit','personal::condition_word(e->m_fCondition)==personal::condition_word(wear)','e->m_ef_equipment_type==c.equipment','e->get_visual()','mesh_exists','model_intact','class LocalJacket final:public CStalkerOutfit,public LocalUnit','resources_exact','CurrSlot()!=(worn_entity_?OUTFIT_SLOT:NO_ACTIVE_SLOT)','m_boneProtection.m_bones_koeff.empty()','GetDefHitTypeProtection','GetHitImmunity','CInventoryItemObject::_construct','CHitImmunity::LoadImmunities','OXRMP_LoadOutfitParameters','renderer->model_Create','renderable.visual=model_','renderable.invisible=true','~LocalJacket','model_Delete','exact(const CSE_ALifeItem& e','!slot_exact(e)','personal::exact_jacket_condition(observed,GetCondition())','create_jacket_entity','xr_new<CSE_ALifeItemCustomOutfit>','e->init()','jacket_exact')
assert not any(x in h for x in ('ApplySkinModel(', 'ReloadBonesProtection(', 'OnMoveToSlot(', 'net_Spawn(', 'ChangeVisual('))
patch=read('tools/patch_host_resources.py');assert 'LocalJacket' in patch and 'OXRMP_LoadOutfitParameters' in patch and 'CustomOutfit.cpp' in patch
policy=read('adapters/openxray16/pending_inventory_activation.hpp');ordered(policy,'state.outfit||(state.detector&&state.hand)','passive_jacket=0','personal::Kind::jacket','++passive_jacket>1','jacket_recipe::owned_item(item)','legacy_state','row.kind==personal::Kind::jacket')
ruck=read('adapters/openxray16/managed_stock_ruck.hpp');ordered(ruck,'jacket=u.kind==personal::Kind::jacket','(pm&&in_escrow&&(!pending_||!pending_->host_gear||!remote_native_gift::public_carrier_row(*pending_->host_gear)))||(ammo&&in_escrow&&(!pending_||!pending_->host_ammo))','else if(jacket)','jacket_exact(*u.local','jacket=row.kind==personal::Kind::jacket','create_jacket_local(row)','create_jacket_entity(row)','jacket_exact(*next.back().local','u.kind==personal::Kind::jacket','jacket_exact(*u.local')
assert 'old_jacket!=prior.items.end()&&(jacket==audited.items.end()||!(*old_jacket==*jacket))' in read('adapters/openxray16/managed_supply_checkpoint.hpp')
profile=read('core/include/oxrmp/personal_profile.hpp');starter=profile[profile.index('inline State managed_starter()'):profile.index('struct Record')];assert 'Kind::jacket' not in starter
pickup=read('adapters/openxray16/managed_world_drop.hpp')
assert '!promotion_supported(kind)' in pickup
ordered(pickup,'jacket_known{},jacket_carried{}','count_kind(s,personal::Kind::jacket)','jacket>1','jacket!=0','namespace oxrmp::managed_supply::world_pickup','world_drop::supported(kind)||kind==personal::Kind::jacket','project(const personal::State& before','!supported(kind)','if(kind==personal::Kind::jacket||kind==personal::Kind::echo||kind==personal::Kind::medusa)return {}','!supported(k.kind)','begin_box')
ordered(ruck,'bool can_pickup','world_pickup::supported(kind)','world_pickup::project_ruck_pickup(expected,kind,weapon,outfit,ammo)','create_jacket_local(*row)','create_jacket_entity(*row)','jacket_exact(*local,*e,row->id)','GetMaxWeight','grant_removed_supply','can_pickup(expected,exact,key.kind,key.weapon,key.outfit,key.ammo)','journal().claim','create_jacket_local(*row)','create_jacket_entity(*row)','jacket_exact(*local,*e,logical)','assign(*u.entity','u.entity->ID==key.id','se_.children.insert','capture(exact)')
ground=read('adapters/openxray16/ground_loot_native.inc')
ordered(ground,'ordinary_jacket_source','jacket_native::config','typeid(obj)!=typeid(CStalkerOutfit)','obj.H_Parent()','supply.m_pInventory','handoff::generated_name','GetScriptBinderObject','supply.GetCondition()!=1.f','jacket_native::mesh_exists','GetDefHitTypeProtection','GetHitImmunity','public_server(obj)','jacket_native::native_entity','m_tSpawnID!=ALife::_SPAWN_ID(-1)','graph().level().object','ground_position','begin_pickup(CActor&','pickup::supported(kind)','ordinary_jacket_source(*obj,*kit,at,this_outfit)','geom::visible','if(selected||list.net_Find(obj->ID())!=obj)return {};','if(!selected||!entity)return {};','ordinary_jacket_source(*selected,*item,checked,outfit)!=entity','private_placement.emplace()','pickup::journal().begin','selected->DestroyObject()','server_returned(*key,pickup_server_absent(*key)','Status poll_pickup','complete_removal(k,true')
pending=read('adapters/openxray16/pending_inventory_native.inc');ordered(pending,'jacket_available','pickup_available(exact)','jacket_native::config()','jacket_native::mesh_exists','begin_pickup','!wp::supported(kind)','kind==personal::Kind::jacket&&(box||!jacket_available(exact))','poll_pickup','movement_receipt','journal().credited')
assert '!managed_supply::world_pickup::supported(kind)||(box&&(kind==personal::Kind::jacket||kind==personal::Kind::echo||kind==personal::Kind::medusa))' in read('adapters/openxray16/managed_ruck_registry.inc')
assert 'novice_outfit' not in read('core/include/oxrmp/ground_loot.hpp') # old wire palette remains unchanged
print('MANAGED_STOCK_JACKET_SOURCE_OK exact passive pristine native CStalkerOutfit/CSE and original resource loader, protected child custody, real source removal then private credit; no automatic grant/slot/armor effect')
# Versioned durable wear remains outside public transfers and slot authority.
ordered(profile,'exact_jacket_condition(Item& row,float actual)','row.kind!=Kind::jacket','condition_word(actual)',
        'const bool jacket_wear=std::any_of','jacket_wear?7:r.state.psy_health_bits?6','r.state.wounds?1u:0u','r.state.metabolism?2u:0u','r.state.psy_health_bits?4u:0u',
        'jacket_version=b[4]==7','metabolism_known=(jacket_version||weapon_version)?bool(b[7]&2)','psy_known=b[4]==6||((jacket_version||weapon_version)&&bool(b[7]&4))',
        '((!jacket_version&&!survival_version&&!worn_version&&!weapon_version)||item->kind!=Kind::jacket)','jacket_wear!=jacket_version')
ordered(h,'personal::Item row_;','resources_exact()','personal::condition_float(row_)','personal::condition_word(GetCondition())!=personal::condition_word(*wear)',
        'm_HitTypeProtection[type]!=config_.protection[n]','GetDefHitTypeProtection(type)!=config_.protection[n]*GetCondition()',
        'SetCondition(*wear)','exact(const CSE_ALifeItem& e','logical!=row_.id','jacket_native::native_entity(e,config_,*wear)',
        'row_.condition_bits&&!personal::exact_jacket_condition(observed,GetCondition())','observed==row_',
        'public_drop_ready','config_.class_id==CLSID_EQUIPMENT_STALKER&&!worn_entity_&&wear_capture_ready()&&jacket_recipe::item(row_)','create_jacket_entity','e->m_fCondition=*wear')
assert 'jacket_recipe::item(*at)' in pickup and 'before.outfit' in pickup
fixture=read('tests/personal_pm_condition.cpp')
assert all(x in fixture for x in ('v7[4]==7&&v7[7]==0','full_v7[4]==7&&full_v7[7]==7','disguised[4]=4','noncanonical[4]=7','!managed_supply::world_drop::project_jacket(jacket)','!pending_inventory::managed_state(bad_jacket)'))
print('MANAGED_STOCK_JACKET_WEAR_SOURCE_OK V7 exact native local/CSE restoration; V1-V6 preserved, independent condition flags, no equipped or public worn item grant')
# The private preflight uses original bone-section loader and exact getters
# on the same real jacket. It cannot grant an equipped slot or a hit receipt.
bone=(stock/'BoneProtections.cpp').read_text(encoding='utf-8-sig')
ordered(bone,'void SBoneProtections::reload','m_bones_koeff.clear()','m_bones_koeff[BI_NONE] = BoneProtection{}','CInifile::Sect& protections','atof(_GetItem','kinematics->LL_BoneID(name)','m_bones_koeff.emplace')
ordered(base,'float CCustomOutfit::GetHitTypeProtection','m_HitTypeProtection[hit_type] * GetCondition()','m_boneProtection.getBoneProtection(element)','float CCustomOutfit::GetBoneArmor','m_boneProtection.getBoneArmor(element)','float CCustomOutfit::HitThroughArmor','Hit(hit_power, hit_type)')
ordered(h,'same_bone_table','m_bones_koeff.size()!=b.m_bones_koeff.size()','stock_bone_table','HitFractionActorCOP','native_rig::signature(rig)','section.Data.size()>128',
        'columns<2||columns>3','std::atof(part)','values[1]<-1.f','rig.LL_BoneID(row.first)','bone==BI_NONE','actual.reload(shared_str(c.bones.c_str()),&rig)','same_bone_table(actual,expected)',
        'armor_skin','!exact(e,logical)','std::all_of(config_.restore','with_stock_armor_table','stock_bone_table(config_,rig)','m_bones_koeff.swap(table->m_bones_koeff)',
        'auto restore=','m_bones_koeff.swap(table->m_bones_koeff)','struct Restore','GetBoneArmor(bone)','BonePassBullet(bone)','GetHitTypeProtection(type,bone)','GetCondition()==e.m_fCondition')
preview=h[h.index('std::optional<ArmorPreview> preview_stock_armor('):h.index('std::optional<ArmorPreview> begin_stock_wear(')]
assert 'CCustomOutfit::Hit(' not in preview and 'SetCondition(' not in preview # no synthetic preflight attack or wear
resources=read('adapters/openxray16/native_host_resources.inc')
probe=resources[resources.index('bool HostParticipant::jacket_skin_preflight('):resources.index('bool HostParticipant::close_resources()')]
ordered(probe,'resources_intact()','active_body_intact()','body_native_exact(step)','ItemFromSlot(OUTFIT_SLOT)','jacket.object().H_Parent()!=actor_',
        'getTeamSection(a.g_Team())','jacket.armor_skin(child,logical)','FS.exist','original_name=a.NameVisual','inverse_exact','a.GetCForm()==original_form',
        'auto unwear=','slot_change(false)','return_original_jacket_skin()','renderer->model_Create(name->c_str())','if(visual==original||visual==jacket.model_||foreign_visual(visual)){visual=nullptr;return false;}','model_intact','LL_BoneCount()!=original_rig->LL_BoneCount()',
        'LL_BoneName_dbg(n)','GetParentID()!=original_rig','PreparedView::rig','jacket.audit_stock_armor(child,logical,*k)','PreparedView::idle',
        'std::make_unique<Resources::RetainedJacketSkin>','retained->model=original;retained->form=original_form',
        'auto restore=','a.SetCForm(original_form);a.renderable.visual=original;a.NameVisual=original_name','reset_callback()','xr_delete(staged)','struct Restore',
        'borrowed=true;a.renderable.visual=visual;a.NameVisual=next_name','a.SetCallbacks()','xr_new<CCF_Skeleton>','a.SetCForm(staged)','staged->OXRMP_PrepareHostOwned(&a)',
        'body_native_exact(current)&&current==step','r.name.swap(retained->name);r.model=visual;r.form=staged',
        'r.retained_jacket_skin=std::move(retained)','visual=nullptr;staged=nullptr;borrowed=false','resources_intact()&&slot_change(true)',
        'a.GetOutfit()==static_cast<CCustomOutfit*>(&jacket)','jacket.worn_rig_==k','jacket.worn_entity_==&child','jacket.exact(child,logical)==before',
        'body_native_exact(current)&&current==step','inverse_fault=!unwear();return wore&&!inverse_fault')
assert 'ChangeVisual(' not in probe and 'ApplySkinModel(' not in probe and 'SetDefaultVisualOutfit(' not in probe
ordered(ruck,'visit_passive_jacket','before->outfit||before->hand||before->detector','owned(*u.entity,*u.ticket,u.born.mark())',
        'const JacketSlotChange slot=','equip?entered:!entered||left','current.born.mark().same(birth)','current.ticket->same(ticket)',
        'owned(*current.entity,*current.ticket,birth)','change_native_outfit(at,equip,*row,actual)','if(equip)entered=true;else left=true',
        'visit(*jacket,*entity,logical,slot)','!entered||(retain?left:!left)','retained.ticket->same(ticket)','*after==*before')
reg=read('adapters/openxray16/managed_medkit_registry.inc')
pre=reg[reg.index('bool managed_jacket_skin_preflight('):reg.index('bool managed_echo_active_ready(')]
ordered(pre,'managed_action_context()','managed_world_drop_blocked()','projectiles.pending()','melee.pending()','zones.pending()',
        'verified_managed_motion_scope','acknowledged_motion','complete_supply_scene','visit_passive_jacket','jacket_skin_preflight(jacket,child,logical,slot,inverse_fault,inspect)',
        'inverse_fault||(proved&&!ok)','managed_equipment_postcondition_fault')
assert 'managed_jacket_skin_preflight(' not in reg[reg.index('void managed_action_frame('):] # only the reversible read-only refresh wrapper
assert 'state.outfit||(state.detector&&state.hand)' in policy
print('MANAGED_STOCK_JACKET_RIG_SOURCE_OK actual original armor table/getters and retained same-body native skin/CForm plus same-child stock outfit slot inverse; no live activation or game hit')
# The native body proof really is independent of the currently chosen visual
# and CForm. It pins the same registered ODE owner and its actual geoms/index;
# only the original full resource witness is recomputed after the inverse.
body=read('adapters/openxray16/native_host_body_owner.inc')
body_exact=body[body.index('bool HostParticipant::body_native_exact('):body.index('bool HostParticipant::active_body_intact(')]
assert 'resources_intact' not in body_exact and 'GetCForm' not in body_exact and 'Visual()' not in body_exact
ordered(body_exact,'anchor()','base_dormant()','character_physics_support()','PHCharacter()','oxrmp_host_participant_body_exact')
world=read('adapters/openxray16/native_host_body_world.inc')
world_exact=world[world.index('bool CPHWorld::HostBodyExact('):world.index('bool CPHWorld::PrepareHostBody(')]
assert 'ObjectCollisionModel' not in world_exact and 'ObjectKinematics' not in world_exact
ordered(world_exact,'HostBodyWorldExact','FindHostBody(body)','row->owner!=owner','HostBodyCurrent(*row)','m_steps_num')
current=world[world.index('bool CPHWorld::HostBodyCurrent('):world.index('bool CPHWorld::HostBodyExact(')]
assert 'ObjectCollisionModel' not in current and 'ObjectKinematics' not in current
ordered(current,'OXRMP_ExactHostParticipant','body->PhysicsRefObject()!=owner','row.ode!=body->get_body()',
        'row.creation!=body->m_creation_step','row.space!=body->dSpace()','dSpaceGetNumGeoms','PreparedBodyGeoms','GetSpatialData')
actor=(stock/'Actor_Network.cpp').read_text(encoding='utf-8-sig');callbacks=actor[actor.index('void CActor::SetCallbacks()'):actor.index('void CActor::ResetCallbacks()')]
assert callbacks.count('.set_callback(')==4 and 'm_spine=' not in callbacks and 'm_head=' not in callbacks
collidable=(a.engine/'src/xrEngine/ICollidable.h').read_text(encoding='utf-8-sig')
assert 'void SetCForm(ICollisionForm* cform) override { CForm = cform; }' in collidable
collide=(a.engine/'src/xrEngine/xr_collide_form.h').read_text(encoding='utf-8-sig');assert 'virtual ~ICollisionForm() = default;' in collide
native_inventory=(stock/'InventoryOwner.cpp').read_text(encoding='utf-8-sig')
assert 'return smart_cast<CCustomOutfit*>(inventory().ItemFromSlot(OUTFIT_SLOT));' in native_inventory
inverse=resources[resources.index('bool HostParticipant::return_original_jacket_skin('):resources.index('bool HostParticipant::jacket_skin_preflight(')]
ordered(inverse,'retained_jacket_skin','a.GetOutfit()||!base_dormant()','a.GetDefaultVisualOutfit()!=old.default_name',
        'const BoneCallback look[]','bone.callback_param()!=actor_','old.form->Owner()','a.SetCForm(old.form);a.renderable.visual=old.model;a.NameVisual=old.native_name',
        'std::swap(r.form,old.form);std::swap(r.model,old.model);r.name.swap(old.name);old.returned=true',
        'xr_delete(old.form)','candidate_callbacks(*k,*anim,true)','reset_callback()','LL_CloseCycle','model_Delete(old.model)',
        'if(old.model)return false;','r.retained_jacket_skin.reset();return true;')
assert 'if(r.retained_jacket_skin&&!resource_busy_&&!committed_jacket())return false;' in resources
refresh=resources[resources.index('bool HostParticipant::refresh_resources()'):resources.index('bool HostParticipant::return_original_jacket_skin(')]
assert 'if(r.retained_jacket_skin&&!committed_jacket())return false;' in refresh
observe=body[body.index('HostParticipant::observe_body('):body.index('HostParticipant::private_weapon_accuracy(')]
assert 'resource_busy_||(resources_->retained_jacket_skin&&!committed_jacket())' in observe
teardown=resources[resources.index('bool HostParticipant::close_resources()'):]
ordered(teardown,'if(r.retained_jacket_skin&&!return_original_jacket_skin())return false;',
        'a.SetCForm(nullptr);xr_delete(r.form)','model_Delete(a.renderable.visual)')
retire=read('adapters/openxray16/managed_ruck_registry.inc')
ordered(retire,'bool retire_ruck','bag.unlink','p->ruck_=nullptr')
print('MANAGED_STOCK_JACKET_INVERSE_SOURCE_OK actual owner solver proof independent from staged rig/form, stock look callbacks only modify candidate bone rows, original pointer restored before native teardown')

# Actually transform the pinned source in memory. The entire native armor
# switch is byte-identical after reversing only three exact wear call names.
# This is stronger than a separate recreated armor formula.
import sys
sys.path.insert(0,str(r/'tools'))
from patch_host_resources import armor_preview_edits
original=(stock/'CustomOutfit.cpp').read_bytes()
generated=armor_preview_edits(original)
# Git for Windows typically checks out CRLF. Exercise both exact variants
# rather than allowing a Linux-only source check to mask a Windows failure.
lf=original.replace(b'\r\n',b'\n')
crlf=lf.replace(b'\n',b'\r\n')
assert armor_preview_edits(crlf).replace(b'\r\n',b'\n')==armor_preview_edits(lf)
start=b'float CCustomOutfit::HitThroughArmor(';end=b'bool CCustomOutfit::BonePassBullet';switch=b'    float NewHitPower = hit_power;'
assert generated[:generated.index(start)]==original[:original.index(start)]
assert generated[generated.index(end):]==original[original.index(end):]
old_switch=original[original.index(switch,original.index(start)):original.index(end)]
new_switch=generated[generated.index(switch,generated.index(start)):generated.index(end)]
assert new_switch.count(b'        apply_wear(hit_power);')==2 and new_switch.count(b'        apply_wear(NewHitPower);')==1
assert new_switch.replace(b'        apply_wear(hit_power);',b'        Hit(hit_power, hit_type);').replace(b'        apply_wear(NewHitPower);',b'        Hit(NewHitPower, hit_type);')==old_switch
wrapper=generated[generated.index(start):generated.index(switch,generated.index(start))].decode('utf-8-sig')
ordered(wrapper,'return OXRMP_HitThroughArmor(hit_power, element, ap, add_wound, hit_type, nullptr, nullptr)',
        'if (preview_condition) *preview_condition=GetCondition()','if (!preview_condition) { Hit(power, hit_type); return; }',
        'power *= GetHitImmunity(hit_type)','*preview_condition += -power','clamp(*preview_condition, 0.f, 1.f)')
item=(stock/'inventory_item.cpp').read_text(encoding='utf-8-sig')
ordered(item,'void CInventoryItem::ChangeCondition(float fDeltaCondition)','m_fCondition += fDeltaCondition','clamp(m_fCondition, 0.f, 1.f)')
ordered(h,'struct ArmorPreview','preview_stock_armor','personal::condition_word(GetCondition())','const auto inspect=',
        'OXRMP_HitThroughArmor(power,bone,ap,wound,type,&projected,&wear_power)','personal::condition_word(projected)','*next>*old',
        'personal::condition_word(GetCondition())!=old','personal::condition_word(e.m_fCondition)!=old','ArmorPreview{effective,wound,*old,*next,wear_power==',
        'observed&&exact(e,logical)&&result')
assert 'preview_stock_armor(' not in reg and 'preview_stock_armor(' not in probe
print('MANAGED_STOCK_JACKET_ARMOR_PREVIEW_SOURCE_OK in-memory pinned stock switch parity, same original virtual Hit path, nonmutating exact preview wear; no actual guest hit admission')
# Real independent native outfit-slot primitive and exact two-slot layout.
# Neither this primitive nor a worn logical row is dispatched/admitted yet.
ordered(h,'CSE_ALifeItem* worn_entity_','IKinematics* worn_rig_','worn_table_', 'slot_exact(const CSE_ALifeItem& e)',
        'std::count(inv->m_all.begin()','std::count(inv->m_ruck.begin()', 'worn_entity_==&e','actor->Visual()->dcast_PKinematics()==worn_rig_',
        'inv->ItemFromSlot(OUTFIT_SLOT)==self','CurrPlace()==eItemPlaceSlot&&CurrSlot()==OUTFIT_SLOT',
        'set_outfit_slot(CInventory& inv','expected==row_','e.ID_Parent!=H_Parent()->ID()', 'inv.m_all[all_index]',
        'inv.IsSlotBlocked(OUTFIT_SLOT)','audit_stock_armor(e,expected.id,*rig)','stock_bone_table(config_,*rig)',
        'staged_expected=std::make_unique<SBoneProtections>', 'inv.m_ruck.erase','inv.m_ruck.insert','inv.m_slots[OUTFIT_SLOT].m_pIItem=on?self:nullptr',
        'm_ItemCurrPlace.slot_id=on?OUTFIT_SLOT:NO_ACTIVE_SLOT','m_boneProtection.m_bones_koeff.swap','worn_table_.swap', 'worn_entity_=on?&e:nullptr',
        'inv.CalcTotalWeight','change(equip)','if(exact(e,expected.id))return true','change(!equip)')
slot=h[h.index('bool set_outfit_slot('):h.index('bool prepare(){',h.index('bool set_outfit_slot('))]
assert 'ApplySkinModel(' not in slot and 'OnMoveToSlot(' not in slot and 'inv.SetActiveSlot(' not in slot and 'ReloadBonesProtection(' not in slot
layout=read('adapters/openxray16/managed_ruck_layout.hpp')
assert 'held,escrow,outfit' in layout and '(outfit&&*outfit<n?1u:0u)' in layout and '*outfit!=*escrow' in layout and '*outfit!=*held' in layout
ordered(ruck,'stock_layout()const','ItemFromSlot(OUTFIT_SLOT)','layout.outfit=n','change_native_outfit(','layout->all_before(at)','layout->ruck_before(at)',
        'jacket->set_outfit_slot','shape(se_)','jacket->set_outfit_slot(inv_,*u.entity,expected,!equip,all,offset)',
        'unit_ok(u,true,outside,held,worn,belted)','!held&&!worn&&!belted&&inv_.m_ruck[r]','layout->held==n||layout->outfit==n','s.outfit=outfit.logical',
        'bool unlink(','change_native_outfit(at,false,*row,exact)','inv_.m_all.clear()')
assert 'state.outfit||(state.detector&&state.hand)' in policy
assert 'change_native_outfit(' not in reg
print('MANAGED_STOCK_JACKET_SLOT_SOURCE_OK real same-object stock OUTFIT_SLOT/table/inverse and independent held/offhand/escrow offsets, no live worn admission')

# The exact actual stock virtual Hit (if any) is differentiated from a
# zero-wear event and the original negative-armor no-Hit early return.
ordered(wrapper,'if (preview_wear_input) *preview_wear_input=-1.f','if (!preview_condition) { Hit(power, hit_type); return; }','if (preview_wear_input) *preview_wear_input=power')
ordered(h,'struct WearPending','wear_pending_;bool wear_fault_','wear_power==-1.f&&*next!=*old','if(worn_entity_)','jacket_native::stock_bone_table(config_,rig)','observed=inspect()',
        'begin_stock_wear','!tx.alive()','wear_pending_||wear_fault_','preview_stock_armor','WearPending{tx,&e,actor,e.ID,row_,*preview,type,false}',
        'finish_stock_wear','transaction.same(tx)','wear_pending_.reset()','proof.seen!=proof.preview.wear_power.has_value()','*actual!=proof.preview.after',
        'cancel_stock_wear','proof.seen','abandon_stock_wear()','wear_capture_ready()')
hit=h[h.index('void Hit(float power,ALife::EHitType type)override'):h.index('static std::unique_ptr<LocalUnit> create(',h.index('void Hit(float power,ALife::EHitType type)override'))]
ordered(hit,'worn_entity_','!exact(*entity,row_.id)','transaction.alive()','!wear_pending_->seen','wear_pending_->entity==entity',
        'wear_pending_->preview.wear_power','*wear_pending_->preview.wear_power==power','CCustomOutfit::Hit(power,type)',
        'personal::condition_word(GetCondition())','personal::exact_jacket_condition(observed,GetCondition())','entity->m_fCondition=GetCondition();row_=observed',
        'wear_pending_->preview.after!=*after','wear_fault_=true','wear_pending_->seen=true')
ordered(ruck,'jacket->wear_capture_ready()','struct ArmorWearProof','armor_wear::Kind kind','preview_scripted_telepatic','exact_worn_jacket(actual,owned)','preview_stock_armor(*u.entity,u.logical,*jacket->worn_rig_,power,0,0.f,true,ALife::eHitTypeTelepatic)','preview->add_wound','preview_stock_field','exact_worn_jacket(actual,owned)','preview_stock_armor(*u.entity,u.logical,*jacket->worn_rig_,power,static_cast<s16>(BI_NONE),0.f,true,type)','prepare_stock_armor_wear','case ALife::eHitTypeFireWound:kind=K::fire_wound','case ALife::eHitTypeWound:kind=K::wound','case ALife::eHitTypeStrike:kind=K::strike','case ALife::eHitTypeShock:kind=K::shock','case ALife::eHitTypeTelepatic:','original_scripted==original_field','kind=K::scripted_telepatic','bone!=static_cast<s16>(BI_NONE)','kind=K::psychic_field','default:return {}','original_scripted!=(kind==K::scripted_telepatic)','original_field!=armor_wear::is_stock_field(kind)','add_wound!=armor_wear::stock_wound_flag(kind)','layout->outfit','owned(*u.entity,*u.ticket,u.born.mark())',
        'std::make_unique<ArmorWearProof>','jacket->begin_stock_wear','armor_wear_current','proof.owner.alive()','proof.transaction.mark().alive()',
        'u.born.mark().same(proof.child)','u.ticket->same(proof.ticket)','finish_stock_armor_wear','jacket->finish_stock_wear','proof.finished=true','jacket->wear_fault_=true',
        'armor_wear::Receipt(proof.owner,proof.bag,proof.child,proof.transaction.mark(),proof.native,proof.kind','cancel_stock_armor_wear','jacket->cancel_stock_wear','jacket->abandon_stock_wear()')
receipt=read('adapters/openxray16/managed_jacket_wear_receipt.hpp')
ordered(receipt,'enum class Kind:std::uint8_t','can_add_wound(Kind kind)','kind==Kind::fire_wound||kind==Kind::wound','stock_wound_flag(Kind kind)','can_add_wound(kind)||kind==Kind::scripted_telepatic||is_stock_field(kind)','class Receipt final','friend class oxrmp::managed_supply::StockRuck','friend class oxrmp::managed_supply::Handoff',
        'bool valid()const noexcept','transaction_.alive()','kind_>=Kind::fire_wound&&kind_<=Kind::radiation_material','old&&next&&*next<=*old','called_?after_.condition_bits.has_value():after_==before_',
        'Receipt(const Receipt&)=delete','other.consumed_=true')
handoff=read('adapters/openxray16/managed_supply_checkpoint.hpp')
ordered(handoff,'private_worn_readback','!audited.outfit','personal::valid(audited)','projected.outfit=0','pending_inventory::managed_state(projected)',
        'jacket_damage_source','!owns(owner)','!private_worn_readback(audited)','audited.survival!=survival_expected_','*jacket==*jacket_expected_',
        'note_jacket_wear','!jacket_damage_source(owner,before)','!receipt.valid()','!receipt.owner_.same(owner)','receipt.before_==*jacket_expected_',
        '!private_worn_readback(audited)','audited.outfit!=receipt.after_.id','*jacket=receipt.after_',
        'Kind::radiation_field','audited.metabolism->radiation_bits<expected.metabolism->radiation_bits','expected.metabolism->radiation_bits=audited.metabolism->radiation_bits','expected.health=audited.health','expected.metabolism->power_bits=audited.metabolism->power_bits','if(armor_wear::can_add_wound(receipt.kind_))expected.wounds=audited.wounds','receipt.kind_==armor_wear::Kind::scripted_telepatic||receipt.kind_==armor_wear::Kind::psychic_field','managed_wound::value(*audited.psy_health_bits)>managed_wound::value(*expected.psy_health_bits)','expected.psy_health_bits=audited.psy_health_bits',
        'expected==audited','jacket_expected_=receipt.after_;worn_expected_=audited.native_worn;receipt.consumed_=true')
assert 'prepare_stock_armor_wear' not in reg and 'finish_stock_armor_wear' not in reg # no equipment/UI action
projectile=read('adapters/openxray16/managed_projectile_registry.inc')
ordered(projectile,'worn_condition_readback','exact_worn_jacket(exact,owned)','bag.capture_inventory(exact)','p.capture_wounds(step,jacket)',
        'p.capture_metabolism(step,jacket)','p.capture_psy(step,jacket)','profile_survival(r)','private_worn_readback(*state)',
        'apply_worn_condition','managed_jacket_damage_source(scope,owner,before->state)','prepare_stock_armor_wear',
        'armor_wear_current','const managed_projectile::ArmorImpact','const bool applied=apply(p,armor,attempted)',
        'if(!attempted)bag.cancel_stock_armor_wear','finish_stock_armor_wear','if(!p.actor_->g_Alive())','worn_condition_readback(r,step)',
        'settle_managed_jacket_damage(scope,owner,before->state,after->state,*receipt)',
        'bool apply_worn_projectile','hit.melee?ALife::eHitTypeWound:ALife::eHitTypeFireWound',
        'hit.melee?p.prepare_melee_damage(jacket):p.prepare_projectile_damage(jacket)','p.apply_projectile_damage(hit,&armor,&attempted)',
        'bool apply_worn_static_strike','ALife::eHitTypeStrike,static_cast<s16>(BI_NONE)',
        'p.prepare_worn_static_damage(jacket)','p.apply_worn_static_damage(power,direction,armor,attempted)',
        'bool apply_worn_zone','managed_zone_damage::worn_condition_type(*type)','hit.field||hit.count!=1',
        'p.prepare_zone_damage(*type,jacket)','p.apply_zone_damage(hit,&armor,&attempted)')
shared=projectile[projectile.index('bool apply_worn_condition('):projectile.index('bool apply_worn_projectile(')]
assert shared.count('prepare_stock_armor_wear(')==1 and shared.count('finish_stock_armor_wear(')==1 and shared.count('settle_managed_jacket_damage(')==1
ordered(shared,'const bool strike=','zone=!strike&&managed_zone_damage::worn_condition_type(type)','zone&&(bone!=0||ap!=0.f)',
        'prepare_stock_armor_wear(owner,exact,owned,power,bone,ap,!strike&&!zone,type)')
melee=projectile[projectile.index('Row* melee_owner('):projectile.index('bool queue_managed_melee(')]
ordered(melee,'target.GetOutfit()','worn_condition_readback','managed_jacket_damage_source','prepare_melee_damage(worn->jacket)','profile_wounds(*r)')
# The same actual local native collision is destructively consumed once,
# then forwarded to the exact owner callback only if actually worn.
body=read('adapters/openxray16/native_host_body_owner.inc')
static_contact=body[body.index('bool HostParticipant::apply_static_impact('):body.index('bool HostParticipant::prepare_worn_static_damage(')]
ordered(static_contact,'oxrmp_take_host_static_impact','block_damage_step_end','const float power=','landing_contact=','GodMode()',
        'actor_->GetOutfit())return worn&&worn(power,{contact.direction.x,contact.direction.y,contact.direction.z})','OXRMP_ApplyStaticStrike')
assert static_contact.count('oxrmp_take_host_static_impact(')==1
stock_conditions=(stock/'EntityCondition.cpp').read_text(encoding='utf-8-sig')
static_stock=stock_conditions.split('case ALife::eHitTypeStrike:')[1].split('case ALife::eHitTypeFireWound:')[0]
ordered(static_stock,'case ALife::eHitTypePhysicStrike:','GetHitImmunity(pHDS->hit_type) - m_fBoostStrikeImmunity',
        'm_fHealthLost = hit_power * m_fHealthHitPart;','m_fDeltaPower -= hit_power * m_fPowerHitPart;','bAddWound = false;')
assert 'm_fHitBoneScale' not in static_stock
static_damage=body[body.index('bool CActorCondition::OXRMP_ApplyStaticStrike('):]
ordered(static_damage,'!armor->outfit||!durable_wounds||armor->adds_wound','owner->GetOutfit()!=outfit','OXRMP_CaptureWounds(owner,outfit)',
        'armor->effective*immunity','SHit hit(power,normal,static_cast<IGameObject*>(owner),BI_NONE','hit.add_wound=false',
        'if(attempted)*attempted=true','CEntityCondition::ConditionHit(&hit)','m_fHealthLost==expected_hp&&m_fDeltaHealth==-expected_hp',
        'OXRMP_CommitHealthPowerDeltas','!stock_result','OXRMP_CaptureWounds(owner,outfit)==before')
assert static_damage.count('CEntityCondition::ConditionHit(&hit)')==1
frame=read('adapters/openxray16/native_guest_managed_frame.inc')
ordered(frame,'consume_managed_damage(*r,current_step,exact_ack)','p.apply_static_impact(m.damage_armed',
        'apply_worn_static_strike(*r,current_step,power,direction)','m.wound_capture_fault=true;return fault()')

ordered(pending,'bool jacket_damage_source','!capture_pending_&&!route_source_&&!world_busy()',
        'custody_.jacket_damage_source(owner,before)','bool settle_jacket_damage','custody_.note_jacket_wear(owner,before,after,receipt)')
ordered(ruck,'capture(const Exact& actual)','if(!inventory)return {};','if(s.outfit)','!layout||!layout->outfit||!worn_capture_','s.native_worn=worn_capture_','!s.native_worn||!shape(se_)','managed_checkpoint_state(s)')
assert 'state.outfit||(state.detector&&state.hand)' in policy
print('MANAGED_STOCK_JACKET_WEAR_RECEIPT_SOURCE_OK exact same-child stock virtual Hit mirror, single-use source/owner/condition receipt, preserves no-Hit branch, exact shared native FireWound/Wound/Strike/ordinary zone receipts wired into owner queue and one stock contact, no live active admission')
