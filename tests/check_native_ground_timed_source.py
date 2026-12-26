"""Read-only OV5 optional actual source age, resubscribe and incomplete lifetime."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
def read(n):return (r/n).read_text()
def ordered(s,*tokens):
    start=0
    for token in tokens:
        at=s.find(token,start);assert at>=0,token
        start=at+len(token)
c=read('core/include/oxrmp/native_ground_scene.hpp')
ordered(c,'source_ttl_ms=1400,ttl_ms=1500','subscribe=1,snapshot=2,withdraw=3,subscribe_timed=4,timed_snapshot=5,timed_incomplete=6',
        'source_age_ms{}','subscription(f.op)','!f.sequence&&f.rows.empty()&&!f.source_age_ms',
        'f.op==Op::withdraw||f.op==Op::timed_incomplete','f.op==Op::snapshot&&!f.source_age_ms','f.op==Op::timed_snapshot&&f.source_age_ms<source_ttl_ms',
        'withdrew_visual(', 'i->visual->model!=row.visual->model','int(ttl_ms)-int(sent_age)-250',
        'header=87,timed_header=header+2,row_fixed=25,row_visual=16', 'c::put(b,f.rows.size(),1);if(timed(f.op))c::put(b,f.source_age_ms,2)',
        'if(timed(f.op)){if(n<timed_header)return {};f.source_age_ms=', 'View view_;Rows last_complete_', 'now<received_',
        '(timed_&&f.op==Op::snapshot)',
        'last_complete_.begin(),last_complete_.end()','(!known&&r.token<=highest_)','received_=now;timed_=timed_||timed(f.op)',
        'if(f.op==Op::withdraw){view_.reset();last_complete_.clear();retired_=true;}',
        'else if(f.op==Op::timed_incomplete)view_.reset();','else {last_complete_=f.rows;view_=',
        'now-received_+std::chrono::milliseconds(view_->source_age_ms)<std::chrono::milliseconds(ttl_ms)')
h=read('net/src/native_ground_scene_impl.inc')
ordered(h,'native_guest_visual_current(peer,p,now)','source=ground_owners.find(self)','source->second.canonical.generation==ground_generation',
        'now>=native_ground_sampled&&now>=source->second.sampled','ns::matches_actual(*native_ground_rows,source->second.canonical.drops)',
        '(std::min)(native_ground_sampled,source->second.sampled)','now-source_at<std::chrono::milliseconds(ns::source_ttl_ms)',
        'if(!stage.timed||stage.sent_incomplete)return true','ns::Op::timed_incomplete','probe_scene_room(peer,bytes.size())','send_bytes(peer,bytes)',
        'stage.sent_incomplete=true','if(!stage.timed)','std::chrono::milliseconds(600)','source_at<=stage.sent_source_at','ns::heartbeat(stage.sent_source_age)',
        'ns::withdrew_visual(*stage.last,rows)','std::chrono::duration_cast<std::chrono::milliseconds>(now-source_at)',
        'stage.timed?ns::Op::timed_snapshot:ns::Op::snapshot','probe_scene_room(peer,bytes.size())','send_bytes(peer,bytes)','stage.sent_source_at=source_at',
        'ns::subscription(f->op)','native_npc_identity::matches(own,f->scope)','native_npc_identity::same_owner(*stage.request,f->scope)',
        'stage.timed=stage.timed||f->op==ns::Op::subscribe_timed','native_guest_visual_current(now)', 'native_ground_mirror.apply(own,*f,now)')
e=read('net/src/native_guest_actor_endpoint.inc')
ordered(e,'bool Endpoint::request_native_visual_scene','native_guest_actor_view(verified,local,grant)','native_npc_identity::same_owner(*p_->native_visual_scene_request,scope)',
        'std::chrono::milliseconds(700)', 'native_ground_mirror.subscription_candidate(p_->native_visual_scene_attempts,p_->native_visual_scene_upgrade_attempts)',
        'probe_control_room(p_->remote)', 'if(!p_->native_visual_scene_request)p_->native_visual_scene_request=scope',
        'if(p_->native_ground_mirror.sequence())++p_->native_visual_scene_upgrade_attempts','else ++p_->native_visual_scene_attempts',
        'native_ground_scene_view','native_ground_mirror.fresh(now)','native_guest_visual_current(now)','native_npc_identity::matches(actor,f->scope)')
state=read('net/src/native_guest_actor_state.inc');assert 'native_visual_scene_requested_at={};native_visual_scene_attempts=0;native_visual_scene_upgrade_attempts=0' in state
assert 'socket_->request_native_visual_scene(offer_,local,grant);' in read('adapters/openxray16/static_surface_ticket.hpp')
assert 'if(!visual_scene_sent_)' not in read('adapters/openxray16/static_surface_ticket.hpp')
fixture=read('tests/native_ground_scene.cpp')
for phrase in ('timed_bytes.size()==bytes.size()+2','!timed_mirror.fresh(receipt+milliseconds(500))','!timed_mirror.fresh(receipt+milliseconds(301))',
               'timed_mirror.fresh(receipt+milliseconds(501))->rows.empty()', 'real complete omission retired both tokens',
               '!ng::withdrew_visual(frame.rows,moved_rows)','ng::withdrew_visual(frame.rows,moved_rows)'):
    assert phrase in fixture,phrase
party=read('tests/native_ground_scene_enet.cpp')
for phrase in ('actual timed host ground and v3 visual','missing native source explicitly hides','actual same token reappears after source recovers',
               'actual complete empty differs from incomplete','late exact ground custody census'):
    assert phrase in party,phrase
print('NATIVE_GROUND_TIMED_SOURCE_OK explicit same-owner subscription retry, oldest source age and bounded reliable bytes, incomplete preserves actual token history, old OV5 unchanged')

ordered(c,'subscription_candidate(unsigned initial,unsigned upgrade)','if(retired_||timed_)return {}','if(sequence_)return upgrade<3?std::optional<Op>(Op::subscribe_timed):std::nullopt','if(initial>=5)return {}','initial<3?Op::subscribe_timed:Op::subscribe')
assert 'negotiation.subscription_candidate(5,2)==ng::Op::subscribe_timed' in fixture
assert '!negotiation.subscription_candidate(5,1)' in fixture and '!retired.subscription_candidate(5,0)' in fixture
