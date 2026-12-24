"""Compile the actual opt-in viewer and generated renderer seams against spies.

This checks frame/close ownership and task joins including skipped GPU frames.
It is NOT a native graphics-device or Windows/retail asset test.
"""
from pathlib import Path
import tempfile, subprocess, sys
root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/'tools'))
engine=Path(sys.argv[1])
from patch_spectator_render import renderer_edits

def compile_run(src):
    with tempfile.TemporaryDirectory() as d:
        p=Path(d)/'t.cpp';p.write_text(src)
        exe=Path(d)/'t'
        subprocess.run(['c++','-std=c++17','-Wall','-Wextra','-Werror','-fsanitize=undefined',str(p),'-o',str(exe)],check=True)
        subprocess.run([str(exe)],check=True)

def cut(data,start,end):
    return data[data.index(start):data.index(end,data.index(start))]

with tempfile.TemporaryDirectory() as td:
    files=['r2.cpp','r2.h','r2_R_calculate.cpp']
    paths=[f'src/Layers/xrRender_R2/{f}' for f in files]+['src/Layers/xrRender/DetailManager.h','src/Layers/xrRender/DetailManager.cpp']
    for path in paths:
        p=Path(td)/path;p.parent.mkdir(parents=True,exist_ok=True)
        p.write_bytes(subprocess.check_output(['git','-C',str(engine),'show','HEAD:'+path]))
    produced=renderer_edits(Path(td))
    lookup=lambda name:next(x.decode() for p,x in produced.items() if p.name==name)
    r=lookup('r2.cpp')
    exports=cut(r,'CRender RImplementation;','//////////////////////////////////////////////////////////////////////////')
    frames=cut(r,'void CRender::OXRMP_SpectatorDrain()','void CRender::OnFrame()')
    detail=cut(lookup('DetailManager.cpp'),'void CDetailManager::OXRMP_FinishCalc()','void CDetailManager::DispatchMTCalc()')
    calc=cut(lookup('r2_R_calculate.cpp'),'    extern bool oxrmp_spectator_sync;','    // Main calc')
    assert 'if (!oxrmp_spectator_sync) TaskScheduler->Wait(*ProcessHOMTask);' in calc

compile_run(r'''
#include <cassert>
#define ZoneScoped
#define XR_EXPORT
#define FRUSTUM_P_LRTB 1
#define FRUSTUM_P_FAR 2
#define RENDER 4
#define R_R2 2
struct Task { bool active=false; };
struct Scheduler { int waits=0;void Wait(Task& t){++waits;t.active=false;} } scheduler,*TaskScheduler=&scheduler;
struct CDetailManager{Task task;Task* m_calc_task=nullptr;void OXRMP_FinishCalc();void DispatchMTCalc(){assert(!task.active);task.active=true;m_calc_task=&task;}};
struct HOMSvc{Task task;Task& DispatchMTRender(){assert(!task.active);task.active=true;return task;}};
struct IRender{};
struct Persistent{bool menu=false;bool MainMenuActiveOrLevelNotExist(){return menu;}} persistent,*g_pGamePersistent=&persistent;
struct DeviceSvc{int mFullTransform{};} Device;
struct Frustum{void CreateFromMatrix(int,int){}};
struct Phase{bool active=false;void sync(){active=false;}};
struct CRender:IRender {
    Frustum ViewBase;HOMSvc HOM;Task* ProcessHOMTask=nullptr;CDetailManager details,*Details=&details;
    Phase r_main,r_sun,r_sun_old,r_rain;
    void OnCameraUpdated();void OXRMP_SpectatorDrain();
};
struct Env{IRender* Render=nullptr;}GEnv;
'''+exports+frames+detail+r'''
int main(){
    CRender& r=RImplementation;IRender rejected;GEnv.Render=&r;
    assert(!oxrmp_spectator_renderer_v1(&rejected,1));assert(!oxrmp_spectator_renderer_v1(&r,999));
    assert(!oxrmp_spectator_renderer_v1(&r,3));assert(oxrmp_spectator_renderer_v1(&r,0));
    // Default async path still used.
    r.OnCameraUpdated();assert(r.ProcessHOMTask && r.HOM.task.active && r.details.task.active);
    scheduler.Wait(*r.ProcessHOMTask);r.details.OXRMP_FinishCalc();
    assert(oxrmp_spectator_renderer_v1(&r,1));
    for(int skipped=0;skipped<30;skipped++){
        r.OnCameraUpdated(); // simulated skipped Device.DoRender, no Calculate
        assert(!r.HOM.task.active&&!r.details.task.active&&!r.ProcessHOMTask&&!r.details.m_calc_task);
    }
    // A renderer early exit after Calculate cannot leave graph work past a close.
    r.r_main.active=r.r_sun.active=r.r_sun_old.active=r.r_rain.active=true;
    assert(oxrmp_spectator_renderer_v1(&r,3));
    assert(!r.r_main.active&&!r.r_sun.active&&!r.r_sun_old.active&&!r.r_rain.active);
    assert(oxrmp_spectator_renderer_v1(&r,2));r.OnCameraUpdated();assert(r.HOM.task.active&&r.details.task.active);
}
''')

