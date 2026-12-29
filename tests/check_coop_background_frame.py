"""Read-only exact source proof: co-op focus loss must not stop simulation or run two uncapped render loops."""
from pathlib import Path
import sys
ROOT=Path(__file__).resolve().parents[1]
ENGINE=Path(sys.argv[1])
sys.path.insert(0,str(ROOT/'tools'))
from patch_coop_background import edits

def ordered(s,*tokens):
    i=0
    for token in tokens:
        at=s.find(token,i);assert at>=0,token;i=at+len(token)

paths=edits(ENGINE,{})
device=paths[ENGINE/'src/xrEngine/device.cpp'].decode().replace('\r\n','\n')
header=paths[ENGINE/'src/xrEngine/device.h'].decode().replace('\r\n','\n')
persistent=paths[ENGINE/'src/xrGame/GamePersistent.cpp'].decode().replace('\r\n','\n')
scheduler=(ENGINE/'src/xrCore/Threading/TaskManager.cpp').read_text()
runtime=(ROOT/'adapters/openxray16/runtime_impl.hpp').read_text(encoding="utf-8-sig")
frontend=(ROOT/'tools/patch_persistent_guest_frontend.py').read_text()
# Real original behavior: focus loss used to pause worker pool even while
# rsAlwaysActive retained owner frames; Wait then performs pending tasks.
ordered(scheduler,'void TaskManager::TaskWorkerStart()','if (!shouldPause.load','ExecuteOneTask()','newWorkArrived.Wait()',
        'while (shouldPause.load','void TaskManager::Wait(','while (!task.IsFinished())','ExecuteOneTask()')
ordered(device,'oxrmp_background_frame(CRenderDevice& device)','device.OXRMP_CoopBackground()','!device.b_is_InFocus',
        'g_pGameLevel','!device.dwPrecacheFrame','!device.IsAnselActive','!g_bBenchmark','device.editor().GetState()',
        'void CRenderDevice::DoRender()','oxrmp_background_frame(*this)','SDL_GetWindowFlags(m_sdlWnd)',
        '!oxrmp_coop_presentation_required','SDL_WINDOW_HIDDEN | SDL_WINDOW_MINIMIZED','now < oxrmp_next_presentation',
        'oxrmp_next_presentation = now + std::chrono::milliseconds(oxrmp_coop_presentation_required ? 33 : 66)',
        'if (b_is_Active && RenderBegin())','seqRender.Process()','RenderEnd()')
frame=device[device.index('void CRenderDevice::ProcessFrame()'):device.index('void CRenderDevice::ProcessEvent')]
ordered(frame,'BeforeFrame()','oxrmp_wall_start','FrameMove();','OnCameraUpdated();','TaskScheduler->AddTask',
        'seqFrameMT.Process();','DoRender();','TaskScheduler->Wait(processSeqParallel)','const u32 budget = updateDelta > 16u ? updateDelta : 16u',
        'OXRMP_WallClock::now() - oxrmp_wall_start','Sleep(budget - static_cast<u32>(elapsed))')
assert frame.count('return;')==1 # the original BeforeFrame early exit only
ordered(device,'void CRenderDevice::OXRMP_SetCoopBackground(bool enabled)','oxrmp_coop_background == enabled',
        'oxrmp_coop_presentation_required = true','oxrmp_next_presentation = {}','b_is_Active = b_is_InFocus || enabled',
        'if (!enabled && !b_is_InFocus)','app_inactive_time_start = TimerMM.GetElapsed_ms()','TaskScheduler->Pause(!b_is_InFocus && !enabled)',
        'void CRenderDevice::OXRMP_RequireCoopPresentation','oxrmp_next_presentation = {}')
ordered(device,'void CRenderDevice::OnWindowActivate','window != m_sdlWnd','if (OXRMP_CoopBackground() && window != m_sdlWnd)',
        'SDL_GetWindowFlags(m_sdlWnd)','SDL_WINDOW_INPUT_FOCUS','SDL_WINDOW_HIDDEN | SDL_WINDOW_MINIMIZED',
        'pInput->GrabInput(true)','pInput->GrabInput(false)','b_is_Active = activated || OXRMP_CoopBackground()',
        'TaskScheduler->Pause(false)','if (!OXRMP_CoopBackground())','app_inactive_time +=',
        'seqAppDeactivate.Process()','TaskScheduler->Pause(!OXRMP_CoopBackground())')
