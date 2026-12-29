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
        'inventory.reply->value','!value.jacket_active','remote_native_held_hud::project(value,nullptr)',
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
        'actual.status!=na::Status::idle','!actual.jacket_known','actual.native_discharge','actual.echo_active',
        'native_weapon::private_spec(section)','!actual.jacket_active','Arms::unarmored','!actual.jacket_carried',
        '!w.reserves_known','!bag||!rb::valid(*bag)','!bag->outfit||!bag->hand||bag->detector','na::weapon_state(s)',
        '!same_weapon(w,*observed)','r.id==bag->outfit','personal::condition_value(*row)','std::count_if',
        '!row->native_outfit','Arms::novice','personal::OutfitSection::sunrise','Arms::sunrise')
assert 'hud::project(idle,&bag)' in read('tests/native_guest_action.cpp')
assert 'checkpoint_native_inventory_view(' not in getter
visual=read('adapters/openxray16/remote_held_pm_display.hpp')
ordered(visual,'class IdleHeld final','ArmsAsset arms_assets[]','Arms::unarmored','actor_hud_05','wpn_hand_05','Arms::novice','actor_hud_01','wpn_hand_01','Arms::sunrise','actor_hud_05','wpn_hand_05','Root root_;Model hands_,item_','loaded_',
        'remote_bag_display::installed_value(section,key)','body_config::detail::vector(*raw)','pSettings->r_fvector3(section,key)',
        'out.setHPB','out.translate_over(*pos)','find_arms(held.arms)','!na::valid(item)','equal(arms->outfit,"player_hud_section",arms->section)','nw::private_spec(section)','find_asset(section)',
        'bag::stock_family(stock->family)','*slot!=std::uint8_t(stock->slot)','na::magazine_capacity(item)',
        'equal(name,"hud",a->hud)','equal(arms->section,"visual",arms->model)','equal(arms->section,"ancor_0","lead_gun")',
        'equal(a->hud,"item_visual",a->model)','equal(a->hud,"anm_idle",a->idle)','item.rounds==0','"anm_idle_empty"',
        'hands_position_16x9','item_position','motion.moving&&motion.stance==native_solved_body::Stance::standing',
        'out.hands_cycle+= "_moving"','"anm_idle_moving"','*alias!=out.hands_cycle',
        '"anm_idle_moving_empty"','bag::trim(opened->substr(comma+1))!=a->opened','out.item_cycle=out.hands_cycle',
        'motion.moving&&bag::installed_value(a->hud,"anm_idle_moving_crouch")',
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
        'psHUD_Flags.test(HUD_LEFT_HANDED)','config(held,wide,motion)','loaded_!=layout->asset||loaded_arms_!=layout->arms','clear()',
        'if(!load(*layout->asset,*layout->arms))','!play_layout(*layout)','camera.set(right,top,direction,v(frame.position))','hands.mul(camera,layout->hands)',
        'LL_GetTransform(*anchor_)','weapon.mul(hands,anchor)','weapon.mulB_43(layout->item)',
        '!finite(camera)||!finite(hands)||!finite(weapon)','image_=Image{&level,level.pHUD,renderer_,&root_')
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
        'movement_allowed()&&input_.ordinary_hud_presentation()','!installed_optic&&motion_body&&motion_body->grounded',
        '!motion_body->jumping','motion_body->body.health','inventory->jacket_known&&inventory->jacket_active','subscribe_checkpoint_native_bag(*own)',
        'checkpoint_native_inventory_idle_hud_view(*own)','held_hud_.prepare(level_,*held,*actual,*motion_body)',
        'void OnFrame()override','held_hud_.disarm()','void OnRender()override','render_frame_==Device.dwFrame',
        'remote_held_hud::Scope held_graph(movement_allowed()&&input_.ordinary_hud_presentation()?held_hud_.image()',
        'GEnv.Render->BeforeWorldRender();GEnv.Render->Calculate();GEnv.Render->Render();GEnv.Render->AfterWorldRender();',
        'if(!renderer_.finish_render())','if(held_graph.armed())std::abort()','held_graph.drained()',
        'void clear()noexcept','renderer_.finish_render()','held_hud_.clear()','camera_scene_.clear()','renderer_.clear()')
view=read('adapters/openxray16/managed_view_input.hpp')
ordinary=view.split('bool ordinary_hud_presentation()')[1].split('bool idle_presentation()')[0]
assert '!pending_jump_' in ordinary and '!keys_[precision]' in ordinary and '!keys_[jump]' in ordinary and '!sprint_latched_' in ordinary
assert 'keys_[forward]' not in ordinary and 'keys_[crouch_left]' not in ordinary
assert 'ordinary_hud_presentation()' in read('tests/managed_view_input.cpp')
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
print('REMOTE_ORIGINAL_IDLE_HUD_SOURCE_OK exact own held unworn or independently proven worn grounded solved receipt, original separate stock hands/item/idle/movement/anchor, actual prepared main HUD pass and drained graph; no local gameplay')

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
        if base['class'] in ('WP_PM','WP_HPSA'):
            assert [v.strip() for v in h['anm_idle_empty'].split(',')]==[idle,opened.strip('"')],section
            assert [v.strip() for v in h['anm_idle_moving_empty'].split(',')]==[idle+'_moving',opened.strip('"')],section
        else: assert opened=='nullptr',section
        for key in ['hands_position','hands_orientation','hands_position_16x9','hands_orientation_16x9','item_position','item_orientation']:
            vec=[float(x) for x in h[key].split(',')]
            assert len(vec)==3 and (sum(v*v for v in vec)<=4 if 'position' in key else max(map(abs,vec))<=720),section
    assert suffixed==8
    print('PRIVATE_COP_IDLE_PRESENTATION_ORACLE_OK all 19 closed display sets, local transforms, addon status and class-specific idle/movement; no retail assets included')
