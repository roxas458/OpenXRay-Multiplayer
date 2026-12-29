"""Full matched engine only: keep cooperative simulation alive without two unrestricted render loops."""
from patch_prepared_guest_actor import replace


def edits(root, prior):
    engine = root / "src/xrEngine"
    game = root / "src/xrGame"
    out = {}
    def source(path):
        return prior[path] if path in prior else path.read_bytes()
    path = engine / "device.h"
    data = replace(source(path), "    bool Paused();", """    bool Paused();
    // Exact local cooperative owner lifetime, not a graphics setting.
    // Implemented by the matched xrEngine; no object layout changes.
    void OXRMP_SetCoopBackground(bool enabled);
    void OXRMP_RequireCoopPresentation(bool required);
    bool OXRMP_CoopBackground() const noexcept;""", "cooperative background owner API")
    out[path] = data
    path = engine / "device.cpp"
    data = replace(source(path), "#include <SDL.h>", "#include <SDL.h>\n#include <chrono>", "real wall-clock presentation budget")
    data = replace(data, "using namespace xray;\n\nbool CRenderDevice::RenderBegin()", """using namespace xray;

namespace
{
// Engine owner thread only. Avoid changing CRenderDevice data layout; the
// native cooperative runtime acquires and releases the exact local lifetime.
using OXRMP_WallClock = std::chrono::steady_clock;
bool oxrmp_coop_background = false;
bool oxrmp_coop_presentation_required = true;
OXRMP_WallClock::time_point oxrmp_next_presentation{};
bool oxrmp_background_frame(CRenderDevice& device)
{
    return device.OXRMP_CoopBackground() && !device.b_is_InFocus &&
        g_pGameLevel && device.m_sdlWnd && !device.dwPrecacheFrame &&
        !device.IsAnselActive && !g_bBenchmark &&
        device.editor().GetState() == editor::ide::visible_state::hidden;
}
}

bool CRenderDevice::RenderBegin()""", "only actual background gameplay; no preload/editor/benchmark cap")
    data = replace(data, "g_pGamePersistent->GameType() == 1 && !psDeviceFlags.test(rsAlwaysActive)",
                   "g_pGamePersistent->GameType() == 1 && !psDeviceFlags.test(rsAlwaysActive) && !OXRMP_CoopBackground()", "no precache focus auto-pause during coop")
    data = replace(data, """    ZoneScoped;

    CStatTimer renderTotalReal;""", """    ZoneScoped;

    // The local owner still runs FrameMove / physics / network / MT for
    // every frame. Only presentation is paced when another window has
    // focus. During loading, focus, full editor, benchmark or device
    // precache the original renderer and Present remain unchanged.
    if (oxrmp_background_frame(*this))
    {
        // FrameMove already ended the ImGui frame. Its platform windows
        // still need their per-frame lifecycle update even when the real
        // main/secondary presentation is paced. Never render them here.
        const auto platform_only = []{
            if (ImGui::GetIO().ConfigFlags & ImGuiConfigFlags_ViewportsEnable)
                ImGui::UpdatePlatformWindows();
        };
        const auto flags = SDL_GetWindowFlags(m_sdlWnd);
        // Minimized solo host has no remote visual consumer. With an
        // actual guest keep the original scene visible lifecycle ticking.
        if (!oxrmp_coop_presentation_required && (flags & (SDL_WINDOW_HIDDEN | SDL_WINDOW_MINIMIZED)))
        {
            platform_only();
            return;
        }
        const auto now = OXRMP_WallClock::now();
        if (now < oxrmp_next_presentation)
        {
            platform_only();
            return;
        }
        oxrmp_next_presentation = now + std::chrono::milliseconds(oxrmp_coop_presentation_required ? 33 : 66);
    }
    else
        oxrmp_next_presentation = {};

    CStatTimer renderTotalReal;""", "presentation-only throttle outside native frame scheduling")
    data = replace(data, "    const u64 frameStartTime = TimerGlobal.GetElapsed_ms();", """    const u64 frameStartTime = TimerGlobal.GetElapsed_ms();
    const auto oxrmp_wall_start = OXRMP_WallClock::now();""", "unscaled actual frame budget")
    data = replace(data, """    if (frameTime < updateDelta)
        Sleep(updateDelta - frameTime);""", """    if (oxrmp_background_frame(*this))
    {
        // Keep roughly 60+ independent owner frames/second when the
        // machine permits. Do not tie the network or simulation to the
        // lower background presentation cadence or accelerated game time.
        const u32 budget = updateDelta > 16u ? updateDelta : 16u;
        const auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
            OXRMP_WallClock::now() - oxrmp_wall_start).count();
        if (elapsed >= 0 && static_cast<u64>(elapsed) < budget)
            Sleep(budget - static_cast<u32>(elapsed));
    }
    else if (frameTime < updateDelta)
        Sleep(updateDelta - frameTime);""", "cooperative background update budget, never below configured lower FPS limit")
    data = replace(data, "u32 app_inactive_time_start = 0;\n\nvoid CRenderDevice::FrameMove()", """u32 app_inactive_time_start = 0;

bool CRenderDevice::OXRMP_CoopBackground() const noexcept
{
    return this == &Device && oxrmp_coop_background;
}

void CRenderDevice::OXRMP_SetCoopBackground(bool enabled)
{
    if (this != &Device || oxrmp_coop_background == enabled)
        return;
    oxrmp_coop_background = enabled;
    oxrmp_coop_presentation_required = true; // conservative until exact owner/peer observation
    oxrmp_next_presentation = {};
    b_is_Active = b_is_InFocus || enabled || psDeviceFlags.test(rsAlwaysActive);
    if (!enabled && !b_is_InFocus)
        app_inactive_time_start = TimerMM.GetElapsed_ms(); // stock inactive interval begins now
    if (TaskScheduler)
        TaskScheduler->Pause(!b_is_InFocus && !enabled);
}

void CRenderDevice::OXRMP_RequireCoopPresentation(bool required)
{
    if (!OXRMP_CoopBackground() || oxrmp_coop_presentation_required == required)
        return;
    oxrmp_coop_presentation_required = required;
    oxrmp_next_presentation = {}; // immediate real scene frame on new guest
}

void CRenderDevice::FrameMove()""", "owner-thread activation, worker scheduling and stock lifetime restoration")
    data = replace(data, """    if (!GEnv.isDedicatedServer && activated)
        pInput->GrabInput(true);""", """    if (OXRMP_CoopBackground() && window != m_sdlWnd)
        return; // a secondary/editor platform window does not own game input
    if (window == m_sdlWnd && OXRMP_CoopBackground() && m_sdlWnd)
    {
        // SHOWN/RESTORED/MAXIMIZED are not evidence of input focus: in a
        // multi-window playtest another game may still own the keyboard.
        const auto flags = SDL_GetWindowFlags(m_sdlWnd);
        activated = (flags & SDL_WINDOW_INPUT_FOCUS) && !(flags & (SDL_WINDOW_HIDDEN | SDL_WINDOW_MINIMIZED));
    }
    if (!GEnv.isDedicatedServer && activated)
        pInput->GrabInput(true);""", "actual SDL main-window input focus for cooperative mode")
    data = replace(data, "b_is_Active = activated || psDeviceFlags.test(rsAlwaysActive);",
                   "b_is_Active = activated || OXRMP_CoopBackground() || psDeviceFlags.test(rsAlwaysActive);", "keep owner active without stealing focus")
    data = replace(data, "            app_inactive_time += TimerMM.GetElapsed_ms() - app_inactive_time_start;", """            // A live background cooperative world has not paused its
            // continual clock; subtracting elapsed Alt-Tab time would roll
            // that clock backwards when the host regains focus.
            if (!OXRMP_CoopBackground())
                app_inactive_time += TimerMM.GetElapsed_ms() - app_inactive_time_start;
            oxrmp_next_presentation = {};""", "don't rewind continual time after live background simulation")
    data = replace(data, "            TaskScheduler->Pause(true);", """            // rsAlwaysActive alone did not keep stock workers running:
            // all workers waited while the active owner executed MT tasks.
            TaskScheduler->Pause(!OXRMP_CoopBackground());
            oxrmp_next_presentation = {};""", "keep worker pool available for live co-op on loss of focus")
    out[path] = data
    path = game / "GamePersistent.cpp"
    data = replace(source(path), "    if (psDeviceFlags.test(rsAlwaysActive))\n        return;", """    if (Device.OXRMP_CoopBackground())
    {
        // The exact earlier stock deactivation alone owns a focus pause.
        // On acquiring co-op while inactive (or regaining focus), replay
        // the original inverse below exactly once. bRestorePause still
        // protects a pre-existing intentional single-player pause.
        if (bEntryFlag)
            return;
    }
    else if (psDeviceFlags.test(rsAlwaysActive))
        return;""", "release only actual stock focus pause, never arbitrary game pause in cooperative lifetime")
    data = replace(data, "    if (!bEntryFlag || psDeviceFlags.test(rsAlwaysActive))",
                   "    if (!bEntryFlag || psDeviceFlags.test(rsAlwaysActive) || Device.OXRMP_CoopBackground())", "don't pause canonical world on focus loss")
    out[path] = data
    return out