assert 'GameType() == 1 && !psDeviceFlags.test(rsAlwaysActive) && !OXRMP_CoopBackground()' in device
background_render=device[device.index('void CRenderDevice::DoRender()'):device.index('    CStatTimer renderTotalReal;')]
ordered(background_render,'platform_only =','ImGuiConfigFlags_ViewportsEnable','ImGui::UpdatePlatformWindows()',
    'SDL_WINDOW_HIDDEN | SDL_WINDOW_MINIMIZED','platform_only();','return;',
    'now < oxrmp_next_presentation','platform_only();','return;')
assert 'RenderPlatformWindowsDefault' not in background_render
ordered(device,'ImGui::NewFrame()','seqFrame.Process();','ImGui::EndFrame();') # stock ImGui frame ends before paced presentation
ordered(persistent,'void CGamePersistent::OnAppActivate()','if (Device.OXRMP_CoopBackground())','if (bEntryFlag)','return;',
        'else if (psDeviceFlags.test(rsAlwaysActive))','return;',
        'Device.Pause(FALSE, !bRestorePause, TRUE, "CGP::OnAppActivate")','bEntryFlag = TRUE;')
assert 'if (!bEntryFlag || psDeviceFlags.test(rsAlwaysActive) || Device.OXRMP_CoopBackground())' in persistent
assert header.count('void OXRMP_SetCoopBackground(bool enabled);')==1
assert 'bool oxrmp_coop_background = false;' in device and 'oxrmp_coop_background' not in header
ordered(runtime,'set_background_activity(bool enabled)','background_activity==enabled','psDeviceFlags.test(rsAlwaysActive)',
        'psDeviceFlags.set(rsAlwaysActive,true)','Device.OXRMP_SetCoopBackground(true)','persistent->CGamePersistent::OnAppActivate()','background_override',
        'psDeviceFlags.set(rsAlwaysActive,false)','Device.OXRMP_SetCoopBackground(false)','background_activity=enabled')
ordered(runtime,'update_background_presentation()','!native::is_host()||!native::shared_campaign()',
        'runtime().idle()','remote_manual_load_required()||!native::sync_members().empty()',
        'Device.OXRMP_RequireCoopPresentation(required)','catch(...){Device.OXRMP_RequireCoopPresentation(true);}')
ordered(runtime,'void shutdown(','native::stop();','set_background_activity(false)','local_bound=false')
ordered(runtime,'void frame(','if(!playtest_enabled()){set_background_activity(false);','if(faulted){set_background_activity(false);',
        'Device.OXRMP_RequireCoopPresentation(true)','set_background_activity(true)','native::tick(','native_guest_host_runtime::update();',
        'update_background_presentation();','if(!native::session_ready())')
assert 'seqAppActivate.Process()' not in runtime
assert 'out.update(focus)' in frontend and 'background_edits(root,{**prior,**out})' in frontend
# Deterministic owner/presentation scheduling examples (no game or compiler).
# 16ms wall owner updates remain at 62.5Hz; render only on the explicit
# background cadence, and return instantly on regained focus/consumer.
def simulated(required,hidden=False,precaching=False,focused=False):
    next_render=0;owner=render=0
    for wall in range(0,2000,16):
        owner+=1
        if focused or precaching:
            render+=1;next_render=0;continue
        if hidden and not required:continue
        if wall>=next_render:
            render+=1;next_render=wall+(33 if required else 66)
    return owner,render
n,solo=simulated(False);n2,party=simulated(True)
assert n==n2==125 and 0<solo<party<n
assert simulated(False,hidden=True)==(n,0)
assert simulated(True,hidden=True)==(n,party)
assert simulated(False,hidden=True,precaching=True)==(n,n)
assert simulated(False,focused=True)==(n,n)
print("COOP_BACKGROUND_FRAME_SOURCE_OK stock frame/MT/network cadence unchanged by presentation, workers not paused, no focus clock rewind, solo hidden/15 Hz render and guest 30 Hz budget; no game run")
