"""Source-only native original CoP AV lane + optional private source oracle; never load media or build."""
import argparse,hashlib,re,zipfile
from pathlib import Path
r=Path(__file__).resolve().parents[1]
ap=argparse.ArgumentParser();ap.add_argument('engine',type=Path);ap.add_argument('--scripts',type=Path);ap.add_argument('--configs',type=Path);a=ap.parse_args()
def read(n):return (r/n).read_text(encoding='utf-8-sig')
def stock(n):return (a.engine/'src'/n).read_text(encoding='utf-8-sig')
def ordered(s,*tokens):
    i=0
    for token in tokens:i=s.index(token,i)+len(token)
av=read('adapters/openxray16/cop_surge_av.hpp');pre=read('adapters/openxray16/cop_surge_ppe_preflight.hpp')
scene=read('adapters/openxray16/remote_checkpoint_scene_owner.inc')
ordered(pre,'n>512*1024','version!=1&&version!=2','pre>5||post>5','count>4096','time<=last','shape>5','shape!=4&&!r.skip(14)',
    'positive_keys&&value<=0.f','for(int color=0;color<3;++color)','for(int channel=0;channel<3;++channel)',
    'for(int scalar=0;scalar<7;++scalar)','scalar==5','version==2','r.p[r.n-1]!=0','return length&&!r.n')
ordered(stock('xrCore/PostProcess/PostProcess.cpp'),'CPostProcessValue::load','m_Value.Load_2','CPostProcessColor::load',
    'm_fBase = pReader.r_float','m_Red.Load_2','m_Green.Load_2','m_Blue.Load_2','BasicPostProcessAnimator::Load',
    'FS.exist(full_path, "$level$", name)','FS.exist(full_path, "$game_anims$", name)','F->r_u32()',
    'm_Params[0]->load','m_Params[1]->load','m_Params[2]->load','m_Params[3]->load','m_Params[9]->load',
    'dwVersion >= 0x0002','m_Params[10]->load','F->r_stringZ')
ordered(stock('xrCore/Animation/Envelope.hpp'),'void Load_2(IReader& F)','value = F.r_float()','time = F.r_float()',
    'shape = F.r_u8()','shape != 4','r_float_q16')
ordered(stock('xrCore/Animation/Envelope.cpp'),'void CEnvelope::Load_2','behavior[0] = F.r_u8()','behavior[1] = F.r_u8()',
    'keys.resize(F.r_u16())','keys[i]->Load_2(F)')
ordered(stock('xrGame/level_script.cpp'),'void add_pp_effector','xr_new<CPostprocessAnimator>(id, cyclic)','pp->Load(fn)',
    'void set_pp_effector_factor','pp->SetDesiredFactor(f, f_sp)')
ordered(stock('xrEngine/CameraManager.cpp'),'void CCameraManager::UpdatePPEffectors','pp_affected = pp_identity','SPPInfo l_PPInf = pp_zero',
    'eff->Process(l_PPInf)','pp_affected.add(l_PPInf)','pp_affected.sub(pp_identity)','pp_affected.normalize()',
    'pp_affected.noise.grain = pp_identity.noise.grain','SetPostProcessParams(pp_affected)','void CCameraManager::ResetPP()')
ordered(stock('xrGame/script_sound.cpp'),'CScriptSound::CScriptSound','FS.exist(l_caFileName, "$game_sounds$", caSoundName, ".ogg")',
    'm_sound.create(caSoundName, st_Effect, sound_type)','void CScriptSound::PlayAtPos','m_sound.play_at_pos')
