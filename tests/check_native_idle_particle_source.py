"""Read-only pinned stock idle particle witness, optional codec, renderer inverse."""
import sys
from pathlib import Path
root=Path(__file__).resolve().parents[1]
pin=Path(sys.argv[1]) if len(sys.argv)>1 else root/'engines/openxray16'
sys.path.insert(0,str(root/'tools'))
from patch_environment import idle_particle_edits
from patch_managed_zone import edits as managed_zone_edits
def ordered(s,*tokens):
    i=0
    for token in tokens:i=s.index(token,i)+len(token)
stock=pin/'src'/'xrGame'
plain=idle_particle_edits(pin,{})
combined=idle_particle_edits(pin,managed_zone_edits(pin,{}))
assert set(plain)==set(combined)=={stock/n for n in ('ParticlesObject.h','ParticlesObject.cpp','CustomZone.h','CustomZone.cpp')}
zone=combined[stock/'CustomZone.cpp'].decode('utf-8-sig')
ordered(zone,'bool CCustomZone::OXRMP_ObservedIdleParticle','IsEnabled()&&m_pIdleParticles&&m_sIdleParticles.size()',
        'm_pIdleParticles->OXRMP_ObservedIdle(asset,parent,birth)&&asset==m_sIdleParticles',
        'void CCustomZone::PlayIdleParticles','CParticlesObject::Create(m_sIdleParticles.c_str(), FALSE)',
        'm_pIdleParticles->UpdateParent(XFORM(), zero_vel)','m_pIdleParticles->Play(false)',
        'void CCustomZone::StopIdleParticles','m_pIdleParticles->Stop(FALSE)','CParticlesObject::Destroy(m_pIdleParticles)')
assert 'OXRMP_ManagedTouch' in zone # preserve original contact overlay
p=combined[stock/'ParticlesObject.cpp'].decode('utf-8-sig')
ordered(p,'void CParticlesObject::Play(bool bHudMode)','V->Play();','PerformAllTheWork(0);','m_bStopping = false;',
        'static std::atomic<u64> births{0}','m_oxrmp_play_birth=old==u64(-1)?0:old+1',
        'void CParticlesObject::play_at_pos','m_oxrmp_parent_exact=false;m_oxrmp_play_birth=0',
        'void CParticlesObject::SetXFORM','m_oxrmp_parent_exact=false',
        'void CParticlesObject::UpdateParent','V->UpdateParent(m, vel, FALSE);','m_oxrmp_parent=m;',
        'm_oxrmp_parent_exact=vel.x==0.f&&vel.y==0.f&&vel.z==0.f',
        'bool CParticlesObject::OXRMP_ObservedIdle','m_bDead||m_bStopping||mt_dt||m_bAutoRemove||!m_bLooped',
        '!m_oxrmp_parent_exact||!m_oxrmp_play_birth||!spatial.node_ptr','getType()!=MT_PARTICLE_GROUP','!IsPlaying()',
        'm.i.x!=1.f','visual->GetHudMode()','asset=Name()','parent=m_oxrmp_parent;birth=m_oxrmp_play_birth')
assert p.count('shedule_register();')==(stock/'ParticlesObject.cpp').read_text(encoding='utf-8-sig').count('shedule_register();')
h=(root/'adapters/openxray16/native_zone_observation.hpp').read_text()
ordered(h,'sim.objects().object(cse->ID,true)!=cse','graph->valid_vertex_id(cse->m_tGraphID)','Level().name().c_str()',
        'result.push_back(row)','obj->Local()&&obj->is_spawned()&&cse->m_tClassID==obj->GetClassId()',
        'OXRMP_ObservedIdleParticle(asset,parent,birth)','native_rig::orientation(parent)','ns::idle_asset','contains(parent.c)',
        'particle{birth,fingerprint','particle.origin_cm','idle->push_back(particle)')
