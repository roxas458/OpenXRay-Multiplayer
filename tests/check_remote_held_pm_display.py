#!/usr/bin/env python3
"""Read-only verified original CoP detached first-eye idle/movement visual source audit."""
from pathlib import Path
import sys
import zipfile

ROOT=Path(__file__).resolve().parents[1]
ENGINE=Path(sys.argv[1])
def read(p):return (ROOT/p).read_text(encoding='utf-8')
def stock(p):return (ENGINE/'src'/p).read_text(encoding='utf-8-sig')
def ordered(text,*needles):
    p=-1
    for s in needles:
        q=text.find(s,p+1)
        assert q>p,s
        p=q

endpoint=read('net/src/checkpoint_native_inventory_endpoint.inc')
getter=endpoint.split('Endpoint::checkpoint_native_inventory_idle_hud_view(')[1].split('Endpoint::submit_checkpoint_native_inventory(')[0]
ordered(getter,'checkpoint_native_inventory_optic_view(owner)','if(!held)return {}',
        'inventory.reply->value','!value.jacket_active','checkpoint_inventory_guest_ack(now)','remote_native_held_hud::current(*action,*ack,*held,now)','remote_native_held_hud::project(value,nullptr,cue)',
        'source.bag_edition.reply_basis<=source.inventory.idle_hud_bag_fence','checkpoint_native_bag_view(owner)',
        'remote_native_held_hud::project(value,&bag->image)')
ordered(endpoint,'packet.intent=na::Request{*ack,verb,inv.ordinal+1}','checkpoint_inventory_send',
        '||!sent)return false','inv.idle_hud_bag_fence=p_->checkpoint_motion_guest->bag_edition.sent','++inv.ordinal')
bag=read('net/src/checkpoint_native_bag_impl.inc')
ordered(bag,'checkpoint_bag_verify(*grant,*f,false)','f->basis!=state.pending->serial',
        'state.mirror.receive(*f,*ack,now)','state.reply_basis=f->basis','state.pending.reset()')
presentation=read('core/include/oxrmp/remote_native_held_hud.hpp')
ordered(presentation,'same_weapon(const na::WeaponState&','a.rounds==b.rounds','a.reserve==b.reserve',
        'a.selected==b.selected','na::same_reserves(a,b)','a.fire_mode==b.fire_mode','project(const na::Outcome&',
        'actual.status!=na::Status::idle','!applied||actual.status!=na::Status::applied','!actual.jacket_known','actual.native_discharge','actual.echo_active',
        'native_weapon::private_spec(section)','!actual.jacket_active','Arms::unarmored','!actual.jacket_carried',
        '!w.reserves_known','!bag||!rb::valid(*bag)','!bag->outfit||!bag->hand||bag->detector','na::weapon_state(s)',
        '!same_weapon(w,*observed)','r.id==bag->outfit','personal::condition_value(*row)','std::count_if',
        '!row->native_outfit','Arms::novice','personal::OutfitSection::sunrise','Arms::sunrise')
assert 'hud::project(idle,&bag)' in read('tests/native_guest_action.cpp')
ordered(presentation,'action_receipt(const na::Request&','!req.ordinal','reply.value.status!=na::Status::applied',
        '!ri::follows(req,reply,before)','before.jacket_active','reply.value.jacket_active','before.echo_active','reply.value.echo_active',
        '!before.weapon.hand','!reply.value.weapon.hand','req.verb==na::Verb::reload_pm','reply.value.weapon.rounds>before.weapon.rounds',
        'ActionKind::reload','req.verb==na::Verb::fire_pm_flight','reply.value.native_discharge',
        'unsigned(reply.value.weapon.rounds)+1u==before.weapon.rounds','ActionKind::discharge',
        'same_action(const Action&','native_guest_role::same_owner','current(const Action&','now-a.at<action_window','rb::follows(a.ack,ack)','same_weapon(a.after,weapon)')
