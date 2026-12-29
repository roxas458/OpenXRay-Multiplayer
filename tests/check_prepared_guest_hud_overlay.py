"""Read-only pinned source audit of the optional prepared guest HUD guard.
`pinned` composes standard task/HUD edits plus optional role in temp bytes.
"""
from pathlib import Path
import argparse
import re
import subprocess
import sys
import tempfile
PIN="e973013044fd9afcfa4eb214a811988d14b71a0d"
PROJECT=Path(__file__).resolve().parents[1]

def compact(s): return re.sub(r"\s+", "", s)
def body(text, signature):
    start=text.index("{",text.index(signature)+len(signature))
    depth=1
    for end in range(start+1,len(text)):
        depth+=(text[end]=="{")-(text[end]=="}")
        if depth==0:return text[start+1:end]
    raise AssertionError(f"unterminated {signature}")
def strip_comments(s):return re.sub(r"//[^\n]*|/\*.*?\*/", "", s, flags=re.S)

def ordinary(lh,level,hh,hud):
    assert all("OXRMP_PreparedGuestFrontend" not in t and "OXRMP_KeepPreparedGuestOffline" not in t and "m_oxrmp_prepared_guest_frontend" not in t for t in (lh,level,hh,hud))
    assert "pHUD = xr_new<CHUDManager>();" in level
    assert "return pUIGame;" in body(hh,"CUIGameCustom* GetGameUI()")
    assert "Game().createGameUI()" in body(hud,"void CHUDManager::Load()")
    assert "pUIGame->HideShownDialogs()" in body(hud,"void CHUDManager::OnUIReset()")

def fixture(lh,level,hh,hud):
    assert "bool OXRMP_PreparedGuestFrontend() const noexcept;" in lh
    assert "const bool m_oxrmp_prepared_guest_frontend=false;" in hh
    assert compact(body(hh,"CUIGameCustom* GetGameUI()"))=="returnOXRMP_KeepPreparedGuestOffline()?nullptr:pUIGame;"
    constructor=body(level,"CLevel::CLevel()")
    assert constructor.index("m_game_task_manager =")<constructor.index("if (OXRMP_PreparedGuestFrontend())")<constructor.index("pHUD = xr_new<CHUDManager>(oxrmp::guest_task::PreparedFrontendTag{})")
    assert "else\n        pHUD = xr_new<CHUDManager>();" in constructor
    native=(PROJECT/"adapters/openxray16/prepared_guest_task_role.inc").read_text(encoding='utf-8-sig')
    assert compact(body(native,"bool CLevel::OXRMP_PreparedGuestFrontend()const noexcept"))=="returnm_game_task_manager&&m_game_task_manager->OXRMP_IsGuestFrontend();"
    name="CHUDManager::CHUDManager(oxrmp::guest_task::PreparedFrontendTag)"
    initializer=hud[hud.index(name):hud.index("{",hud.index(name))]
    assert "m_oxrmp_prepared_guest_frontend(true)" in initializer and "m_pHUDTarget(xr_new<CHUDTarget>())" in initializer
    assert not body(hud,name).strip() # never Game/stock PDA/UI construction
    gate=compact(strip_comments(body(hud,"bool CHUDManager::OXRMP_KeepPreparedGuestOffline() const noexcept")))
    assert gate==("constautodecision=oxrmp::guest_hud::decide(m_oxrmp_prepared_guest_frontend,b_online,pUIGame!=nullptr);"
                  "if(decision==oxrmp::guest_hud::Decision::refused)std::abort();"
                  "returndecision==oxrmp::guest_hud::Decision::keep_offline;")
    for s in ("Load()","OnConnected()","OnDisconnected()","OnUIReset()","OnFrame()",
              "Render_First(u32 context_id)","Render_Last(u32 context_id)","RenderUI()","RenderActiveItemUI()"):
        assert compact(strip_comments(body(hud,"void CHUDManager::"+s))).startswith("if(OXRMP_KeepPreparedGuestOffline())return;"),s
    assert compact(strip_comments(body(hud,"bool CHUDManager::RenderActiveItemUIQuery()"))).startswith("if(OXRMP_KeepPreparedGuestOffline())returnfalse;")
    assert compact(strip_comments(body(hud,"CHUDManager::~CHUDManager()"))).startswith("OnDisconnected();")
    assert "oxrmp::runtime::draw_campaign()" in hud and "oxrmp::runtime::draw_journal(" in hud # standard overlay intact

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--engine",type=Path,required=True)
    p.add_argument("--mode",choices=("default","fixture","pinned"),required=True)
    a=p.parse_args()
    assert subprocess.check_output(["git","-C",str(a.engine),"rev-parse","HEAD"],text=True).strip()==PIN
    names=("Level.h","Level.cpp","HUDManager.h","HUDManager.cpp")
    def texts(root):return tuple((root/"src/xrGame"/n).read_text(encoding="utf-8-sig") for n in names)
    if a.mode=="default":ordinary(*texts(a.engine))
    elif a.mode=="fixture":fixture(*texts(a.engine))
    else:
        sys.path.insert(0,str(PROJECT/"tools"))
        import patch_prepared_guest_hud as role
        import patch_prepared_guest_tasks as task
        with tempfile.TemporaryDirectory() as t:
            temp=Path(t);root=temp/"src/xrGame";root.mkdir(parents=True)
            for name in names:
                (root/name).write_bytes(subprocess.check_output(["git","-C",str(a.engine),"show",PIN+":src/xrGame/"+name]))
            def replace(path,old,new):
                f=root/path;raw=f.read_bytes();nl=b'\r\n' if b'\r\n' in raw else b'\n'
                a=old.encode().replace(b'\n',nl);b=new.encode().replace(b'\n',nl)
                assert raw.count(a)==1;f.write_bytes(raw.replace(a,b,1))
            # Exact relevant standard overlay anchors, no writes to engine.
            replace("Level.cpp",'#include "Actor.h"','#include "Actor.h"\n#include "runtime_impl.hpp"')
            replace("HUDManager.h","    void SetRenderable(bool renderable)","    bool OXRMP_CanDrawReplies() const noexcept { return b_online && psHUD_Flags.is(HUD_DRAW_RT2); }\n    void SetRenderable(bool renderable)")
            replace("HUDManager.cpp",'#include "HUDManager.h"','#include "HUDManager.h"\n#include "runtime_api.hpp"')
            replace("HUDManager.cpp","        UI().RenderFont();","        oxrmp::runtime::draw_campaign();\n        UI().RenderFont();")
            replace("HUDManager.cpp","    m_pHUDTarget->Render();","    m_pHUDTarget->Render();\n    oxrmp::runtime::draw_journal(m_pHUDTarget->GetHUDCrosshair().OXRMP_PanelShader());")
            default=texts(temp);ordinary(*default)
            h=root/"HUDManager.h"
            for path,data in role.header_edits(temp,{h:h.read_bytes()}).items():path.write_bytes(data)
            l=root/"Level.cpp";l.write_bytes(role.level(task.level(l.read_bytes())))
            s=root/"HUDManager.cpp";s.write_bytes(role.source(s.read_bytes()))
            fixture(*texts(temp))
    print("PREPARED_GUEST_HUD_OVERLAY_OK",a.mode,"offline null UI only, no stock Game/PDA/scheduler invocation")

if __name__=="__main__":main()