render=(root/'adapters/openxray16/native_idle_particles_display.hpp').read_text()
# The renderer's versioned local preflight stays in its own backend. The
# guest never traverses cross-backend CPGDef pointers or accepts an asset
# before resolution of all actual stock group effect dependencies.
from patch_spectator_render import renderer_edits,idle_library_edits
spectator=renderer_edits(pin)
checked=idle_library_edits(pin,spectator)
renderer=pin/'src/Layers/xrRender_R2/r2.cpp'
library=pin/'src/Layers/xrRender/PSLibrary.cpp'
assert set(spectator)&set(checked)=={renderer}
assert set(checked)=={renderer,library,pin/'src/Layers/xrRender/PSLibrary.h'}
safe_render=checked[renderer].decode('utf-8-sig')
ordered(safe_render,'extern ENGINE_API bool g_bRendering;','namespace xray::render::RENDER_NAMESPACE',
        'oxrmp_idle_particle_group_v1(IRender* expected','expected != &RImplementation || expected != GEnv.Render',
        '!oxrmp_spectator_sync || !oxrmp_spectator_camera_allowed || ::g_bRendering',
        'RImplementation.PSLibrary.OXRMP_ResolveIdleGroup(fingerprint, output, capacity)')
# Do not alter primary or group stock allocation paths.
original=renderer.read_text(encoding='utf-8-sig')
def stock_create(txt):
    return txt[txt.index('IRenderVisual* CRender::model_CreatePE('):txt.index('void CRender::models_Prefetch()')]
assert stock_create(original)==stock_create(safe_render)
safe=checked[library].decode('utf-8-sig')
ordered(safe,'oxrmp_idle_fingerprint(std::string_view name)','name.size() > 160','14695981039346656037ull',
        'hash ^= c;','hash *= 1099511628211ull','bool CPSLibrary::OXRMP_ResolveIdleGroup','output[0] = 0',
        'm_PGDs.size() > 32768','m_PEDs.size() > 32768','for (auto* candidate : m_PGDs)',
        'xr_strcmp(before, name) > 0','oxrmp_idle_fingerprint(name) != fingerprint','if (chosen) return false;',
        'FindPGD(chosen->m_Name.c_str()) != chosen','chosen->m_Effects.empty()',
        'chosen->m_Name.size() >= capacity','chosen->m_fTimeLimit > 0.f','for (auto* candidate : m_PEDs)','xr_strcmp(before, candidate->Name()) > 0',
        'if (FindPED(chosen->m_Name.c_str())) return false;',
        'const auto exact_effect','FindPEDIt(name)','it != m_PEDs.begin()','it + 1 != m_PEDs.end()',
        'def.m_MaxParticles <= 0','def.m_Actions.size() < sizeof(u32)','actions > 1024',
        'PS::CPEDef::dfTimeLimit','free_child && !timed',
        'for (const auto* effect : chosen->m_Effects)','!exact_effect(effect->m_EffectName, false)',
        'E::flOnPlayChild) && !exact_effect(effect->m_OnPlayChildName, false)',
        'E::flOnBirthChild) && !exact_effect(effect->m_OnBirthChildName, true)',
        'E::flOnDeadChild) && !exact_effect(effect->m_OnDeadChildName, true)',
        'E::flOnPlayChildRewind)','if (!enabled) return false;',
        'std::memcpy(output, chosen->m_Name.c_str(), chosen->m_Name.size() + 1)')
assert 'particles_systems_library_interface.hpp' not in render and 'particles_group_begin()' not in render
group=(pin/'src/Layers/xrRender/ParticleGroup.cpp').read_text(encoding='utf-8-sig')
ordered(group,'void CParticleGroup::SItem::StartRelatedChild','RImplementation.model_CreatePE(eff_name)',
        'void CParticleGroup::SItem::StartFreeChild','RImplementation.model_CreatePE(nm)','if (!C->IsLooped())',
        "Can't use looped effect", 'void OnGroupParticleBirth','flOnBirthChild','m_OnBirthChildName',
        'flOnPlayChild','m_OnPlayChildName','void OnGroupParticleDead','flOnDeadChild','m_OnDeadChildName',
        'BOOL CParticleGroup::Compile','m_Def->m_Effects.begin()','model_CreatePE((*e_it)->m_EffectName.c_str())')
ordered(render,'if(!asset||!environment.m_pRender||!GEnv.Render)return {};','using Query=bool(*)(IRender*,std::uint64_t,char*,std::size_t)',
        'char name[161]{}','query(GEnv.Render,asset,name,sizeof(name))','name[160]','ns::idle_asset(name)!=asset',
        'oxrmp_idle_particle_group_v1','GetModuleHandleW(module)','GetProcAddress(handle,symbol)',
        'dlopen("xrRender_GL.so",RTLD_NOLOAD|RTLD_NOW)','dlsym(handle,symbol)','checked(query);dlclose(handle)')