recv=read('net/src/checkpoint_native_inventory_impl.inc').split('bool checkpoint_inventory_guest_frame(')[1].split('bool service_checkpoint_inventory(')[0]
ordered(recv,'checkpoint_inventory_verify(*grant,packet,false)','!ri::follows','const bool live_receipt',
        'inventory.pending->intent->ordinal','inventory.held_action=live_receipt&&inventory.reply',
        'remote_native_held_hud::action_receipt','inventory.reply=*packet.result','inventory.received_at=live_receipt?now:Clock::time_point{}')
assert 'inv.held_action.reset()' in endpoint
assert 'hud::action_receipt(shot' in read('tests/native_guest_action.cpp')
assert 'checkpoint_native_inventory_view(' not in getter
visual=read('adapters/openxray16/remote_held_pm_display.hpp')
ordered(visual,'class IdleHeld final','ArmsAsset arms_assets[]','Arms::unarmored','actor_hud_05','wpn_hand_05','Arms::novice','actor_hud_01','wpn_hand_01','Arms::sunrise','actor_hud_05','wpn_hand_05','Root root_;Model hands_,item_','loaded_',
        'remote_bag_display::installed_value(section,key)','body_config::detail::vector(*raw)','pSettings->r_fvector3(section,key)',
        'out.setHPB','out.translate_over(*pos)','aim_recipe(const Asset&','aim_hud_offset_pos_16x9','aim_hud_offset_rot_16x9','zoom_rotate_time','find_arms(held.arms)','!na::valid(item)','equal(arms->outfit,"player_hud_section",arms->section)','nw::private_spec(section)','find_asset(section)',
        'bag::stock_family(stock->family)','*slot!=std::uint8_t(stock->slot)','na::magazine_capacity(item)',
        'equal(name,"hud",a->hud)','equal(arms->section,"visual",arms->model)','equal(arms->section,"ancor_0","lead_gun")',
        'equal(a->hud,"item_visual",a->model)','equal(a->hud,"anm_idle",a->idle)','item.rounds==0','"anm_idle_empty"',
        'hands_position_16x9','item_position','if(aiming||transitioning)','nw::private_fixed_scope(section)','aim_recipe(*a,name,wide)','if(aiming)','if(!empty)','out.hands_cycle+="_aim"','equal(a->hud,"anm_idle_aim"','hud::sprinting(motion)','section==S::svd||section==S::svu','anm_idle_sprint','anm_idle_sprint_empty','hud::moving(motion)&&motion.stance==native_solved_body::Stance::standing',
        'out.hands_cycle+= "_moving"','"anm_idle_moving"','*alias!=out.hands_cycle',
        '"anm_idle_moving_empty"','bag::trim(opened->substr(comma+1))!=a->opened','out.item_cycle=out.hands_cycle',
        'hud::moving(motion)&&bag::installed_value(a->hud,"anm_idle_moving_crouch")',
        'anim.LL_GetMotionDef(motion)','def->flags&esmStopAtEnd','anim.partitions().count()',
        'anim.PlayCycle(part,motion,mixing,nullptr,nullptr)','blend->Callback||blend->CallbackParam||blend->stop_at_end','FS.exist(file,"$game_meshes$",exact_file)','renderer_->model_Create(path)',
        'model.visual->dcast_PKinematicsAnimated()','LL_GetBoneVisible','LL_SetBoneVisible','LL_GetBoneVisible',
        'create(hands_,arms.model,arms.file)','create(item_,a.model','LL_BoneID("lead_gun")','LL_GetBoneRoot()',
        'root_instance.set_callback_overwrite(TRUE)','root_instance.mTransform.identity()',
        'apply_bone(*item_bones,"wpn_scope"','apply_bone(*item_bones,"wpn_silencer"','"wpn_launcher"',
        'play_layout(const Layout& layout)','hands_.anim->ID_Cycle_Safe(layout.hands_cycle.c_str())',
        'item_.anim->ID_Cycle_Safe(layout.item_cycle.c_str())','!layout.empty&&!item_motion.valid()','item_.anim->ID_Cycle_Safe("idle")',
        '!loop_available(*hands_.anim,hands_motion)||!loop_available(*item_.anim,item_motion)',
        'hands_clip_==hands_motion&&item_clip_==item_motion','const BOOL mixing=hands_clip_.valid()?TRUE:FALSE',
        'loop(*hands_.anim,hands_motion,mixing)','loop(*item_.anim,item_motion,mixing)','clear();retry_after_',
        'hands_clip_=hands_motion;item_clip_=item_motion;',
        'UpdateTracks()','CalculateBones_Invalidate()','CalculateBones(TRUE)','clear()noexcept',
        'active.load(std::memory_order_acquire)','renderer_->model_Delete(hands_.visual)','renderer_->model_Delete(item_.visual)',
        'prepare(CLevel& level','&level!=g_pGameLevel','!level.OXRMP_PreparedGuestFrontend()','!find_consumer(GEnv.Render)',
        'psHUD_Flags.test(HUD_LEFT_HANDED)','config(held,wide,motion,aiming,aim_factor_>0.f)','loaded_!=layout->asset||loaded_arms_!=layout->arms','clear()',
        'if(!load(*layout->asset,*layout->arms))','play_action(*layout,held.action)','!play_layout(*layout)','camera.set(right,top,direction,v(frame.position))','update_aim(camera,*layout,aiming)','hands.mul(camera,layout->hands)',
        'LL_GetTransform(*anchor_)','weapon.mul(hands,anchor)','weapon.mulB_43(layout->item)',
        '!finite(camera)||!finite(hands)||!finite(weapon)','image_=Image{&level,level.pHUD,renderer_,&root_')
