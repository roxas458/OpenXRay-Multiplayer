"""Read-only pinned finite anomaly Play events, optional OV6 and exact renderer lifetime."""
import sys
from pathlib import Path
r=Path(__file__).resolve().parents[1]
pin=Path(sys.argv[1]) if len(sys.argv)>1 else r/'engines/openxray16'
sys.path.insert(0,str(r/'tools'))
from patch_environment import idle_particle_edits
from patch_managed_zone import edits as zones_edits
from patch_spectator_render import renderer_edits,idle_library_edits
def ordered(s,*tokens):
    i=0
    for t in tokens:i=s.index(t,i)+len(t)
stock=pin/'src/xrGame'
out=idle_particle_edits(pin,zones_edits(pin,{}))
zone=out[stock/'CustomZone.cpp'].decode('utf-8-sig')
header=out[stock/'CustomZone.h'].decode('utf-8-sig')
ordered(header,'struct OXRMP_BurstRecord {shared_str asset;Fmatrix parent;u64 birth{},at_ms{};u32 duration{};}',
        'm_oxrmp_bursts[4]','OXRMP_CaptureBurst(CParticlesObject& particle')
assert 'CParticlesObject*' not in header[header.index('struct OXRMP_BurstRecord'):header.index('void OXRMP_CaptureBurst')]
ordered(zone,'bool CCustomZone::net_Spawn','for(auto& row:m_oxrmp_bursts)row={};','void CCustomZone::net_Destroy','for(auto& row:m_oxrmp_bursts)row={};',
        'std::chrono::steady_clock::now()','void CCustomZone::OXRMP_CaptureBurst','!Local()||!is_spawned()||!getReady()||getDestroy()||H_Parent()||!IsEnabled()',
        'particle.OXRMP_ObservedBurst','row.asset!=configured','m_oxrmp_bursts[m_oxrmp_burst_cursor]=row',
        'bool CCustomZone::OXRMP_ObservedBurst','Device.Paused()','now-row.at_ms>=row.duration','age=u32(now-row.at_ms)')
for function,kind in [('PlayBlowoutParticles','Blowout'),('PlayAccumParticles','Accum'),('PlayAwakingParticles','Awaking')]:
    section=zone[zone.index(f'void CCustomZone::{function}()'):]
    ordered(section,f'CParticlesObject::Create(m_s{kind}Particles.c_str(), TRUE)','pParticles->UpdateParent(XFORM(), zero_vel)',
            'pParticles->Play(false);',f'OXRMP_CaptureBurst(*pParticles,m_s{kind}Particles)')
assert zone.count('OXRMP_CaptureBurst(*pParticles,')==3
particle=out[stock/'ParticlesObject.cpp'].decode('utf-8-sig')
ordered(particle,'bool CParticlesObject::OXRMP_ObservedBurst','!m_bAutoRemove||m_bLooped','m_iLifeTime<=0||m_iLifeTime>5000',
        '!m_oxrmp_parent_exact||!m_oxrmp_play_birth','getType()!=MT_PARTICLE_GROUP','!IsPlaying()','visual->GetHudMode()',
        'asset=Name()','parent=m_oxrmp_parent;birth=m_oxrmp_play_birth;duration=u32(m_iLifeTime)')
host=(r/'adapters/openxray16/native_zone_observation.hpp').read_text()
ordered(host,'sim.objects().object(cse->ID,true)!=cse','graph->valid_vertex_id(cse->m_tGraphID)',
        'if(bursts&&obj->Local()&&obj->is_spawned()&&cse->m_tClassID==obj->GetClassId())',
        'zone->OXRMP_ObservedBurst','native_rig::orientation(parent)','ns::idle_asset','contains(parent.c)',
        'duration),std::uint16_t(age)','bursts->push_back(burst)','std::sort(bursts->begin(),bursts->end()')
