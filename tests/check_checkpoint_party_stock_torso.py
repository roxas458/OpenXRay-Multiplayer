"""Static source audit only: original actual companion torso hold."""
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
ordered(gait,"enum class Hold","unknown","empty","idle","walk","run","sprint","struct Torso","inline bool valid(Torso","inline std::uint8_t pack","inline std::optional<Torso> unpack","inline std::string torso_name")
ordered(stock,"struct TorsoClip","resolve_torso(","norm_idle_0","norm_torso_0_aim_0","head_idle_0","native_creature_cycle::full_parts","LL_GetMotionDef","bone_or_part","def->flags&esmStopAtEnd","observe_torso(","native_creature_cycle::dominant","blend->Callback","blend->motionID","stock_weapon_animation::hold_name","resolve_torso(","return found")
assert "PlayCycle(" not in stock
ordered(capture,"native_owner().visit_visuals(","stock_party_gait::observe(","managed_weapon_visual::sample(actor,pose)","actual->held->held==gear->held","actual->held->model==gear->stock.held_model","stock_party_gait::observe_torso","rp::Source source","rp::valid(source)")
ordered(core,"struct Source","party_gait::Torso torso","party_gait::valid(s.torso)","s.torso.hold!=party_gait::Hold::unknown","s.gear->stock.kind","party_gait::valid(s.torso)","f.stamps[n].torso","nc::Kind::idle","static_assert(header+32","d[2]==5","const bool torso_wire","torso_wire?5","party_gait::pack(s.torso)","const bool torso_wire=d[2]>=5","party_gait::unpack","canonical.size()!=n-32","stamp.torso.hold!=party_gait::Hold::unknown","!nc::match(p.gear","stamp.torso={}")
assert "source.torso" in endpoint
ordered(render,"class Mesh","party_torso_","bool play_party_torso","stock_party_gait::resolve_torso","observed_.active_parts()","void retire_party_torso","void place(","party_gait::Torso torso","torso_changed","play_party_torso","retire_party_torso","party_torso_=torso","void update_companions","stamp->second.torso")
assert "capability=0x4f435056u" in read("core/include/oxrmp/checkpoint_transfer.hpp")
assert '"OXRMP-REMOTE-MEMBER-OCPV-v1"' in read("core/src/remote_member_auth.cpp")
fixture=read("tests/native_guest_motion_input.cpp")
ordered(fixture,"auto torso_frame=gait_frame","torso_frame.stamps[0].torso","torso_bytes[2]==5","rp::wire::decode(torso_bytes.data()","!rp::valid(wrong_torso)","torso_mirror.apply(torso_frame","withdrawn_torso.stamps[0].torso","torso_mirror.apply(withdrawn_torso")
print("CHECKPOINT_PARTY_STOCK_TORSO_SOURCE_OK actual exact custody/rig hold witness, disjoint local paid action; bounded OG5")
# xrGame's native protected CActor fixture does not transitively import the
# original ESMFlags enum. Match the actual pinned declaration and require
# the direct header before any paid reload flag access (Windows C2065).
avatar=read('adapters/openxray16/managed_avatar_native.hpp')
assert '#include "xrCore/Animation/Motion.hpp"' in avatar
assert avatar.index('#include "xrCore/Animation/Motion.hpp"') < avatar.index('definition->flags&esmStopAtEnd')
engine=read('engines/openxray16/src/xrCore/Animation/Motion.hpp')
assert 'enum ESMFlags' in engine and 'esmStopAtEnd = 1 << 1' in engine
print('PINNED_MANAGED_AVATAR_STOP_FLAG_OK direct stock motion enum header')
# Do not leave any other native adapter relying on the enum through a
# transitive precompiled header: the compiler failure occurs only when that
# adapter is instantiated by a different native fixture translation unit.
for unit in (r/'adapters/openxray16').rglob('*'):
    if unit.suffix not in {'.hpp','.inc','.cpp','.h'} or not unit.is_file():
        continue
    text=unit.read_text(encoding='utf-8-sig')
    if 'esmStopAtEnd' in text:
        assert '#include "xrCore/Animation/Motion.hpp"' in text, str(unit.relative_to(r))
print('PINNED_NATIVE_MOTION_ENUM_INCLUDES_OK all native stock flag consumers declare their direct dependency')