ordered(visual,'action_clips(const Asset&','action.before.rounds','pSettings->line_exist(a.hud,"anm_reload_empty")',
        'a.opened&&action.before.rounds==1','"anm_reload_empty"','"anm_reload"','"anm_shot_l"','"anm_shots"',
        'bag::installed_value(a.hud,alias)','bag::trim(text->substr(0,comma))','bag::trim(text->substr(comma+1))',
        'finite_cycle_available','anim.LL_GetMotionDef(motion)','anim.LL_GetRootMotion(motion)','definition->flags&esmStopAtEnd','definition->Speed()',
        'root->GetLength()/definition->Speed()','duration<=8.f','play_finite','anim.PlayCycle(part,motion,mixing,nullptr,nullptr)',
        'blend->Callback||blend->CallbackParam||!blend->stop_at_end||!blend->playing','running_finite','LL_PartBlendsCount','LL_PartBlend',
        'b->stop_at_end&&b->playing','play_action','hud::same_action','running_finite','active_action_.reset()',
        'cue->ordinal<=seen_action_->ordinal','seen_action_=*cue','now-cue->at>=hud::start_window',
        'action_clips(*layout.asset,*cue)','finite_cycle_available(*hands_.anim','finite_cycle_available(*item_.anim',
        'play_finite(*hands_.anim','play_finite(*item_.anim','active_action_=*cue')
# Native stock original animation choice.
magazined=stock('xrGame/WeaponMagazined.cpp')
ordered(magazined,'void CWeaponMagazined::PlayAnimReload()','if (bMisfire)','anm_reload_misfire',
        'iAmmoElapsed == 0 ? WhichHUDAnimationExist("anm_reload_empty"','PlayHUDMotion("anm_reload"')
ordered(magazined,'OnShot();','FireTrace(')
stockp=stock('xrGame/WeaponPistol.cpp')
ordered(stockp,'void CWeaponPistol::PlayAnimShoot()','if (iAmmoElapsed > 1)','"anm_shots"','"anm_shot_l"')
for forbidden in ['->OnZoomIn(', '->Action(', '->attach_item(', 'F_entity_Create(', 'submit_checkpoint_','g_player_hud->','on_a_hud_attach(']:
    assert forbidden not in visual,forbidden