actual=(root/'adapters/openxray16/static_surface_native.inc').read_text()
viewer=cut(actual,'using Clock=','std::unique_ptr<Viewer>')
compile_run(r'''
#include <cassert>
#include <chrono>
#include <memory>
#include <string>
#include <vector>
#include <cstdint>
#include <utility>
using u32=std::uint32_t;
constexpr int REG_PRIORITY_NORMAL=100,SDL_SCANCODE_ESCAPE=41,kQUIT=9;
constexpr bool FALSE=false;
int GetBindedAction(int k){return k;}
void Msg(const char*){}
struct pureFrame {virtual void OnFrame()=0;};
struct pureRender{virtual void OnRender()=0;};
struct ControllerAxisState{};
struct IInputReceiver;
struct Input{
    IInputReceiver* current=nullptr;IInputReceiver* CurrentIR(){return current;}
} input,*pInput=&input;
struct IInputReceiver{virtual void IR_OnKeyboardPress(int){};virtual void IR_OnControllerPress(int,const ControllerAxisState&){};void IR_Capture(){pInput->current=this;}void IR_Release(){assert(pInput->current==this);pInput->current=nullptr;}};
template<class T>struct Registry{T* owner=nullptr;void Add(T* o,int){assert(!owner);owner=o;}void Remove(T* o){assert(owner==o);owner=nullptr;}};
struct DeviceSvc{bool b_is_Ready=true;unsigned dwPrecacheFrame=0,dwFrame=1;Registry<pureFrame> seqFrame;Registry<pureRender> seqRender;}Device;
struct Loading{bool IsActive(){return false;}}load_screen_renderer;
struct EnvWeather {std::vector<int> frames{1,2};std::vector<int>* CurrentWeather=&frames;bool eff_Rain=true,eff_LensFlare=true,eff_Thunderbolt=true;void OnFrame(){}};
struct Spatial{void update(){}};
struct Persistent{EnvWeather e;Spatial SpatialSpace,SpatialSpacePhysic;EnvWeather& Environment(){return e;}void ShowLoadingScreen(bool){}};
Persistent persistent,*g_pGamePersistent=&persistent;
bool caps=true,asset=true,live=true,camera=true,valid=true;
bool mesh=false,lease=false;
struct Renderer{unsigned renders=0;void DeferredLoad(bool){}void ResourcesDeferredUpload(){}void BeforeWorldRender(){}void Calculate(){}void Render(){++renders;}void AfterWorldRender(){}};
Renderer renderer;
struct GEnvSvc{Renderer* Render=&renderer;}GEnv;
struct RendererLease{bool acquire(){lease=caps;return caps;}bool live(){return lease;}bool finish_render(){return lease;}void clear(){assert(!mesh);lease=false;}};
struct Events{bool dis=false;std::string PeekName;bool Peek(const char*s){return dis&&std::string(s)=="KERNEL:disconnect";}void Defer(const char*s,u32=0){if(std::string(s)=="KERNEL:disconnect")dis=true;}};struct {Events Event;} Engine;
using u64=std::uint64_t;
std::uintptr_t xr_strdup(const char*){return 0;}
struct CLevel{};
struct Endpoint{};
namespace bootstrap{struct Offer{};}
struct Ticket{template<class V>bool visit(V visitor){if(!live)return false;visitor(Endpoint{},bootstrap::Offer{});return true;}int world(){return 1;}};
struct World{bool current(int,CLevel*){return asset;}};
struct Pending{std::unique_ptr<Ticket> link;World world;};
bool level_matches(CLevel&,const Pending&){return valid;}
bool verified(CLevel&,const Pending&){return valid&&live&&asset;}
namespace remote_npc_display{struct Scene{bool apply_camera(const Endpoint&,const bootstrap::Offer&){return camera;}void update(const Endpoint&,const bootstrap::Offer&){assert(lease&&camera);mesh=true;}void clear(){mesh=false;}};}
enum class Outcome{spectator_closed,spectator_unavailable};Outcome outcome=Outcome::spectator_unavailable;
struct Font{void SetColor(unsigned){}void Out(int,int,const char*){}};
struct Fonts{::Font f;::Font* pFontLetterica18Russian=&f;};
struct UIMock{Fonts fonts;Fonts& Font(){return fonts;}void RenderFont(){};}ui;
UIMock& UI(){return ui;}
'''+viewer+r'''
int main(){
 CLevel level;
 auto start=[&](){return std::make_unique<Viewer>(level,Pending{std::make_unique<Ticket>(),{}});};
 caps=false;{auto v=start();assert(!v->open()&&!Device.seqFrame.owner&&!pInput->current&&!mesh);}caps=true;
 camera=false;{auto v=start();assert(!v->open()&&!Device.seqFrame.owner&&!pInput->current&&!mesh);}camera=true;
 {auto v=start();assert(v->open()&&pInput->current==v.get());
  v->OnRender();assert(renderer.renders==0); // no native frame yet
  v->OnFrame();v->OnRender();assert(renderer.renders==1);
  Device.dwFrame++;v->OnRender();assert(renderer.renders==1); // never display a stale frame
  live=false;v->OnFrame();assert(Engine.Event.dis&&!mesh);v->OnRender();assert(renderer.renders==1);
 }
 assert(!lease&&!Device.seqFrame.owner&&!Device.seqRender.owner&&!pInput->current&&outcome==Outcome::spectator_closed);
 Engine.Event.dis=false;disconnect_requested=false;live=true;
 {auto v=start();assert(v->open());v->OnFrame();v->IR_OnKeyboardPress(SDL_SCANCODE_ESCAPE);
  assert(!mesh&&Engine.Event.dis);v->OnRender();assert(renderer.renders==1);}
 assert(!lease&&!Device.seqFrame.owner&&!Device.seqRender.owner&&!pInput->current);
}
''')
print('PINNED_SPECTATOR_FRAME_AND_RENDER_TASK_LIFETIME_OK')
