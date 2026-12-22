"""Use host names for uniquely identified objects on native read-only UI surfaces."""
def host_identity_edits(engine):
    root=engine/"src/xrGame"
    changes={}
    def rewrite(path,include,old,new,extra=b""):
        target=root/path;data=target.read_bytes();nl=b"\r\n" if b"\r\n" in data else b"\n"
        if data.count(include)!=1 or data.count(old)!=1: raise SystemExit("Unexpected host name hook: "+str(path))
        data=data.replace(include,include+nl+b'#include "runtime_api.hpp"'+extra.replace(b'\n',nl),1)
        changes[target]=data.replace(old,new.replace(b'\n',nl),1)
    rewrite("HUDTarget.cpp",b'#include "HUDTarget.h"',
       b'F->OutNext("%s", StringTable().translate(others_inv_owner->Name()).c_str());',
       b'std::string ox_name;\n                            if (oxrmp::runtime::host_name(E, F, ox_name)) F->OutNext("%s", ox_name.c_str());\n                            else F->OutNext("%s", StringTable().translate(others_inv_owner->Name()).c_str());')
    rewrite("ui/UICharacterInfo.cpp",b'#include "UICharacterInfo.h"',
       b'm_icons[eName]->TextItemControl()->SetTextST(T->m_character_name.c_str());',
       b'std::string ox_name;\n        auto* obj = smart_cast<CGameObject*>(Level().Objects.net_Find(id));\n        if (oxrmp::runtime::host_name(obj, m_icons[eName]->GetFont(), ox_name))\n            m_icons[eName]->TextItemControl()->SetText(ox_name.c_str());\n        else m_icons[eName]->TextItemControl()->SetTextST(T->m_character_name.c_str());')
    hud=root/"HUDTarget.cpp";data=changes[hud];nl=b"\r\n" if b"\r\n" in data else b"\n"
    for old,new in [
        (b"            clamp(PP.RQ.range, ::detail::hud_target::NEAR_LIM, PP.RQ.range);",
         b"            clamp(PP.RQ.range, ::detail::hud_target::NEAR_LIM, PP.RQ.range);\n        oxrmp::runtime::pick_peer_target(PP.RQ.range);"),
        (b"        if ((PP.RQ.O && PP.RQ.O->getVisible()) || is_poltergeist)",
         b"        if (oxrmp::runtime::draw_peer_target(F, C_ON_NEUTRAL)) { C=C_ON_NEUTRAL; fuzzyShowInfo=0.f; }\n        else if ((PP.RQ.O && PP.RQ.O->getVisible()) || is_poltergeist)")
    ]:
        if data.count(old)!=1:raise SystemExit("Unexpected peer target HUD context")
        data=data.replace(old,new.replace(b"\n",nl),1)
    changes[hud]=data
    return changes