render=read('adapters/openxray16/remote_held_hud_pass.hpp')
ordered(render,'class Root final:public IRenderable','data_.hud=true','data_.pROS_Allowed=false','renderable_Render(u32,IRenderable*)override{}',
        'renderable_ROS()override{return nullptr;}','renderable_HUD()override{return true;}','std::atomic<Token*> active{nullptr}',
        'find_consumer(IRender* renderer)','oxrmp_spectator_detached_hud_v1','class Scope final','image->level!=g_pGameLevel','image->level->pHUD!=image->hud','image->renderer!=GEnv.Render','image->frame!=Device.dwFrame',
        'active.compare_exchange_strong(expected,&token_,std::memory_order_release','renderer_fn_(image->renderer,1,&draw_detached)','void drained()noexcept',
        'renderer_fn_(token_.image.renderer,2,&draw_detached)',
        'active.compare_exchange_strong(expected,nullptr,std::memory_order_acq_rel)','~Scope(){if(armed_)std::abort();}',
        'draw_detached(IRender* renderer,u32 context_id)','active.load(std::memory_order_acquire)','renderer!=image.renderer','image.level!=g_pGameLevel',
        'image.renderer!=GEnv.Render','image.frame!=Device.dwFrame','token->submitted.exchange(true,std::memory_order_acq_rel)',
        'image.renderer->add_Visual(context_id,image.root,image.models[i],matrix)')
scene=read('adapters/openxray16/remote_checkpoint_scene_owner.inc')
ordered(scene,'remote_held_hud::IdleHeld held_hud_','const auto& motion_body=exact->body.sample',
        'remote_native_held_hud::has_native_motion(*motion_body)','movement_allowed()','input_.held_hud_presentation(signed_locomotion)','remote_native_held_hud::motion_current(*motion_body)','remote_native_held_hud::sprinting(*motion_body)','inventory->jacket_known&&inventory->jacket_active','subscribe_checkpoint_native_bag(*own)',
        'checkpoint_native_inventory_idle_hud_view(*own)','presented&&held_hud_.suppress_optic(*presented)',
        'input_.precision_held()&&!leaving_optic&&!native_sprint','checkpoint_native_inventory_optic_view(*own)','installed_fov(*held,g_fov)',
        'if(held_context&&presented)','input_.precision_held()&&!leaving_optic&&!native_sprint','!aiming&&!installed_optic',
        'aiming&&installed_optic&&!remote_native_optic::fixed_scope(presented->weapon)',
        'held_hud_.prepare(level_,*presented,*actual,*motion_body,aiming)',
        'void OnFrame()override','held_hud_.disarm()','void OnRender()override','render_frame_==Device.dwFrame',
        'remote_held_hud::Scope held_graph(movement_allowed()&&input_.held_hud_presentation(held_hud_.signed_locomotion())?held_hud_.image()',
        'GEnv.Render->BeforeWorldRender();GEnv.Render->Calculate();GEnv.Render->Render();GEnv.Render->AfterWorldRender();',
        'if(!renderer_.finish_render())','if(held_graph.armed())std::abort()','held_graph.drained()',
        'void clear()noexcept','renderer_.finish_render()','held_hud_.clear()','camera_scene_.clear()','renderer_.clear()')
view=read('adapters/openxray16/managed_view_input.hpp')
ordinary=view.split('bool ordinary_hud_presentation()')[1].split('bool idle_presentation()')[0]
assert '!pending_jump_' in ordinary and '!keys_[precision]' in ordinary and '!keys_[jump]' in ordinary and '!sprint_latched_' in ordinary
assert 'keys_[forward]' not in ordinary and 'keys_[crouch_left]' not in ordinary
assert 'ordinary_hud_presentation()' in read('tests/managed_view_input.cpp') and 'held_hud_presentation(true)' in read('tests/managed_view_input.cpp')
held_gate=view.split('bool held_hud_presentation(bool solved_locomotion=false)')[1].split('bool ordinary_hud_presentation()')[0]
assert '!pending_jump_' in held_gate and '!keys_[jump]' in held_gate and '!keys_[sprint]' in held_gate and '!sprint_latched_' in held_gate
assert '!keys_[precision]' not in held_gate and 'solved_locomotion||' in held_gate
solved=read('core/include/oxrmp/native_solved_body.hpp')
ordered(solved,'enum class HudMotion:std::uint8_t {unknown,idle,moving,sprint}',
        'HudMotion hud_motion=HudMotion::unknown','a.hud_motion==b.hud_motion','valid_hud_motion',
        's.hud_motion==HudMotion::moving','return s.moving','s.hud_motion==HudMotion::sprint',
        's.moving&&s.grounded&&!s.jumping&&!s.at_wall&&s.stance==Stance::standing','if(!valid_hud_motion(s))',
        'std::uint8_t(s.hud_motion)<<5','flags>127','s.hud_motion=HudMotion((flags>>5)&3)')