assert 'SOUND_TYPE_NO_SOUND = 0x00000000' in stock('xrServerEntities/ai_sounds.h')
ordered(av,'xr_sound_pin','theme_pin','sound_config_pin','stock_manager()','cop::manager','stock_quake_theme()',
    '"$game_scripts$","xr_sound.script"','"$game_scripts$","sound_theme.script"','"$game_config$","misc\\\\script_sound.ltx"',
    'mounted_shock','flNeedRescan','FS.exist(local,"$level$","surge_shock.ppe")', 'FS.exist(path,"$game_anims$","surge_shock.ppe")','bounded_ppe',
    'class Display','stop_quake','quake_.stop()','quake_.destroy()','void observe','!remote_live_weather::valid(*stage)',
    '!manager_ok_','stage->flags&4','stage->phase>=100','mounted_shock()','xr_new<CPostprocessAnimator>(1,true)',
    'shock_->Load("surge_shock.ppe")','SetDesiredFactor(static_cast<float>(double(stage->phase)/90.),.1f)',
    'stage->flags&8','Engine.Sound.IsSoundEnabled()','DefaultSoundScene==Level().Sound','stock_quake_theme()',
    'ambient\\\\earthquake','quake_.create','quake_.play_at_pos(nullptr,position,sm_Looped)',
    'void begin_render','SPPInfo effect=pp_zero','shock_->Process(effect)','affected.add(effect)','affected.sub(pp_identity)',
    'SetPostProcessParams(affected)','CCameraManager::ResetPP()','~FrameScope(){if(!observed)owner.clear();}')
ordered(av,'void stop_rumble()','rumble_.stop()','rumble_.destroy()','const auto gain=remote_live_weather::rumble_gain(*stage)',
    'if(!gain)stop_rumble()','ambient\\\\blowout_rumble','rumble_.create','rumble_.play_at_pos(nullptr,position,sm_Looped)',
    'rumble_.set_volume(*gain)')
motion=read('adapters/openxray16/cop_surge_camera_preflight.hpp')
ordered(motion,'n>512*1024','chunk!=0x1100','size!=r.n','name<128','last<=first','fps<1.f||fps>240.f',
    'version!=3&&version!=4&&version!=5','old=version==3','channel<6','count>4096','time<=prev','shape>5','shape!=4&&!r.skip(14)','return moving&&!r.n')
ordered(stock('xrCore/Animation/Motion.cpp'),'#define EOBJ_OMOTION 0x1100','#define EOBJ_OMOTION_VERSION 0x0005',
    'CCustomMotion::Load','F.r_stringZ(name)','F.r_u32()','F.r_u32()','F.r_float()',
    'COMotion::LoadMotion','F().find_chunk(EOBJ_OMOTION)','COMotion::Load','CCustomMotion::Load(F)','vers == 0x0003',
    'Load_1(F)','vers == 0x0004','Load_2(F)','vers != EOBJ_OMOTION_VERSION')
ordered(stock('xrGame/ActorEffector.cpp'),'CAnimatorCamEffector::Start','m_objectAnimator->Load(fn)','m_objectAnimator->Play(Cyclic())',
    'CAnimatorCamEffector::ProcessCam','m_objectAnimator->XFORM()','m_objectAnimator->Update(Device.fTimeDelta)',
    'Mdef.i.crossproduct(info.n, info.d)','mr.mul(Mdef, m)','info.d = mr.k','info.n = mr.j','info.p = mr.c')
ordered(av,'mounted_quake_camera','FS.exist(local,"$level$","camera_effects\\\\earthquake.anm")','bounded_camera_motion',
    'void sample_camera()','last_camera_frame_==Device.dwFrame','SCamEffectorInfo info','camera_->ProcessCam(info)',
    'info.fFov!=Device.fFOV','info.r.crossproduct(info.n,info.d)','Level().ObjectSpace.GetBoundingVolume()',
    'distance>2.f','Level().ObjectSpace.RayPick','camera_sample_=CameraSample',
    'void camera_begin_render()','camera_sample_->frame!=Device.dwFrame','same(sample.before_p,Device.vCameraPosition)',
    'device_camera_=CameraDevice','Device.mView.build_camera_dir','void camera_end_render()','Device.mView=saved.view',
    'if(!(stage->flags&8))stop_camera()','stage->phase>=140','mounted_quake_camera()',
    'xr_new<CAnimatorCamEffector>()','SetCyclic(true)','camera_->Start("camera_effects\\\\earthquake.anm")','sample_camera()',
    'void begin_render()','camera_begin_render()','void end_render()','camera_end_render()')
