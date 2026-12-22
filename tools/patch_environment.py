"""Render-only host environment. Both hooks live in shipped xrGame, not xrEngine."""
def environment_edits(engine):
    root=engine/"src/xrGame"
    def change(path,ops):
        data=path.read_bytes();nl=b"\r\n" if b"\r\n" in data else b"\n"
        for before,after in ops:
            old=before.encode().replace(b"\n",nl)
            if data.count(old)!=1: raise ValueError(f"{path}: unknown weather hook {before!r}")
            data=data.replace(old,after.encode().replace(b"\n",nl),1)
        return data
    renderer=root/"GamePersistent.cpp";clock=root/"ui/UIInventoryUtilities.cpp"
    return {renderer:change(renderer,[
        ('#include "GamePersistent.h"', '#include "GamePersistent.h"\n#include "environment_render.hpp"'),
        ("    inherited::OnFrame();", """    {
        oxrmp::environment_render::Frame shared_sky(g_pGameLevel && g_pGameLevel->bReady &&
            !GEnv.isDedicatedServer && GameID() == eGameIDSingle && (!Device.Paused() || Device.dwPrecacheFrame) ? &Environment() : nullptr,
            g_pGameLevel ? g_pGameLevel->name().c_str() : nullptr);
        inherited::OnFrame();
    }"""),
        ("CGamePersistent::~CGamePersistent()\n{", "CGamePersistent::~CGamePersistent()\n{\n    oxrmp::environment_render::release();")]),
        clock:change(clock,[
        ('#include "UIInventoryUtilities.h"','#include "UIInventoryUtilities.h"\n#include "environment_view.hpp"'),
        ("return GetTimeAsString(Level().GetGameTime(), timePrec, timeSeparator, full_mode);",
         "return GetTimeAsString(oxrmp::environment_view::display_clock(Level().GetGameTime()), timePrec, timeSeparator, full_mode);")])}