controller=read('adapters/openxray16/native_guest_motion_actor.inc').split('HostController::observe')[1]
ordered(controller,'oxrmp_active_guest_body_facts','GetVelocity(velocity)','a.mstate_real=','a.mstate_real|=mcSprint',
        'CEntity::SEntityState hud_state','a.g_State(hud_state)','hud_state.bSprint?H::sprint:a.AnyMove()?H::moving:H::idle',
        'return SolvedBody{','facts.body_step,hud_motion')
ordered(read('adapters/openxray16/native_guest_managed_frame.inc'),'solved_body_observation','active_sample_->step!=step',
        'native_solved_body::Sample sample','sample.hud_motion=s.hud_motion')
ordered(read('net/src/native_solved_body_endpoint.inc'),'ns::Frame frame','frame.sample->hud_motion=ns::HudMotion::unknown','ns::wire::encode(frame)')
ordered(presentation,'has_native_motion','valid_hud_motion(s)','HudMotion::unknown','motion_current','s.body.health',
        'has_native_motion(s)||(s.grounded&&!s.jumping)','sprinting','HudMotion::sprint','moving','HudMotion::moving:s.moving')
stock_actor=stock('xrGame/Actor_Weapon.cpp')
ordered(stock_actor,'BOOL CActor::g_State','state.bJump = !!(mstate_real & mcJump)','state.bCrouch = !!(mstate_real & mcCrouch)',
        'state.bSprint = !!(mstate_real & mcSprint)')
assert 'bool AnyMove() { return (mstate_real & mcAnyMove) != 0; }' in stock('xrGame/Actor.h')
ordered(visual,'void update_aim','Device.dwFrame-aim_frame_>1','position.mul(aim_factor_)','rotation.mul(aim_factor_)',
        'offset.rotateX(rotation.x)','axis.rotateY(rotation.y)','offset.mulA_43(axis)','axis.rotateZ(rotation.z)',
        'offset.translate_over(position)','camera.mulB_43(offset)','Device.fTimeDelta/layout.aim->seconds',
        'bool suppress_optic','cue->kind!=hud::ActionKind::reload','hud::same_action','running_finite','now-cue->at<hud::start_window',
        'cue->ordinal>seen_action_->ordinal')
stockweapon=stock('xrGame/Weapon.cpp')
ordered(stockweapon,'#define ROTATION_TIME 0.25f','zoom_rotate_time','void CWeapon::Reload() { OnZoomOut(); }',
        'void CWeapon::UpdateHudAdditonal(Fmatrix& trans)','curr_offs.mul(m_zoom_params.m_fZoomRotationFactor)',
        'curr_rot.mul(m_zoom_params.m_fZoomRotationFactor)','hud_rotation.rotateX','hud_rotation_y.rotateY',
        'hud_rotation.mulA_43(hud_rotation_y)','hud_rotation_y.rotateZ','hud_rotation.mulA_43(hud_rotation_y)',
        'hud_rotation.translate_over(curr_offs)','trans.mulB_43(hud_rotation)','Device.fTimeDelta / m_zoom_params.m_fZoomRotateTime')
assert 'bool CWeapon::MovingAnimAllowedNow() { return !IsZoomed(); }' in stockweapon
ordered(magazined,'void CWeaponMagazined::PlayAnimAim()','"anm_idle_aim"','void CWeaponMagazined::PlayAnimIdle()','if (IsZoomed())','PlayAnimAim()')
ordered(stockp,'void CWeaponPistol::PlayAnimIdle()','TryPlayAnimIdle()','iAmmoElapsed == 0','"anm_idle_empty"','inherited::PlayAnimIdle()')

