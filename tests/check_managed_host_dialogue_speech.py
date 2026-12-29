#!/usr/bin/env python3
"""Source contract: real host UI choices may be observed, never executed by client."""
from pathlib import Path
root=Path(__file__).resolve().parents[1]
def read(p):return (root/p).read_text(encoding="utf-8-sig")
def ordered(s,*tokens):
    i=0
    for t in tokens:i=s.index(t,i)+len(t)
wire=read('core/include/oxrmp/native_guest_dialogue.hpp')
endpoint=read('net/src/native_guest_dialogue_endpoint.inc')
impl=read('net/src/native_guest_dialogue_impl.inc')
host=read('net/src/endpoint.cpp')
ui=read('adapters/openxray16/dialogue_native.inc')
assert 'subscribe_host_speech' in wire
assert 'case Verb::subscribe_host_speech:return !r.ordinal&&!r.token&&!r.row' in wire
assert 'e.speaker==1' in wire and '!e.committed&&e.npc_reply.empty()' in wire
ordered(endpoint,'native_guest_dialogue_subscribed&&','nd::Verb::subscribe_host_speech','native_guest_host_speech_attempts')
ordered(impl,'if(req->verb==nd::Verb::subscribe_host_speech)','stage.subscribed','stage.host_speech=true','return true;','if(req->verb==nd::Verb::subscribe)')
ordered(impl,'void publish_native_host_dialogue_speech','dialogue_contact(contact,now)','stage.host_speech','nd::Event event','queue.emplace_back')
ordered(host,'bool Endpoint::announce_dialogue','dialogue_option(p_->offer,c)','p_->committed(1,c','publish_native_host_dialogue_speech','p_->close_offer()')
ordered(ui,'host_speech_contact','OXRMP_OriginalAskQuestion()','else native::talk_announce','action.clean()?host_speech_contact')
# Stock original choices not in the shared offer also use the observed
# native callback, but only with the exact canonical contact and clean world.
observation=read('net/src/dialogue_observation_endpoint.inc')
ordered(observation,'valid_dialogue_observation(msg.observation)','if(p_->server)','host_contact','publish_native_host_dialogue_speech','++p_->local_report_sequence')
fallback=ui[ui.index('void CUITalkWnd::OXRMP_ObserveOriginal()'):ui.index('void CUITalkWnd::AskQuestion()')]
ordered(fallback,'host_speech_contact','dialogue_feed::after_native','OXRMP_OriginalAskQuestion()','native::talk_observe','action.clean()?host_speech_contact')
assert 'e.speaker==1?dialogue_observed_text_max:dialogue_label_max' in wire
print('MANAGED_HOST_DIALOGUE_SPEECH_SOURCE_OK exact accepted native host choice, optional read-only capability, no guest execution')
# Stock CGameObject::ID() returns u16. The API-shaped harness must use the
# same type, otherwise real C++17 list initialization of Contact narrows int.
fixture=read("tests/shared_task_native_fixture.hpp")
assert "std::uint16_t ID()" in fixture, "fixture ID must match original u16"
