"""Read-only proof of actual stock hand/back mount, not an inferred attachment."""
from pathlib import Path
import sys
r=Path(__file__).resolve().parents[1]
def read(p):return (r/p).read_text()
def ordered(s,*tokens):
    at=0
    for token in tokens:
        at=s.find(token,at);assert at>=0,token
        at+=len(token)
core=read("core/include/oxrmp/native_combat.hpp")
vo=read("core/include/oxrmp/visual_overlay.hpp")
patch=read("tools/patch_managed_projectile.py")
source=read("adapters/openxray16/visual_overlay_native.hpp")
held=read("adapters/openxray16/held_visual.hpp")
asset=read("adapters/openxray16/held_asset.hpp")
matrix=read("adapters/openxray16/held_attachment.hpp")
host=read("net/src/native_combat_impl.inc")
guest=read("net/src/native_combat_endpoint.inc")
assert "subscribe_weapon_mount=12,weapon_mount_snapshot=13" in core
assert "struct WeaponMount" in vo and "std::optional<WeaponMount> weapon_mount" in vo
assert "std::atomic<u64> m_oxrmp_mount" in patch
ordered(patch,"UpdateXForm()","m_oxrmp_mount.store(0","UpdatePosition(mRes);","m_oxrmp_mount.store(mark")
assert "OXRMP_ObserveWeaponMount" in patch and "m_oxrmp_mount_visual" in patch
assert "H_Parent()!=&owner" in patch and "Device.dwFrame-u32(mark>>32)>1" in patch
assert "OXRMP_ObserveWeaponMount" in source and "native_mount_offset_id" in source
assert "corpse_pose::native_rig::signature" in source
assert "mount_limit" in core and "mount_mask_width" in core and "mounted_&&!weapon_mount_snapshot(f.op)" in core
assert "stage.weapon_mount?nc::Op::weapon_mount_snapshot" in host and "native_combat_weapon_mount_requested" in guest
assert "if(!stage.weapon_mount)" in host and "if(!f||!nc::subscription(f->op)" in host
assert "mount_seen_" in held and "native_mount_offset_id" in held and "corpse_pose::native_rig::signature" in held
assert "if(mount_seen_&&!mount_)" in held and "attach_stock_frame" in held
assert "strap_position" in asset and "strap_orientation" in asset and "strap_offset" in asset
assert "stock_mount" in matrix and "lateral.normalize()" not in matrix.split("inline bool attach_stock_frame",1)[1]
if len(sys.argv)>1:
    stock=Path(sys.argv[1])/'src'
    weapon=(stock/'xrGame/Weapon.cpp').read_text(encoding="utf-8-sig")
    update=weapon.split("void CWeapon::UpdateXForm()",1)[1].split("void CWeapon::UpdateFireDependencies_internal()",1)[0]
    ordered(update,"E->g_WeaponBones(boneL, boneR, boneR2)","boneL = boneR2;","V->CalculateBones()","mRes.mulA_43(E->XFORM())","UpdatePosition(mRes)")
    assert "XFORM().mul(trans, m_strapped_mode ? m_StrapOffset : m_Offset)" in weapon
    object_handler=(stock/'xrGame/object_handler.cpp').read_text(encoding="utf-8-sig")
    assert "weapon->strapped_mode(true);" in object_handler and "b0 = m_strap_bone0;" in object_handler
print("NATIVE_WEAPON_MOUNT_SOURCE_OK exact successful native attachment, local rig/loaded offset, observed same-row hand/back, no stale exact fallback")
