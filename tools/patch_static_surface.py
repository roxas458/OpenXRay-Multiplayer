"""Generate the private read-only map stage from the exact selected engine revision.
The ordinary engine Load method and its ABI are not modified; this lives in xrGame.
"""
def once(s, mark):
    if s.count(mark)!=1: raise SystemExit('Unexpected static map source context: '+mark.decode()[:85])
    return s.index(mark)

def resource_inc(engine):
    data=(engine/'src/xrEngine/IGame_Level.cpp').read_bytes().replace(b'\r\n',b'\n')
    start=once(data,b'bool IGame_Level::Load(u32 dwNum)');end=once(data,b'int psNET_DedicatedSleep')
    body=data[start:end]; a=once(body,b'    // Initialize level data');v=once(body,b'    Sound->set_geometry_occ(')
    g=once(body,b'    GEnv.Render->level_Load(LL_Stream);');stop=once(body,b'    // Objects')
    if not(a<v<g<stop<once(body,b'    bReady = true;')): raise SystemExit('Re-audit stock map load ordering')
    # Never install the stock AI-facing sound handler. The real material remappers,
    # spatial indexes, CFORM and renderer calls are identical to the pinned loader.
    geometry=body[a:v].replace(b'    IReader& fs = *LL_Stream;',b'    if (!LL_Stream) return false;\n    IReader& fs = *LL_Stream;')
    fatal=b'        xrDebug::Fatal(DEBUG_INFO, "Can\'t find level configuration file \'%s\'.", temp);'
    if geometry.count(fatal)!=1:raise SystemExit('Changed stock level configuration loading')
    geometry=geometry.replace(fatal,b'        return false;')
    header=b'    hdrLEVEL H;\n    fs.r_chunk_safe(fsL_HEADER, &H, sizeof(H));'
    if geometry.count(header)!=1:raise SystemExit('Changed stock header chunk reader')
    geometry=geometry.replace(header,b'    hdrLEVEL H{};\n    if (fs.find_chunk(fsL_HEADER) != sizeof(H)) { FS.r_close(LL_Stream); return false; }\n    fs.r(&H, sizeof(H));')
    check=b'    R_ASSERT2(XRCL_PRODUCTION_VERSION == H.XRLC_version, "Incompatible level version.");'
    if geometry.count(check)!=1:raise SystemExit('Changed stock level version check')
    geometry=geometry.replace(check,b'    if (H.XRLC_version != XRCL_PRODUCTION_VERSION) { FS.r_close(LL_Stream); return false; }')
    load=b'    ObjectSpace.Load(build_callback, serialize_callback, deserialize_callback, remapping_materials_callback);'
    if geometry.count(load)!=1:raise SystemExit('Changed stock CFORM entry')
    geometry=geometry.replace(load,b'''    if (!fs.find_chunk(fsL_SHADERS) || !fs.find_chunk(fsL_VISUALS) || !fs.find_chunk(fsL_SECTORS)) {
        FS.r_close(LL_Stream); return false;
    }
    IReader* cform = FS.r_open("$level$", "level.cform");
    if (!cform || !retail_cform(cform->pointer(), cform->length())) {
        if (cform) FS.r_close(cform);
        FS.r_close(LL_Stream); return false;
    }
    // Same pinned loader, using the same just-checked reader (its overload
    // consumes/closes it). Never validate one file and reopen another.
    ObjectSpace.Load(cform, build_callback, serialize_callback, deserialize_callback, remapping_materials_callback);''')
    return b'''static bool acquire_static(CLevel& level, u32 dwNum)
{
    auto*& pLevel = level.pLevel;
    auto& ObjectSpace = level.ObjectSpace;
'''+geometry+body[g:body.index(b'\n',g)+1]+b'    FS.r_close(LL_Stream);\n    return true;\n}\n'

def callback_inc(engine):
    s=(engine/'src/xrEngine/IGame_Level.cpp').read_bytes().replace(b'\r\n',b'\n');a=once(s,b'void build_callback(');b=once(s,b'} // namespace\n\nbool IGame_Level::Load(')
    return s[a:b]

def hooks(engine):
    from patch_remote_authority import edit
    start=engine/'src/xrGame/Level_start.cpp';data=start.read_bytes();data=edit(data,b'int g_cl_save_demo = 0;',b'#include "static_surface_native.inc"\n\nint g_cl_save_demo = 0;');data=edit(data,b'    net_start_result_total = TRUE;',b'    if (oxrmp::static_surface::start(*this, op_server, op_client)) return true;\n    net_start_result_total = TRUE;')
    generated=start.parent/'oxrmp_static_assets.generated.inc'
    if generated.exists():raise SystemExit('Static surface generated include must not preexist')
    return {start:data,generated:callback_inc(engine)+resource_inc(engine)}