assert 'opened_!=layout->empty' not in visual # no OGF reload on empty-slide/locomotion transition
hudpatch=read('tools/patch_prepared_guest_hud.py')
assert 'draw_detached' not in hudpatch # prepared CHUDManager remains completely offline
renderer=read('tools/patch_spectator_render.py')
ordered(renderer,'static OXRMP_DetachedHudFn oxrmp_detached_hud = nullptr','if (action == 2 && oxrmp_detached_hud) return false;',
        'oxrmp_spectator_detached_hud_v1(IRender* expected','if (!action) return true;',
        '!oxrmp_spectator_sync || !oxrmp_spectator_camera_allowed','if (oxrmp_detached_hud) return false;',
        'oxrmp_detached_hud_frame = Device.dwFrame','if (oxrmp_detached_hud != callback','if (oxrmp_detached_hud_consumed)',
        '!graph.mapHUD.empty() || !graph.mapHUDSorted.empty() || !graph.mapHUDEmissive.empty()',
        'oxrmp_detached_hud = nullptr;', 'void CRender::OXRMP_ConsumeDetachedHud','oxrmp_detached_hud_consumed = true;',
        'oxrmp_detached_hud(this,context_id)','r__dsgraph_render.cpp','Actual main HUD render consumer, AFTER CRender::Render early exits.',
        'OXRMP_ConsumeDetachedHud(context_id,o.is_main_pass && o.phase == CRender::PHASE_NORMAL && o.pmask[0] && o.pmask[1])')
actualrender=stock('Layers/xrRender_R2/r2_R_render.cpp')
ordered(actualrender,'void CRender::Render()','m_bFirstFrameAfterReset','return;','r_main.sync();',
        'dsgraph.render_hud();','dsgraph.render_emissive();','dsgraph.render_sorted();')
playerhud=stock('xrGame/player_hud.cpp')
ordered(playerhud,'u32 attachable_hud_item::anim_play','ka->ID_Cycle_Safe(item_anm_name)','ka->ID_Cycle_Safe("idle")',
        'root_binst.set_callback_overwrite(TRUE)','root_binst.mTransform.identity()',
        'void player_hud::render_hud','GEnv.Render->add_Visual(context_id, root, m_model->dcast_RenderVisual(), m_transform)',
        'void player_hud::update(const Fmatrix& cam_trans)','m_attach_offset.setHPB','m_transform.mul(trans, m_attach_offset)',
        'void player_hud::calc_transform','LL_GetTransform(m_ancors[attach_slot_idx])','result.mul(m_transform, ancor_m)','result.mulB_43(offset)')
weapon=stock('xrGame/Weapon.cpp')
ordered(weapon,'void CWeapon::UpdateHUDAddonsVisibility','m_eScopeStatus == ALife::eAddonDisabled','wpn_scope, FALSE, TRUE',
        'm_eSilencerStatus == ALife::eAddonDisabled','wpn_silencer, FALSE, TRUE','m_eGrenadeLauncherStatus == ALife::eAddonDisabled')
graph=stock('Layers/xrRender/r__dsgraph_build.cpp')
ordered(graph,'root && root->renderable_HUD()','mapHUD.insert_anyway','if (o.is_main_pass && (o.sector_id == IRender_Sector::INVALID_SECTOR_ID))','pHUD->Render_Last(context_id)',
        'if (o.is_main_pass)','pHUD->Render_Last(context_id)')
assert 'r_main.sync();' in read('tools/patch_spectator_render.py')
pistol=stock('xrGame/WeaponPistol.cpp')
ordered(pistol,'void CWeaponPistol::PlayAnimIdle()','if (iAmmoElapsed == 0)','"anm_idle_empty"','inherited::PlayAnimIdle()')
ordered(pistol,'void CWeaponPistol::PlayAnimIdleMoving()','if (iAmmoElapsed == 0)','"anm_idle_moving_empty"','inherited::PlayAnimIdleMoving()')
hud=stock('xrGame/HudItem.cpp')
ordered(hud,'bool CHudItem::TryPlayAnimIdle()','if (st.bSprint)','if (pActor->AnyMove())',
        'if (!st.bCrouch && isHUDAnimationExist("anm_idle_moving"))','PlayAnimIdleMoving()',
        'if (st.bCrouch && isHUDAnimationExist("anm_idle_moving_crouch"))','PlayAnimIdleMovingCrouch()','return false;')
