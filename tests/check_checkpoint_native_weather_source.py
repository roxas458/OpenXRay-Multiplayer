"""Source audit only: actual host environment, distinct authenticated current-role weather stream."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
def read(n):return (r/n).read_text(encoding='utf-8-sig')
def ordered(s,*tokens):
    i=0
    for token in tokens:i=s.index(token,i)+len(token)
core=read('core/include/oxrmp/remote_live_weather.hpp')
transport=read('net/src/checkpoint_native_weather_impl.inc')
wire=read('net/src/checkpoint_transfer_impl.inc')
ep=read('net/src/checkpoint_native_weather_endpoint.inc')
endpoint=read('net/src/endpoint.cpp')
provider=read('adapters/openxray16/environment_native.hpp')
viewer=read('adapters/openxray16/remote_checkpoint_scene_owner.inc')
ordered(core,'subscribe=1,snapshot=2','f.checkpoint==f.role.scope.token','f.role.op!=nr::Op::grant',
    'if(f.op==Op::subscribe)return !f.sky&&!f.source_age','valid_environment(*f.sky)','f.source_age<=max_source_age',
    "d[1]=='Z'","Bytes b{'O','Z'",'encode_environment','nr::wire::decode','decode_environment','canonical.size()!=n-32',
    'class Mirror','f.sky->level!=level','f.serial<=latest_->serial','f.sky->revision<=latest_->sky->revision',
    'rs::follows_grant(latest_->role,f.role)','now-received_','latest_->source_age','dt>=ttl.count()',
    's.remaining_ms>sky?s.remaining_ms-sky:0')
ordered(transport,'checkpoint_weather_send','rs::wire::payload','checkpoint_disposable_budget::display_flags(peer,rs::channel(frame.op),payload.size()+32,16)','grant.sign','Direction::host_to_guest',
    'enet_packet_create(bytes.data(),bytes.size(),*flags)','publish_checkpoint_native_weather','checkpoint_attached_current()',
    'checkpoint_source_current()','sky_at!=sampled','actual.level!=level()','checkpoint_scene_host_open(row,now)',
    'state.weather_revision','state.lane->acknowledged->frame','checkpoint_host_grant(row)','checkpoint_weather_send',
    'service_checkpoint_native_weather','rs::wire::decode','frame->op!=rs::Op::subscribe',
    'grant->verify(ra::Direction::guest_to_host','checkpoint_scene_host_open(row,now)',
    'remote_live_scene::same_grant(lane.acknowledged->frame,frame->role)','state.weather_request_serial',
    'event.peer!=remote','frame->op!=rs::Op::snapshot','grant->verify(ra::Direction::host_to_guest',
    'checkpoint_scene_guest_open(now)','local.weather_mirror.sequence()',
    'remote_live_scene::follows_grant(*local.weather_subscription','remote_live_scene::follows_grant(frame->role,local.acknowledged->grant)',
    'local.weather_mirror.apply')
ordered(wire,'#include "checkpoint_native_weather_impl.inc"','service_checkpoint_transfer(',
    'e.peer->host!=checkpoint_socket()','remote_live_weather::wire::prefix','service_checkpoint_native_weather','if(e.channelID!=0)')
ordered(ep,'request_checkpoint_native_weather','checkpoint_native_guest_receipt','checkpoint_scene_guest_open(now)',
    'owner.same(owner)','weather_mirror.fresh(now)','local.acknowledged->grant','checkpoint_weather_send',
    'checkpoint_native_weather_view','checkpoint_native_guest_receipt','checkpoint_scene_guest_open(now)','owner.same(owner)','weather_mirror.fresh(now)')
ordered(provider,'auto& e=g_pGamePersistent->Environment()','EnvironmentState s','e.CurrentCycleName','s.clock_ms=Level().GetGameDayTimeMS()',
    'environment_assets::key(e.Current[0])','if(e.bWFX)','s.effect=e.CurrentWeatherName.c_str()','s.remaining_ms=',
    'if(party)s.shelter=read_shelter()','environment_phase_edge','native::observe_environment(s,extras)')
ordered(endpoint,'bool Endpoint::observe_environment','!p_->server','v.level!=p_->level()','valid_environment(v)',
    'v.revision<=p_->sky->revision','p_->sky=v;p_->sky_at=now','p_->publish_checkpoint_native_weather(v,now,extra)')
ordered(viewer,'persistent_.remote_acknowledged(exact->grant,exact->body)',
    'request_checkpoint_native_weather(*own)','checkpoint_native_weather_view(*own)',
    'sky->state.level==campaign_level_id(live_offer_->target.adapter)','environment_visual_current(sky->state,sky->timing)',
    'environment_render::Frame frame','if(frame.active())','weather.OnFrame();projected=true',
    'if(!projected){environment_render::release_shadows(remote_weather_);weather.OnFrame();}','render_frame_=Device.dwFrame',
    'renderer_.finish_render()','environment_render::release(remote_weather_)')
for forbidden in ('checkpoint_guest_frame(', 'checkpoint_host_frame(', 'ChangeGameTime(', 'SetWeather(', 'SetGameTime(', 'script_engine', 'Lua', 'TransferInfo('):
    assert forbidden not in transport and forbidden not in ep, forbidden
assert '#include "checkpoint_native_weather_endpoint.inc"' in endpoint
phase=read('adapters/openxray16/cop_surge_presentation.hpp')
source=read('adapters/openxray16/managed_shelter_native.hpp')
ordered(core,'struct Stage','struct Outcome','struct HostOutcome','struct HostExtras','row->member==id.member','row->birth==id.birth',
    'row->client==id.native_client','row->actor==id.id','row->observation.step>role.solved.step','bool stage_protocol',
    '!f.stage_protocol&&(f.stage||f.outcome||f.av_protocol)','f.sky->effect=="fx_surge_day_3"','f.outcome->step<=f.role.solved.step',
    'f.stage_protocol?2:1','f.stage->phase','f.outcome->step','f.stage_protocol=d[2]>=2;f.av_protocol=d[2]==3','flags>3','if(flags&1)','if(flags&2)',
    'dt+stage->age>=stage_ttl_ms','dt+outcome->age>=stage_ttl_ms')
ordered(phase,'observe_phase','begin_outcome','same_history(world)&&serial<=b.result_serial','b.result_pending=true',
    'observe_outcomes','b.result_serial!=serial||!b.result_pending','b.result_pending=false','current(',
    'b.phase_world==world','b.result_world==world')
ordered(source,'void cop_phase_observed','phase_native_line','exact_original_surge_callsite(call,call)','original_surge_host_ready()',
    'phase<0.||phase>=190.','cp::observe_phase(world,{});','cp::observe_phase(world,remote_live_weather::Stage',
    'native_guest_host_runtime::apply_cop_party','result==se::Result::sheltered||result==se::Result::applied',
    't.pose.member,t.pose.birth,t.pose.native_client,t.pose.id','t.sheltered?rw::OutcomeKind::covered',
    'cop_surge_presentation::observe_outcomes(world,pulse.serial,actual)','cop_surge_presentation::begin_outcome(initial')
ordered(transport,'frame.stage_protocol=state.weather_stage_protocol','extra.stage&&rw::valid','rw::personal(extra,proof)',
    'state.weather_stage_protocol!=frame->stage_protocol','state.weather_stage_protocol=frame->stage_protocol')
assert 'frame.stage_protocol=true' in ep
ordered(viewer,'persistent_.remote_acknowledged(exact->grant,exact->body)', 'surge_status_.clear()',
    'exact->body.sample->body.health','persistent_.verified_psy(now)','sky->stage','sky->outcome', 'environment_render::Frame frame')
for forbidden in ('ChangeHealth(', 'SetHealth(', 'ChangeGameTime(', 'add_cam_effector(', 'add_pp_effector('):
    assert forbidden not in phase
ordered(core,'enum class RumbleGain','s.rumble<=RumbleGain::phase','rumble_gain(const Stage& s)',
    's.rumble==RumbleGain::initial?.25f:static_cast<float>(double(s.phase)/180.)','bool av_protocol{}',
    '!f.av_protocol&&f.stage&&f.stage->rumble!=RumbleGain::unknown','d[2]==3','f.av_protocol?3:',
    'if(f.av_protocol)c::put(b,std::uint8_t(f.stage->rumble),1)','f.av_protocol=d[2]==3',
    'f.av_protocol?6u:5u','if(f.av_protocol)f.stage->rumble=RumbleGain(r.get(1))')
assert 'frame.av_protocol=true' in ep and 'frame.stage->rumble=rw::RumbleGain::unknown' in transport
assert 'prior_rumble?G::phase:G::initial' in source
print('CHECKPOINT_NATIVE_SURGE_PHASE_SOURCE_OK exact original script stage flags and only fully settled personal receipt, legacy weather preserved, no condition or time mutation')
print('CHECKPOINT_NATIVE_WEATHER_SOURCE_OK actual host sky/clock/surge WFX, distinct signed present-role disposable stream, source age/replay gates, native private renderer only')

# Local descriptor absence must not churn the per-frame 8192-entry lookup on
# every host clock pulse. Keep negative information, never engine resources,
# across fallback; a new map/effect/material or timeout must retry.
env=read('core/include/oxrmp/environment.hpp')
render=read('adapters/openxray16/environment_render.hpp')
retry=env.split('struct EnvironmentCatalogMiss {',1)[1].split('};\n//',1)[0]
assert 's.revision' not in retry and 's.sky_ms' not in retry
ordered(retry, 'now>=since', 'now-since<retry_ms', 'level==s.level',
    'frame_key==s.frame_key','cycle==s.cycle','effect==s.effect')
ordered(render,'void release_shadows(Resources& r)','r.shadow={};r.hints={};',
    'void release(Resources& r)','release_shadows(r);r.miss.reset();',
    'r.miss&&r.miss->matches(s,now)','r.miss=EnvironmentCatalogMiss::record(s,now)',
    'find_frame(e,s.frame_key[i]','r.miss.reset();','scope_.enter')
assert 'r.miss' not in render.split('void release_shadows(Resources& r)',1)[1].split('void release(Resources& r)',1)[0]
print('WEATHER_CATALOG_MISS_SOURCE_OK fallback retains value-only retry across clock snapshots; native resource teardown resets it')
