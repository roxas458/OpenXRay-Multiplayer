"""Static source audit only: original native singleton host selected leg/torso."""
from pathlib import Path
import argparse
r=Path(__file__).resolve().parents[1]
parser=argparse.ArgumentParser();parser.add_argument("--engine",type=Path,default=r/"engines/openxray16")
engine=parser.parse_args().engine
def pinned(n):return (engine/"src/xrGame"/n).read_text(encoding="utf-8-sig")
def read(n):return (r/n).read_text(encoding="utf-8-sig")
def ordered(s,*tokens):
    at=0
    for token in tokens:at=s.index(token,at)+len(token)
gait=read("core/include/oxrmp/party_gait.hpp")
stock=read("adapters/openxray16/stock_host_animation_native.hpp")
scene=read("core/include/oxrmp/remote_native_scene.hpp")
capture=read("adapters/openxray16/campaign_native.hpp")
ep=read("net/src/checkpoint_native_scene_endpoint.inc")
render=read("adapters/openxray16/remote_npc_display.hpp")
ordered(gait,"crouch_low_idle","sprint_left","sprint_right","cr_idle_1","norm_escape_ls_00","norm_escape_rs_00","struct HostAnimation","inline bool valid(const HostAnimation")
ordered(stock,"inline party_gait::HostAnimation observe","g_actor!=&actor","actor.Holder()","actor.cNameVisual()","shot.model","native_creature_cycle::dominant","actor.m_current_legs_blend","actor.m_current_legs","legs_play_callback","stock_party_gait::resolve","actor.inventory()","stock_weapon_animation::actor_item","actor.m_current_torso_blend","actor.m_current_torso","stock_party_gait::resolve_torso")
assert "PlayCycle(" not in stock
original=pinned("ActorAnimation.cpp")
ordered(original,'void legs_play_callback(CBlend* blend)','object->m_current_legs.invalidate()',
        'void CActor::g_SetAnimation(u32 mstate_rl)','mcCrouch','mcClimb','isActorAccelerated(mstate_rl',
        'mcFall','ST->jump_idle','mcFwd','AS->legs_fwd','g_SetSprintAnimation(mstate_rl',
        'M_torso = W->IsZoomed() ? TW->zoom : TW->moving[moving_idx]',
        'ID_Cycle("cr_idle_1")','m_current_torso_blend','m_current_torso = M_torso',
        'm_current_legs_blend = PlayMotionByParts(ka, M_legs, TRUE, legs_play_callback, this)',
        'm_current_legs = M_legs')
assert 'legs_ls = K->ID_Cycle("norm_escape_ls_00")' in original
assert 'legs_rs = K->ID_Cycle("norm_escape_rs_00")' in original
actor=pinned("Actor.h");ordered(actor,'public:', 'CBlend* m_current_legs_blend;', 'CBlend* m_current_torso_blend;', 'MotionID m_current_legs;', 'MotionID m_current_torso;')
ordered(capture,"npc_scene::capture_host","remote_host=shot","stock_host_animation::observe","native::publish_checkpoint_native_scene(complete&&published,models,remote_host,observed_actions,observed_death,settled_corpses,remote_host_animation,remote_host_gadgets,npc_communities)")
ordered(scene,"struct Frame","party_gait::HostAnimation host_animation","party_gait::valid(f.host_animation)","f.host_animation.known()","static_assert(header+32","d[2]==2","const bool animated","animated?2:1","pack(f.host_animation.torso)","d[2]>=2","animated=(flags&1u)!=0","if(animated)","party_gait::unpack","canonical.size()!=n-32","fresh.host=npc_scene::HostImage","f.host_animation")
ordered(ep,"publish_checkpoint_native_scene","host_animation","native_combat::from_world","host_animation.torso","stock.find(0)","frame.host=host","frame.host_animation")
ordered(render,"bool play_party_torso","trusted_empty_host","stock_party_gait::resolve_torso","void place(","trusted_empty_host","void update_host(","shot->animation","actual->held","actual->stock.held_model","actual->addons","host_.mesh->place","animation.gait","animation.direction","torso")
assert "capability=0x4f435056u" in read("core/include/oxrmp/checkpoint_transfer.hpp")
assert '"OXRMP-REMOTE-MEMBER-OCPV-v1"' in read("core/src/remote_member_auth.cpp")
fixture=read("tests/native_guest_motion_input.cpp")
ordered(fixture,"auto animated_host=scene","animated_host.host_animation","animated_host_bytes[2]==4","rs::wire::decode(animated_host_bytes.data()","!rs::valid(wrong_animation)","host_animation_mirror.apply(animated_host","host_animation_mirror.apply(withdrawn_animation")
print("CHECKPOINT_HOST_STOCK_ANIMATION_SOURCE_OK exact original story actor's selected loops and matching same-image visible gear, bounded OY2/4")