codec=(r/'core/include/oxrmp/native_atmosphere.hpp').read_text()
ordered(codec,'burst_limit=4,burst_slots_per_zone=4,burst_source_limit=source_limit*burst_slots_per_zone','burst_ttl_ms=1000,burst_start_ms=500',
        'b.duration_ms<=5000&&b.age_ms<b.duration_ms','burst_current(','elapsed+row.age_ms<row.duration_ms',
        'near_bursts(','burst_current(row,elapsed)','class BurstEdges final','rows.back().particle.id','id<=seen_',
        'subscribe_burst=10,burst_snapshot=11','op==Op::subscribe_burst?5u','op==Op::burst_snapshot?5u',
        'f.sample->bursts','burst_current(row,f.source_age_ms)','burst_size=40','count>burst_limit||r.n!=count*burst_size',
        'result.source_elapsed_ms=age_ms')
# A busy part of the level cannot evict other players' in-range visual events
# before filtering by each actor's actual body. The expensive sorted working
# buffer remains bounded by the *wire* budget, not the size of the map.
assert 'bursts->erase(' not in host
ordered(codec,'near_bursts(','valid_bursts(source,burst_source_limit)','std::array<Rank,burst_limit>',
        'distance_cm2(at,row.particle.origin_cm)','std::lower_bound','std::move_backward','const auto* row=','return out;')
# Stock temporary, explicitly non-ALife objects are not part of this census.
# Confirm the stock creation boundary and that a missing/mismatched CSE or
# registered object is still a failure, never mistaken for a temporary one.
sv=(stock/'game_sv_single.cpp').read_text(encoding='utf-8-sig')
ordered(sv,'void game_sv_Single::OnCreate','get_entity_from_eid(id_who)','if (!e_who->m_bALifeControl)','return;',
        'alife_object->m_bOnline = true','alife().create(alife_object)')
ordered((pin/'src/xrServerEntities/xrServer_Object_Base.cpp').read_text(encoding='utf-8-sig'),
        'm_tClassID = TEXT2CLSID(pSettings->r_string(caSection, "class"))')
ordered((stock/'Level_network_spawn.cpp').read_text(encoding='utf-8-sig'),'CLevel::g_sv_Spawn','Objects.Create(E->s_name.c_str())','O->net_Spawn(E)')
ordered((pin/'src/xrEngine/IGame_ObjectPool.cpp').read_text(encoding='utf-8-sig'),'IGame_ObjectPool::create','pSettings->r_clsid(name, "class")','NEW_INSTANCE(CLS)')
ordered((stock/'xrGame.cpp').read_text(encoding='utf-8-sig'),'object->GetClassId() = clsid')
ordered(host,'!sim.initialized()','if(!cse||','cse->ID!=obj->ID()','cse->m_tClassID!=obj->GetClassId()',
        'if(!cse->m_bALifeControl)','sim.objects().object(cse->ID,true)||','cse->m_story_id!=INVALID_STORY_ID',
        'continue;','sim.objects().object(cse->ID,true)!=cse','graph->valid_vertex_id','result.push_back(row)')
render_out=idle_library_edits(pin,renderer_edits(pin))
renderer=render_out[pin/'src/Layers/xrRender_R2/r2.cpp'].decode('utf-8-sig')
lib=render_out[pin/'src/Layers/xrRender/PSLibrary.cpp'].decode('utf-8-sig')
ordered(renderer,'oxrmp_burst_particle_group_v1','expected != &RImplementation || expected != GEnv.Render',
        '!oxrmp_spectator_sync || !oxrmp_spectator_camera_allowed || ::g_bRendering','!duration || duration > 5000',
        'OXRMP_ResolveIdleGroup(fingerprint, output, capacity, duration)')
ordered(lib,'if (!duration) {if (chosen->m_fTimeLimit > 0.f) return false;}','chosen->m_fTimeLimit*1000.f','std::uint32_t(ms)!=duration',
        'exact_effect(effect->m_EffectName, false)','exact_effect(effect->m_OnPlayChildName, false)',
        'exact_effect(effect->m_OnBirthChildName, true)','exact_effect(effect->m_OnDeadChildName, true)')