ordered(pistol,'void CWeaponPistol::PlayAnimIdleSprint()','if (iAmmoElapsed == 0)','"anm_idle_sprint_empty"','inherited::PlayAnimIdleSprint()')
ordered(hud,'void CHudItem::PlayAnimIdleSprint()','WhichHUDAnimationExist("anm_idle_sprint"','PlayHUDMotion(anim_name','PlayHUDMotion("anm_idle"')
assert 'CWeaponHPSA : public CWeaponPistol' in stock('xrGame/WeaponHPSA.h')
import re
assets_pattern=r'\{S::(\w+),"(\w+)",R"\(([^"]+)\)","(\w+)",(nullptr|"\w+"),(\d),(\d),(\d)\}'
assets=re.findall(assets_pattern,visual)
catalog=read('core/include/oxrmp/native_weapon_catalog.hpp')
private=re.findall(r'\{Section::(\w+),Family::\w+,Ammo::',catalog.split('private_specs[]{')[1].split('};')[0])
assert len(assets)==19 and sorted(x[0] for x in assets)==sorted(private)
assert {"abakan","g36","l85"} <= set(private)
for section,mode in [('abakan','{{1,2,-1}},3'),('g36','{{1,3,-1}},3'),('l85','{{1,-1,0}},2')]:
    assert mode in next(line for line in catalog.split('private_specs[]{')[1].splitlines() if 'Section::'+section+',' in line)
recipe=read('adapters/openxray16/managed_pm_recipe.hpp')
ordered(recipe,'control_inertion_text(std::string_view raw)',"raw.back()=='f'",'raw.remove_suffix(1)','body_config::detail::scalar(raw)','*value>=.01f&&*value<=100.f')
provider=read('adapters/openxray16/managed_stock_pm.hpp')
ordered(provider,'control_inertion(const Reader& r,const char* s)','r.present(s,"control_inertion_factor")','r.text(s,"control_inertion_factor")','pm_recipe::control_inertion_text(raw)','r.ini->r_float(s,"control_inertion_factor")==*value','const auto control=control_inertion(r,s)')
ordered(stock('xrCore/xr_ini.cpp'),'bool _parse(pstr dest, pcstr src)','if (isspace((u8)*src))','*dest++ = *src++','float CInifile::r_float','return float(atof(C));')
ordered(stock('xrGame/CustomOutfit.cpp'),'player_hud_section','g_player_hud->load(pSettings->r_string(cNameSect(), "player_hud_section"))','g_player_hud->load_default()')
assert 'load_default() { load("actor_hud_05"); }' in stock('xrGame/player_hud.h')
print('REMOTE_ORIGINAL_IDLE_HUD_SOURCE_OK exact own held unworn or independently proven worn signed native idle/moving/sprint/airborne solved receipt, original separate stock hands/item/idle/movement/sprint/paid finite reload and discharge/anchor, actual prepared main HUD pass and drained graph; no local gameplay')

