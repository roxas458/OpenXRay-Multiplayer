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
ordered(render,'environment.m_pRender->particles_systems_library()','particles_group_begin()','particles_group_end()',
        'particles_group_id(**it)','ns::idle_asset(name)==asset','if(!found.empty())return {};','if(it==end)return found','particles_group_next(it)')
lib=(pin/'src/Layers/xrRender/PSLibrary.cpp').read_text()
assert '&m_PGDs.back()' in lib and 'VERIFY(iterator < particles_group_end())' in lib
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
        'count>idle_limit||r.n!=count*idle_size','scope_=f.scope;sequence_=f.sequence','idle_current=view->op==Op::idle_snapshot',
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
        'scene_.registered_rows(peer,offer)','idle_particles_.registered_rows()','rows->insert','scene_rows::normalize(*rows)','persistent_.publish_scene_rows(*rows)',
        'atmosphere_.frame(g_pGamePersistent->Environment(),weather)','renderer_acquired_&&!renderer_.finish_render()',
        'idle_particles_.clear(); // renderer-only particle visuals','renderer_.clear()')
assert viewer.count('idle_particles_.frame(')==1
assert 'sr::Kind::particle' in render and 'owned.pointers()' in render and 'mesh->dcast_GameObject()' in render
rows=(root/'adapters/openxray16/prepared_guest_scene_rows.hpp').read_text()
assert 'max_idle_particles=8' in rows and 'max_rows==123' in rows
world=(root/'adapters/openxray16/prepared_guest_world_native.inc').read_text()
assert 'sd.sphere.R>50.f' in world and 'scene.see(item)' in world and 'lights.complete()&&scene.complete()' in world
print('PINNED_NATIVE_IDLE_PARTICLES_SOURCE_OK actual stock playing group birth/parent, local installed lookup, bounded optional OV6, renderer-only lifetime')