view=(r/'adapters/openxray16/native_idle_particles_display.hpp').read_text()
ordered(view,'local_burst_group(CEnvironment& environment','query(GEnv.Render,asset,duration,name,sizeof(name))',
        'oxrmp_burst_particle_group_v1','GetModuleHandleW','GetProcAddress','RTLD_NOLOAD|RTLD_NOW',
        'class BurstMesh final:public SpatialBase,public RenderableBase','model_CreateParticles(local.c_str())',
        'getType()==MT_PARTICLE_GROUP','v->GetTimeLimit()*1000.f','u32(milliseconds)!=duration','~BurstMesh()',
        'effect_->Stop(FALSE)','if(!effect_||started_','age>ns::burst_start_ms','effect_->UpdateParent(parent,zero,FALSE)',
        'effect_->Play();started_=true','auto elapsed=u32(age)+33u','while(elapsed&&effect_->IsPlaying())','effect_->OnFrame(dt)',
        'class BurstParticles final','ns::BurstPending pending_','void discard_visuals(){entries_.clear();pending_.clear();}','edges_={}',
        'view->image->op!=ns::Op::burst_snapshot','discard_visuals();return;','edges_.seed(rows)','edges_.take(id)',
        'e.deadline=(std::min)(e.deadline,expires)','candidates.push_back(row);if(fresh)fresh_ids.insert(id)',
        'if(!seen.count(it->first))it=entries_.erase(it)','pending_.frame(candidates,fresh_ids,view->source_elapsed_ms,millis(now))',
        'attempted<2&&entries_.size()<ns::burst_limit','pending_.take(millis(Clock::now()))','local_burst_group(environment,p.asset,row.duration_ms)',
        'local.empty()||!admission->live_age','make_unique<BurstMesh>','admission->live_age(millis(started))','mesh->start(row,*age)')
ordered(codec,'class BurstPending final','live_age(std::uint64_t now)','now<at||now-at>burst_start_ms-age',
        'age+(now-at)','elapsed<source.duration_ms','valid_bursts(current,burst_limit)','burst_current(row,elapsed)',
        '!(old.source.particle==row.particle)||old.source.duration_ms!=row.duration_ms','old.live_age(now)',
        'age=(std::max)(age,*actual)','else if(!fresh.count(id))continue','pending_.swap(next)',
        'pending_.erase(it)','if(value.live_age(now))return value')
fixture=(r/'tests/native_atmosphere.cpp').read_text()
for token in ('pending.size()==4','pending.size()==2','delayed_third->live_age(1050)==170',
              'no retry after failed resource lookup / Play','fourth was absent; not replayable','effective age 501','pending.clear()'):
    assert token in fixture,token
net=(r/'net/src/native_atmosphere_impl.inc').read_text()
ordered(net,'stage.burst_requested&&room>=2','ns::near_bursts(*source.bursts,actor.identity->body.position','ns::wire::burst_size',
        'ns::Op::burst_snapshot','outgoingUnreliableSequenceNumber==UINT16_MAX','send_bytes(peer,bytes,2)',
        'ns::Op::subscribe_burst','a.atmosphere.idle_requested)a.atmosphere.burst_requested=true',
        'burst&&!native_atmosphere_burst_requested','native_atmosphere_mirror.apply')
viewer=(r/'adapters/openxray16/static_surface_native.inc').read_text()
ordered(viewer,'persistent_.begin_scene_rows()','burst_particles_.frame','burst_particles_.registered_rows()',
        'rows->insert(rows->end(),bursts->begin(),bursts->end())','persistent_.publish_scene_rows(*rows)',
        'renderer_acquired_&&!renderer_.finish_render()','burst_particles_.clear();idle_particles_.clear()','persistent_.clear();','renderer_.clear()')
print('PINNED_NATIVE_ANOMALY_BURST_SOURCE_OK actual finite stock Play births, measured age/duration and safe local dependencies, no replay or guest scheduler')
