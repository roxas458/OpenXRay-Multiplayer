"""Read-only proof of current native reload support bone on detached weapon visuals."""
from pathlib import Path
import sys
r=Path(__file__).resolve().parents[1]
def read(p):return (r/p).read_text()
stock=Path(sys.argv[1])/'src' if len(sys.argv)>1 else r/'engines/openxray16/src'
weapon=(stock/'xrGame/Weapon.cpp').read_text(encoding="utf-8-sig")
update=weapon.split("void CWeapon::UpdateXForm()",1)[1].split("void CWeapon::UpdateFireDependencies_internal()",1)[0]
assert "if ((HandDependence() == hd1Hand) || (GetState() == eReload) || (!E->g_Alive()))" in update and "boneL = boneR2;" in update
asset=read("adapters/openxray16/held_asset.hpp")
held=read("adapters/openxray16/held_visual.hpp")
npc=read("adapters/openxray16/remote_npc_display.hpp")
pending=read("adapters/openxray16/pending_resident_render.hpp")
legacy=read("adapters/openxray16/visual_proxy.hpp")
assert "support_anchor(bool one_hand,bool stock_reload)" in asset and "one_hand||stock_reload?2u:1u" in asset
assert "bool bind_anchors(IKinematics* skeleton)" in held and "support_anchor(asset_.one_hand,stock_reload_)" in held
assert "stock_reload_=stock_reload;" in held and "if(!bind_anchors(skeleton))" in held
assert "if(!model_||!bind_anchors(skeleton))return;" in held
assert "overlay->actual&&overlay->actual->kind==visual_overlay::Kind::reload" in npc
assert "actual->stock.kind==visual_overlay::Kind::reload" in pending
assert "view.action.motion" in legacy and "held_.select" in legacy and "stock_reload" not in legacy
print("NATIVE_RELOAD_MOUNT_SOURCE_OK stock eReload auxiliary support on current actual item/rig, no inference from legacy clip")