ordered(scene,'bool remote_movement_frame','Display::FrameScope surge_frame','persistent_.remote_acknowledged(exact->grant,exact->body)',
    'checkpoint_native_weather_view(*own)','sky->state.level==campaign_level_id(live_offer_->target.adapter)',
    'exact->body.sample&&environment_visual_current','remote_surge_av_.observe(sky->stage','surge_frame.observed=true',
    'void close(bool authority_lost=false)','remote_surge_av_.clear()','void OnRender()','Display::RenderScope surge_render','BeforeWorldRender()',
    'renderer_.finish_render()','void clear()','remote_surge_av_.clear()','environment_render::release(remote_weather_)')
assert '#include "cop_surge_av.hpp"' in read('adapters/openxray16/static_surface_native.inc')
assert 'add_cam_effector(' not in av and 'Actor()->Cameras' not in av and 'ChangeGameTime(' not in av and 'level.' not in av
if a.scripts or a.configs:
    assert a.scripts and a.configs
    with zipfile.ZipFile(a.scripts) as z:
        files={'xr_sound_pin':z.read('scripts/xr_sound.script'),'theme_pin':z.read('scripts/sound_theme.script')}
        manager=z.read('scripts/surge_manager.script').decode('cp1251')
    with zipfile.ZipFile(a.configs) as z:files['sound_config_pin']=z.read('configs/misc/script_sound.ltx')
    def fnv(b):
        h=0xcbf29ce484222325
        for x in b:h=((h^x)*1099511628211)&((1<<64)-1)
        return h
    for name,length,sha,stamp in re.findall(r'cop::Pin (\w+)\{(\d+),\{\{([^}]+)\}\},UINT64_C\((0x[0-9a-f]+)\)\}',av):
        b=files[name];assert int(length)==len(b) and hashlib.sha1(b).digest()==bytes(int(x,16) for x in sha.split(',')) and int(stamp,16)==fnv(b)
    assert len(files)==3
    assert re.search(r'local surge_shock_pp_eff\s*=\s*1',manager)
    assert 'level.add_pp_effector("surge_shock.ppe", surge_shock_pp_eff, true)' in manager
    assert 'level.set_pp_effector_factor(surge_shock_pp_eff, diff_sec/90, 0.1)' in manager
    assert 'xr_sound.play_sound_looped(db.actor:id(), "surge_earthquake_sound_looped")' in manager
    assert 'self.second_message_given = true' in manager
    assert re.search(r'local earthquake_cam_eff\s*=\s*2',manager)
    assert 'level.add_cam_effector("camera_effects\\\\earthquake.anm", earthquake_cam_eff, true, "")' in manager
    sound=files['sound_config_pin'].decode('cp1251').split('[surge_earthquake_sound_looped]',1)[1].split('[',1)[0]
    assert re.search(r'type\s*=\s*looped',sound) and re.search(r'path\s*=\s*ambient\\earthquake',sound)
    rumble=files['sound_config_pin'].decode('cp1251').split('[blowout_rumble]',1)[1].split('[',1)[0]
    assert re.search(r'type\s*=\s*looped',rumble) and re.search(r'path\s*=\s*ambient\\blowout_rumble',rumble)
    theme=files['theme_pin'].decode('cp1251').split('function looped_sound:play(obj_id)',1)[1].split('\nend',1)[0]
    assert 'sound_object.s3d + sound_object.looped' in theme and 'obj:position()' in theme
    print('PRIVATE_COP_SURGE_AV_ORACLE_OK exact original script/loop config IDs, shape, stock shock factor and loop type; no media copied or executed')
print('COP_SURGE_AV_SOURCE_OK actual signed stage-only stock native original postprocess + local earthquake camera and loops; owner withdrawal, renderer reset, bounded local resource')
