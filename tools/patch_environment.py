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
        ('#include "game_sv_single.h"','#include "game_sv_single.h"\n#include "party_rollback_hooks.hpp"\n#include "ordinary_load.hpp"'),
        ('    if (E == eQuickLoad)\n    {','''    if (E == eQuickLoad)
    {
        const bool party_event=oxrmp::party_rollback::tagged(P2);
        if (party_event && !oxrmp::party_rollback::authorize(reinterpret_cast<const char*>(P1),P2))
        {
            pstr rejected=reinterpret_cast<pstr>(P1); xr_free(rejected); return;
        }
        if (!party_event)
        {
            oxrmp::party_rollback::manual_load_requested(reinterpret_cast<const char*>(P1));
            oxrmp::native::ordinary_load_begin();
        }'''),
        ('        game->restart_simulator(saved_name);','        game->restart_simulator(saved_name);\n        if (party_event) oxrmp::party_rollback::event_ended(P2);\n        else oxrmp::party_rollback::manual_load_event_ended();'),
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
