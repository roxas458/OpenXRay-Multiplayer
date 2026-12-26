"""Source-only native V6 psyche -> same current solved body -> read-only HUD."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]
def read(n):return (root/n).read_text()
def ordered(s,*tokens):
    start=0
    for token in tokens:
        at=s.find(token,start);assert at>=0,token
        start=at+len(token)
core=read('core/include/oxrmp/native_solved_body.hpp')
ordered(core,'std::optional<std::uint32_t> psy_health_bits','a.psy_health_bits==b.psy_health_bits','managed_metabolism::valid_psy(*s.psy_health_bits)',
    'subscribe_psy=5','bool psyche_protocol','case Op::subscribe_psy','f.psyche_protocol?f.sample->path_distance.has_value():!f.sample->psy_health_bits',
    'psy_bytes=5','psyche_size=size+path_bytes+psy_bytes','f.psyche_protocol){b.push_back(s.psy_health_bits?1u:0u)',
    'n!=size&&n!=size+path_bytes&&n!=psyche_size','if(r.n==psy_bytes)','known>1||(!known&&word)||(known&&!managed_metabolism::valid_psy(word))',
    'if(known)s.psy_health_bits=word','out.psyche_protocol=true','last_->psyche_protocol&&!f.psyche_protocol')
registry=read('adapters/openxray16/native_guest_managed_frame.inc')
source=registry[registry.index('solved_body_observation(const Handle&'):registry.index('void publish_solved_body_observation')]
ordered(source,'managed_body_current','body_native_exact(step)','step!=s.step','active_sample_->step!=step','Sample sample',
    'endpoint_.native_guest_role_current(lease)','r->managed->psy_known&&ack','ack->solved.role==exact.managed->role','ack->solved.step<=step',
    'profile_psy(*r)','sample.psy_health_bits=**actual','native_solved_body::valid(sample,step)')
assert 'capture_psy' in registry[registry.index('profile_psy(Row&'):registry.index('bool bind_profile_wounds')]
endpoint=read('net/src/native_solved_body_endpoint.inc')
ordered(endpoint,'!p_->native_solved_body_requested','native_solved_psy_attempts<4','probe_control_room(p_->remote)','ns::Op::subscribe_psy',
    '++p_->native_solved_psy_attempts','proof.read()','if(!s.path_requested)frame.sample->path_distance.reset()',
    'frame.psyche_protocol=s.psy_requested&&frame.sample->path_distance.has_value()','if(!frame.psyche_protocol)frame.sample->psy_health_bits.reset()',
    'send_bytes(x.first,ns::wire::encode(frame))')
service=read('net/src/native_solved_body_impl.inc')
ordered(service,'f.sample.reset();f.psyche_protocol=false','f->op!=ns::Op::subscribe_psy','f->op==ns::Op::subscribe_psy',
    'nr::follows(*s.request,f->scope)','nr::follows(f->scope,*current)','s.path_requested=true',
    'if(f->op==ns::Op::subscribe_psy)s.psy_requested=true','f->psyche_protocol&&!native_solved_psy_attempts',
    'native_guest_view_ttl','native_solved_body_mirror.apply(*current,*f)')
assert 'native_solved_psy_attempts=0' in read('net/src/native_guest_actor_state.inc')
frontend=read('adapters/openxray16/persistent_guest_owner.inc')
ordered(frontend,'verified_health(Clock::time_point now)','motion_receipt()','native_solved_body::valid(*last_solved_)',
    'now-solved_at_>=std::chrono::milliseconds(750)','verified_psy(Clock::time_point now)','!verified_health(now)','!last_solved_->psyche_protocol',
    '!last_solved_->sample->psy_health_bits','return last_solved_->sample->psy_health_bits')
viewer=read('adapters/openxray16/static_surface_native.inc')
frame=viewer[viewer.index('void OnFrame()override'):viewer.index('void OnRender()override')]
ordered(frame,'managed_psy_.reset()','persistent_.managed_frame(','managed_psy_=persistent_.verified_psy(now)')
render=viewer[viewer.index('void OnRender()override'):]
ordered(render,'render_frame_!=Device.dwFrame','if(managed_psy_','managed_wound::value(*managed_psy_)','PSY %u.%u%%','font->SetColor(old)')
assert 'verified_psy(now)' not in render and 'SetPsyHealth' not in render
unit=read('tests/native_solved_body.cpp');net=read('tests/native_solved_body_enet.cpp')
assert all(x in unit for x in ('psyche.size()==ns::wire::psyche_size','zero->sample->psy_health_bits==0u','!conditions.apply(own,downgrade)','!missing->sample->psy_health_bits'))
assert all(x in net for x in ('actual negotiated psyche','actual zero psyche','exact unknown psyche withdrawal'))
print('MANAGED_PSY_DISPLAY_SOURCE_OK optional negotiated OV8 current exact V6 psyche, legacy framing preserved, unknown clears and stale owner rejected; no client effect or local condition mutation')
