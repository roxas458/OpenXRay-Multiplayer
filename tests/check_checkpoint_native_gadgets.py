"""Source audit only: actual stock torch and active independent detector."""
from pathlib import Path
import argparse
r=Path(__file__).resolve().parents[1]
a=argparse.ArgumentParser();a.add_argument("--engine",type=Path,default=r/"engines/openxray16");engine=a.parse_args().engine
def read(n):return (r/n).read_text(encoding="utf-8-sig")
def stock(n):return (engine/"src/xrGame"/n).read_text(encoding="utf-8-sig")
def ordered(s,*tokens):
    at=0
    for token in tokens:at=s.index(token,at)+len(token)
core=read("core/include/oxrmp/party_gadget.hpp")
native=read("adapters/openxray16/stock_gadget_native.hpp")
registry=read("adapters/openxray16/native_guest_registry.hpp")
scene=read("core/include/oxrmp/remote_native_scene.hpp")
party=read("core/include/oxrmp/remote_native_party.hpp")
mesh=read("adapters/openxray16/remote_npc_display.hpp")
gadget=read("adapters/openxray16/gadget_visual.hpp")
ordered(core,"struct Mount","struct Torch","struct Host","inline bool valid(const Mount","inline bool valid(const Torch","inline bool valid(const Host","mount_width=33","torch_width","host_width","mount_put","mount_get")
ordered(native,"stock_mount","cNameSect","cNameVisual","attach_bone_name","attach_angle_offset","attach_position_offset","native_mount_offset_id","HostAgentSource::bind","actor.inventory()","Level().Objects.net_Find","ID_Parent","actor.attached","torch_active()","OXRMP_ObserveEmitterDirection","CCustomDetector","IsWorking()")
ordered(stock("Torch.cpp"),"static Fvector TORCH_OFFSET = {-0.2f, +0.1f, -0.3f};","void CTorch::UpdateCL()","m_prev_hp.x = angle_inertion_var","m_prev_hp.y = angle_inertion_var","dir.setHP(m_prev_hp.x + m_delta_h, m_prev_hp.y)","offset.mad(M.i, TORCH_OFFSET.x)","offset.mad(M.j, TORCH_OFFSET.y)","offset.mad(M.k, TORCH_OFFSET.z)","light_render->set_rotation(dir, right)")
ordered(registry,"bool visit_remote_visuals(","if(gadgets&&w.gear_admitted","visit_active_echo","exact_supply","owned_supply","stock_gadget_native::stock_mount","if(!current(w))return false","inspect(static_cast<const CActor&>")
ordered(party,"struct Source","party_gadget::Mount detector","party_gadget::detector(s.detector)","s.detector.present()","f.stamps[n].detector","gadget_wire","gadget_wire?6","mount_put","mount_get","canonical.size()!=n-32","stamp.detector={}")
ordered(scene,"party_gadget::Host host_gadgets","party_gadget::valid(f.host_gadgets)","f.host_gadgets.known()","gadget_wire","gadget_wire?3","host_put","host_get","canonical.size()!=n-32","f.host_gadgets")
ordered(gadget,"void update_exact(","party_gadget::valid","gadget_asset","native_rig::signature","native_mount_offset_id","update(mount.section","asset_.mesh")
ordered(mesh,"class Mesh","GadgetVisual","void hide()","detector_.suspend()","torch_.suspend()","void place(","detector_.update_exact","torch_.update_exact","void update_host(","shot->gadgets","void update_companions","stamp->second.detector")
patch=read("tools/patch_openxray.py")
ordered(patch,'torch_direction=b"                light_render->set_rotation(dir, right);"',
        'if (light_on != m_switched_on) m_oxrmp_emitter_known = false;',
        'torch_direction+torch_cpp_nl', 'm_oxrmp_emitter_direction = dir;', 'm_oxrmp_emitter_frame = Device.dwFrame;',
        'm_oxrmp_emitter_known = light_render->get_active()', 'bool CTorch::OXRMP_ObserveEmitterDirection(Fvector& out) const',
        '!m_oxrmp_emitter_known || Device.dwFrame - m_oxrmp_emitter_frame > 1u', 'out = m_oxrmp_emitter_direction;')
# An exact stock lamp carries a shadowed spot and a separate unshadowed
# fill. Both are conditional on the native beam readback, not player gaze.
# Cross-check the vanilla renderer recipe, including R1's spot-only override.
ordered(stock("Torch.cpp"),"static const Fvector OMNI_OFFSET = {-0.2f, +0.1f, -0.1f};",
        "light_render->set_shadow(true)","light_omni->set_type(IRender_Light::POINT)","light_omni->set_shadow(false)",
        "TORCH_OFFSET.x = 0","TORCH_OFFSET.z = 0",'"omni_color_r2"','"omni_range_r2"',
        "offset.mad(M.i, OMNI_OFFSET.x)","offset.mad(M.j, OMNI_OFFSET.y)","offset.mad(M.k, OMNI_OFFSET.z)","light_omni->set_position(offset)")
ordered(gadget,"strict_mount_!=mount||strict_owner_!=owner||strict_settings_!=pSettings","if(id_)clear()",
        "held::catalog().configure","GadgetAsset exact","strict_mount_=mount","update(mount.section")
ordered(gadget,"void dark()","omni_->set_active(false)","void release()","dark()","omni_.destroy()")
ordered(gadget,"void lamp_profile(","omni_color_r2","omni_range_r2","IRender_Light::POINT","omni_->set_shadow(false)",
        "omni_->set_range","omni_->set_color","spot_->set_shadow(exact)")
ordered(gadget,"if(type_!=Gadget::torch||!on||!budget){dark();return;}",
        "lamp_profile(*k)","lamp_frame(emitter,look","fill_position.mad(emitter.i,-.2f)","fill_position.mad(emitter.j,.1f)",
        "fill_position.mad(emitter.k,-.1f)","omni_->set_position(fill_position)","omni_->set_rotation(dir,right)","omni_->set_active(true)")
assert "capability=0x4f435047u" in read("core/include/oxrmp/checkpoint_transfer.hpp")
assert '"OXRMP-REMOTE-MEMBER-OCPG-v1"' in read("core/src/remote_member_auth.cpp")
print("CHECKPOINT_NATIVE_GADGETS_SOURCE_OK exact native host torch/active Echo ownership, same-image mount/beam witness and local-only renderer")