# Optional original user archive check; no game data is copied into the repo.
if len(sys.argv)>2:
    sections={}
    with zipfile.ZipFile(sys.argv[2]) as z:
        for path in ['configs/creatures/actor.ltx','configs/misc/outfit.ltx']+[p for p in z.namelist() if p.startswith('configs/weapons/') and p.endswith('.ltx')]:
            current=None
            for raw in z.read(path).decode('cp1251').splitlines():
                line=raw.split(';',1)[0].strip()
                if line.startswith('[') and ']' in line:
                    current=line[1:line.index(']')].strip()
                    parents=line[line.index(']')+1:].strip().lstrip(':').strip().split(',')
                    sections[current]=([p.strip() for p in parents if p.strip()],{})
                elif current and '=' in line:
                    key,value=line.split('=',1);sections[current][1][key.strip()]=value.strip()
    def resolve(name,seen=frozenset()):
        if name in seen or name not in sections:return {}
        ps,own=sections[name];v={}
        for parent in ps:v.update(resolve(parent,seen|{name}))
        v.update(own);return v
    for outfit,section,n in [('novice_outfit','actor_hud_01','01'),('stalker_outfit','actor_hud_05','05')]:
        assert resolve(outfit)['player_hud_section']==section
        arms=resolve(section)
        assert arms['visual']==r'dynamics\weapons\wpn_hand\wpn_hand_'+n and arms['ancor_0']=='lead_gun'
    suffixed=0
    for section,hud,model,idle,opened,scope,silencer,launcher in assets:
        base=resolve('wpn_'+section);h=resolve(hud)
        assert base['hud']==hud and h['item_visual']==model and h['anm_idle']==idle and h['attach_place_idx']=='0',section
        assert (scope,silencer,launcher)==tuple(base[k] for k in ('scope_status','silencer_status','grenade_launcher_status')),section
        assert h['anm_idle_moving']==idle+'_moving' and 'anm_idle_moving_crouch' not in h,section
        sprint=idle+('_moving' if section in ('svd','svu') else '_sprint')
        assert h['anm_idle_sprint']==sprint,section
        assert 'anm_idle_jump' not in h and 'anm_idle_fall' not in h,section
        inertia=base.get('control_inertion_factor','1')
        suffixed+=inertia.endswith('f')
        assert re.fullmatch(r'[0-9]+(?:\.[0-9]+)?f?',inertia) and .01<=float(inertia[:-1] if inertia.endswith('f') else inertia)<=100
        assert base['hand_dependence']=='1'
        if section in ('abakan','g36','l85'):
            assert base['class']=='WP_AK74' and base['slot']=='2' and base['ammo_mag_size']=='30'
            assert base['animation_slot']=='2' and base['sprint_allowed']=='true' and base['default_to_ruck']=='false'
            assert not ({'script_binding','custom_data','quest_item'}|{f'use{n}_{kind}functor' for n in range(1,5) for kind in ('','action_')})&base.keys()
            assert tuple(x.strip() for x in base['ammo_class'].split(','))=={'abakan':('ammo_5.45x39_fmj','ammo_5.45x39_ap'),'g36':('ammo_5.56x45_ss190','ammo_5.56x45_ap'),'l85':('ammo_5.56x45_ss190','ammo_5.56x45_ap')}[section]
            assert tuple(x.strip() for x in base['fire_modes'].split(','))=={'abakan':('1','2','-1'),'g36':('1','3','-1'),'l85':('1','-1')}[section]
        stem=idle[:-5]
        assert h['anm_shots']==stem+'_shoot' and h['anm_reload']==stem+'_reload',section
        assert h['anm_idle_aim']==stem+'_idle_aim',section
        if scope!='1':
            assert float(base.get('zoom_rotate_time','0.25'))==.25,section
            for suffix in ('','_16x9'):
                pos=[float(x) for x in h['aim_hud_offset_pos'+suffix].split(',')]
                rot=[float(x) for x in h['aim_hud_offset_rot'+suffix].split(',')]
                assert len(pos)==len(rot)==3 and sum(v*v for v in pos)<=4 and max(map(abs,rot))<=3.141593,section
        if 'anm_reload_empty' in h:
            assert [v.strip() for v in h['anm_reload_empty'].split(',')]==[stem+'_reload',stem+'_close'],section
        if base['class'] in ('WP_PM','WP_HPSA'):
            assert [v.strip() for v in h['anm_shot_l'].split(',')]==[stem+'_shoot',stem+'_open'],section
            assert [v.strip() for v in h['anm_idle_empty'].split(',')]==[idle,opened.strip('"')],section
            assert [v.strip() for v in h['anm_idle_moving_empty'].split(',')]==[idle+'_moving',opened.strip('"')],section
            assert [v.strip() for v in h['anm_idle_sprint_empty'].split(',')]==[sprint,opened.strip('"')],section
        else: assert opened=='nullptr',section
        for key in ['hands_position','hands_orientation','hands_position_16x9','hands_orientation_16x9','item_position','item_orientation']:
            vec=[float(x) for x in h[key].split(',')]
            assert len(vec)==3 and (sum(v*v for v in vec)<=4 if 'position' in key else max(map(abs,vec))<=720),section
    assert suffixed==8
    print('PRIVATE_COP_IDLE_PRESENTATION_ORACLE_OK all 19 closed display sets, local transforms, addon status and class-specific idle/movement/sprint; no retail assets included')