ordered(render,'class IdleMesh final:public SpatialBase,public RenderableBase','ns::idle_asset(local)!=asset',
        'model_CreateParticles(local.c_str())','getType()==MT_PARTICLE_GROUP','v->GetHudMode()','v->GetTimeLimit()>0.f','v->Name()',
        'effect_=v;','~IdleMesh()','spatial_unregister();','effect_->Stop(FALSE)',
        'GEnv.Render->add_Visual(context,root,renderable.visual,renderable.xform)',
        'native_rig::matrix(source.rotation,at,parent)','effect_->UpdateParent(parent,zero,FALSE)','effect_->Play()',
        'effect_->OnFrame(dt)','effect_->IsPlaying()','ground_render::place_bounds')
for forbidden in ('CParticlesObject::Create(', 'shedule_register(', 'CGameObject::net_Spawn(', 'SendHit(', 'PlayIdleParticles(', 'Game().'):
    assert forbidden not in render,forbidden
ordered(render,'!view->idle_current','!ns::valid_idle','!ns::same_owner','GetBoundingVolume().contains(at)',
        'local_idle_group(environment,row.asset)','candidate->usable()','e.mesh->update(row)','if(!seen.count(it->first))it=entries_.erase(it)')
codec=(root/'core/include/oxrmp/native_atmosphere.hpp').read_text()
ordered(codec,'idle_limit=8','idle_ttl_ms=1000','valid_idle','rows[i-1].id>=rows[i].id',
        'near_idle(','distance_cm2(at,row.origin_cm)','idle_particles{}','subscribe_idle=8,idle_snapshot=9',
        '!f.sample->idle_particles||f.op==Op::idle_snapshot','idle_size=36','f.op==Op::idle_snapshot',
        'count>idle_limit||r.n<count*idle_size','scope_=f.scope;sequence_=f.sequence','idle_current=(view->op==Op::idle_snapshot||view->op==Op::burst_snapshot)',
        'age_ms<idle_ttl_ms')
net=(root/'net/src/native_atmosphere_impl.inc').read_text()
ordered(net,'native_atmosphere_current(peer,p,now)','source.sky.revision<=stage.revision','ns::near_zones',
        'stage.idle_requested&&stage.latest_requested','room=std::size_t(peer->mtu-64u)-bytes.size()','(room-2)/ns::wire::idle_size',
        'near_idle(*source.idle_particles,actor.identity->body.position,cap)','ns::Op::idle_snapshot',
        'outgoingUnreliableSequenceNumber==UINT16_MAX','send_bytes(peer,bytes,2)',
        'ns::Op::subscribe_idle','same_owner(*a.atmosphere.request,f->scope)&&a.atmosphere.latest_requested',
        'idle&&!native_atmosphere_idle_requested','native_atmosphere_mirror.apply')
viewer=(root/'adapters/openxray16/static_surface_native.inc').read_text()
# The persistent owner checks the exact normal spatial tree each frame.
# A particle cannot be registered outside its only scene update seam.
ordered(viewer,'persistent_.begin_scene_rows()','scene_.update(peer,offer)','idle_particles_.frame(g_pGamePersistent->Environment(),weather)',
        'scene_.registered_rows(peer,offer)','idle_particles_.registered_rows()','rows->insert','rows->insert(rows->end(),bursts->begin(),bursts->end())','scene_rows::normalize(*rows)','persistent_.publish_scene_rows(*rows)',
        'atmosphere_.frame(g_pGamePersistent->Environment(),weather)','renderer_acquired_&&!renderer_.finish_render()',
        'idle_particles_.clear(); // renderer-only particle visuals','renderer_.clear()')
assert viewer.count('idle_particles_.frame(')==1
assert 'sr::Kind::particle' in render and 'owned.pointers()' in render and 'mesh->dcast_GameObject()' in render
rows=(root/'adapters/openxray16/prepared_guest_scene_rows.hpp').read_text()
assert 'max_idle_particles=8' in rows and 'max_rows==127' in rows
world=(root/'adapters/openxray16/prepared_guest_world_native.inc').read_text()
assert 'sd.sphere.R>50.f' in world and 'scene.see(item)' in world and 'lights.complete()&&scene.complete()' in world
print('PINNED_NATIVE_IDLE_PARTICLES_SOURCE_OK actual stock playing group birth/parent, local installed lookup, bounded optional OV6, renderer-only lifetime')
