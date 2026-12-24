"""Source-built renderer capability for XRGame's explicit serverless spectator.
No change to the stock vtables or ordinary asynchronous rendering path.
"""
from patch_remote_authority import edit

def renderer_edits(engine):
    files={}
    def replace(name,replacements):
        p=engine/'src/Layers'/name
        data=p.read_bytes()
        for a,b in replacements:data=edit(data,a,b)
        files[p]=data
    replace('xrRender_R2/r2.cpp',[
        (b'CRender RImplementation;',b'''CRender RImplementation;
bool oxrmp_spectator_sync = false;
// A local ABI-stable capability. Only the exact active renderer may be toggled.
extern "C" XR_EXPORT bool oxrmp_spectator_renderer_v1(IRender* expected, unsigned action)
{
    if (expected != &RImplementation || expected != GEnv.Render || action > 3)
        return false;
    if (action == 3)
    {
        if (!oxrmp_spectator_sync) return false;
        RImplementation.OXRMP_SpectatorDrain();
    }
    else if (action) oxrmp_spectator_sync = action == 1;
    return true;
}'''),
        (b'void CRender::OnCameraUpdated()',b'''void CRender::OXRMP_SpectatorDrain()
{
    // Calculate dispatches the render graph even if Render subsequently skips
    // its first frame after a device reset. Join all owners, as stock reset_begin.
    r_main.sync();
    r_sun.sync();
    r_sun_old.sync();
#if RENDER != R_R2
    r_rain.sync();
#endif
}

void CRender::OnCameraUpdated()'''),
        (b'''    ProcessHOMTask = &HOM.DispatchMTRender();
    if (Details)
        Details->DispatchMTCalc();''',b'''    ProcessHOMTask = &HOM.DispatchMTRender();
    if (oxrmp_spectator_sync)
    {
        // Device can skip DoRender (inactive, failed RenderBegin, reset).
        // Never let HOM outlive this frame or the serverless level resources.
        TaskScheduler->Wait(*ProcessHOMTask);
        ProcessHOMTask = nullptr;
    }
    if (Details)
    {
        Details->DispatchMTCalc();
        if (oxrmp_spectator_sync) Details->OXRMP_FinishCalc();
    }''')
    ])
    replace('xrRender_R2/r2.h',[(b'    void OnCameraUpdated() override;',b'    void OnCameraUpdated() override;\n    void OXRMP_SpectatorDrain();')])
    replace('xrRender_R2/r2_R_calculate.cpp',[
        (b'    TaskScheduler->Wait(*ProcessHOMTask);',b'''    extern bool oxrmp_spectator_sync;
    if (!oxrmp_spectator_sync) TaskScheduler->Wait(*ProcessHOMTask);''')
    ])
    replace('xrRender/DetailManager.h',[
        (b'    void DispatchMTCalc();',b'    void DispatchMTCalc();\n    void OXRMP_FinishCalc();')
    ])
    replace('xrRender/DetailManager.cpp',[
        (b'void CDetailManager::DispatchMTCalc()',b'''void CDetailManager::OXRMP_FinishCalc()
{
    if (m_calc_task)
    {
        TaskScheduler->Wait(*m_calc_task);
        m_calc_task = nullptr;
    }
}

void CDetailManager::DispatchMTCalc()''')
    ])
    return files