def lifetime(data,method,stop):
    from patch_remote_authority import edit
    inc=b'#include "remote_scene_hooks.hpp"';data=edit(data,inc,inc+b'\n#include "static_surface_entry.hpp"');old=method+b'\n{\n    oxrmp::remote_scene::level_gone(this);';new=method+b'\n{\n'+(b'    if (oxrmp::static_surface::stop(this)) { oxrmp::static_surface::cleanup(this); return; }\n' if stop else b'    const bool oxrmp_static_only = oxrmp::static_surface::stop(this);\n    oxrmp::static_surface::destroyed(this);\n')+b'    oxrmp::remote_scene::level_gone(this);'
    data=edit(data,old,new)
    if not stop:
        # A fresh CLevel owns HUD/managers, but this path never started scripts,
        # initialized a level graph/trade/runtime, or touched the existing title AI.
        a=once(data,b'CLevel::~CLevel()');b=once(data,b'shared_str CLevel::name() const')
        block=data[a:b]
        for old,new in [
            (b'    oxrmp::runtime::shutdown();',b'    if (!oxrmp_static_only) oxrmp::runtime::shutdown();'),
            (b'if (!GEnv.isDedicatedServer)',b'if (!oxrmp_static_only && !GEnv.isDedicatedServer)'),
            (b'    ai().unload();',b'    if (!oxrmp_static_only) ai().unload();'),
            (b'    CTradeParameters::clean();',b'    if (!oxrmp_static_only) CTradeParameters::clean();')
        ]:block=edit(block,old,new)
        data=data[:a]+block+data[b:]
        # No stock callbacks ever registered by the read-only owner. Defense in
        # depth in case a standard menu/console path touches the CLevel.
        for marker in (b'void CLevel::OnFrame()', b'void CLevel::OnRender()',
                       b'void CLevel::OnEvent(EVENT E, u64 P1, u64 /**P2**/)',
                       b'void CLevel::DumpStatistics(IGameFont& font, IPerformanceAlert* alert)'):
            old=marker+b'\n{'
            data=edit(data,old,old+b'\n    if (oxrmp::static_surface::stop(this)) return;')
    return data


def other_guards(engine,game,menu):
    from patch_remote_authority import edit
    root=engine/'src/xrGame'
    def add(files,filename,edits):
        p=root/filename;data=files[p]
        for old,new in edits:data=edit(data,old,new)
        files[p]=data
    add(game,'GamePersistent.cpp',[
        (b'#include "environment_render.hpp"',b'#include "environment_render.hpp"\n#include "static_surface_entry.hpp"'),
        (b'void CGamePersistent::OnFrame()\n{',b'''void CGamePersistent::OnFrame()
{
    if (oxrmp::static_surface::owned(g_pGameLevel))
    {
        if (!m_pMainMenu->IsActive()) m_pMainMenu->DestroyInternal(false);
        return; // scene owner, NOT stock SP/AI/scripts/scheduler
    }'''),
        (b'void CGamePersistent::OnAppEnd()\n{',b'''void CGamePersistent::OnAppEnd()
{
    // Normal SDL close queues KERNEL:disconnect before quit. Also make a
    // direct application shutdown safe while renderer/input are still alive.
    if (oxrmp::static_surface::owned(g_pGameLevel))
    {
        g_pGameLevel->net_Stop();
        DestroyLevel(g_pGameLevel);
        Disconnect();
    }'''),
        (b'    if (E == eQuickLoad)\n    {',b'''    if (E == eQuickLoad && oxrmp::static_surface::owned(g_pGameLevel))
    {
        pstr ignored = pstr(P1); xr_free(ignored); return;
    }
    if (E == eQuickLoad)
    {''')
    ])
    add(menu,'MainMenu.cpp',[
        (b'void CMainMenu::Activate(bool bActivate)\n{',b'''void CMainMenu::Activate(bool bActivate)
{
    if (bActivate && oxrmp::static_surface::owned(g_pGameLevel))
    {
        oxrmp::static_surface::leave(); return;
    }'''),
        (b'void CMainMenu::Screenshot(IRender::ScreenshotMode mode, LPCSTR name)\n{',b'''void CMainMenu::Screenshot(IRender::ScreenshotMode mode, LPCSTR name)
{
    if (mode == IRender::SM_FOR_GAMESAVE && oxrmp::static_surface::owned(g_pGameLevel)) return;''')
    ])
