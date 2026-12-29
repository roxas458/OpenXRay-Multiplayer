"""Source audit only: original actual companion leg cycle, no gameplay authority."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
def read(n):return (r/n).read_text(encoding="utf-8-sig")
def ordered(s,*tokens):
    at=0
    for token in tokens:at=s.index(token,at)+len(token)
gait=read("core/include/oxrmp/party_gait.hpp")
stock=read("adapters/openxray16/stock_party_gait_native.hpp")
core=read("core/include/oxrmp/remote_native_party.hpp")
capture=read("adapters/openxray16/native_combat_capture.hpp")
endpoint=read("net/src/checkpoint_native_party_endpoint.inc")
render=read("adapters/openxray16/remote_npc_display.hpp")
ordered(gait,"enum class Gait","unknown","standing_idle","crouch_idle","standing_walk","crouch_walk","standing_run","crouch_run","sprint","standing_air","crouch_air","inline bool matches","inline std::string cycle_name")
for token in ("norm_escape_00","_jump_idle","_idle_0","_run_","_walk_"):
    assert token in gait and token in read("adapters/openxray16/managed_avatar.hpp"),token
ordered(stock,"inline std::optional<LegClip> resolve","norm_idle_0","norm_torso_0_aim_0","head_idle_0","native_creature_cycle::full_parts","LL_GetMotionDef","bone_or_part","def->flags&esmStopAtEnd","inline party_gait::Gait observe","native_creature_cycle::dominant","blend->Callback","blend->motionID","party_gait::matches","resolve(","return found")
assert "PlayCycle(" not in stock
ordered(capture,"native_owner().visit_visuals(","actor.ID()!=pose.id","actual_model(actor.cNameVisual())","stock_party_gait::observe","initial.sample","rp::Source source","rp::valid(source)")
ordered(core,"struct Source","party_gait::Gait gait","party_gait::matches(s.gait","f.stamps.size()!=f.poses->rows.size()","party_gait::matches(s.gait","static_assert(header+32","d[2]==4","const bool gait_wire","gait_wire?4","cue_put(b,s.action,typed)","s.gait","const bool gait_wire=d[2]>=4","stamp.gait","canonical.size()!=n-32","p.stamps.emplace")
assert "source.gait" in endpoint and "visual.pose" in endpoint
ordered(render,"class Mesh","party_gait_","void retire_parts","bool play_party_gait","stock_party_gait::resolve","observed_.active_parts()","void retire_party_gait","retire_parts","void place(","party_gait::Gait gait","gait_changed","if(gait!=party_gait::Gait::unknown)started=play_party_gait","retire_party_gait","party_gait_=gait","void update_companions","stamp->second.gait","gait,row.direction")
# Prior OCP3/OCP4 binaries would silently discard an OG4/OG5 frame. Exact link
# negotiation and the mutual proof/application domain both now refuse
# mixed builds without changing or rotating durable member credentials.
assert "capability=0x4f435058u" in read("core/include/oxrmp/checkpoint_transfer.hpp")
assert '"OXRMP-REMOTE-MEMBER-OCPX-v1"' in read("core/src/remote_member_auth.cpp")
assert "e.data!=ct::capability" in read("net/src/checkpoint_transfer_impl.inc")
assert '"OXRMP.RemoteMember.V1.Host."' in read("core/src/remote_member_auth.cpp")
fixture=read("tests/native_guest_motion_input.cpp")
ordered(fixture,"auto gait_frame=fort","gait_frame.stamps[0].gait","gait_bytes[2]==4","rp::wire::decode(gait_bytes.data()","!rp::valid(wrong_gait)","gait_mirror.apply(gait_frame","withdrawn_gait.stamps[0].gait","gait_mirror.apply(withdrawn_gait")
print("CHECKPOINT_PARTY_STOCK_GAIT_SOURCE_OK exact native authored leg blend, scoped signed optional gait + disjoint installed renderer part")
