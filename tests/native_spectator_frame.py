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
        subprocess.run(['c++','-std=c++17','-Wall','-Wextra','-Werror','-fsanitize=undefined','-I'+str(root/'adapters/openxray16'),'-I'+str(root/'core/include'),str(p),'-o',str(exe)],check=True)
        subprocess.run([str(exe)],check=True)

def cut(data,start,end):
    return data[data.index(start):data.index(end,data.index(start))]

with tempfile.TemporaryDirectory() as td:
    files=['r2.cpp','r2.h','r2_R_calculate.cpp','r2_R_render.cpp']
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
    calc=cut(lookup('r2_R_calculate.cpp'),'    if (!oxrmp_spectator_sync) TaskScheduler->Wait(*ProcessHOMTask);','    // Main calc')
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
    scheduler.Wait(*r.ProcessHOMTask);r.details.OXRMP_FinishCalc();
    assert(oxrmp_spectator_renderer_v2(&r,1)&&!oxrmp_spectator_camera_allowed);
    const int count=scheduler.waits;
    r.OnCameraUpdated();assert(scheduler.waits==count&&!r.HOM.task.active&&!r.details.task.active);
    assert(oxrmp_spectator_renderer_v2(&r,5));r.OnCameraUpdated();assert(scheduler.waits==count+2);
    assert(oxrmp_spectator_renderer_v2(&r,4));r.OnCameraUpdated();assert(scheduler.waits==count+2);
    assert(oxrmp_spectator_renderer_v2(&r,2)&&oxrmp_spectator_camera_allowed&&!oxrmp_spectator_sync);
}
''')

actual=(root/'adapters/openxray16/static_surface_native.inc').read_text()
viewer=cut(actual,'using Clock=','std::unique_ptr<Viewer>').replace('using Clock=std::chrono::steady_clock;','using Clock=TestClock;')
compile_run(r'''
#include <cassert>
#include <chrono>
#include <memory>
#include <string>
#include <vector>
#include <cstdint>
#include <utility>
#include "observer_view_input.hpp"
#include "observer_action_panel.hpp"
namespace companion_input=oxrmp::companion_input;
namespace observer_control=oxrmp::observer_control;
using oxrmp::static_surface::ObserverInput;
using oxrmp::static_surface::ActionPanel;
using oxrmp::static_surface::ActionView;
using oxrmp::static_surface::PairingPhase;
namespace observer_action=oxrmp::observer_action;
struct TestClock{using time_point=std::chrono::steady_clock::time_point;static time_point at;static time_point now(){return at;}};TestClock::time_point TestClock::at{};
using u32=std::uint32_t;
constexpr int REG_PRIORITY_NORMAL=100,SDL_SCANCODE_ESCAPE=41,kQUIT=9,SDL_SCANCODE_W=1,SDL_SCANCODE_S=2,SDL_SCANCODE_A=3,SDL_SCANCODE_D=4,SDL_SCANCODE_P=5,SDL_SCANCODE_E=6,SDL_SCANCODE_I=7,SDL_SCANCODE_G=8,SDL_SCANCODE_F=9,SDL_SCANCODE_J=10,SDL_SCANCODE_UP=11;
constexpr bool FALSE=false;
int GetBindedAction(int k){return k;}
void Msg(const char*){}
struct pureFrame {virtual void OnFrame()=0;};
struct pureRender{virtual void OnRender()=0;};
struct ControllerAxisState{};
struct IInputReceiver;
struct Input{
    IInputReceiver* current=nullptr;IInputReceiver* CurrentIR(){return current;}bool grabbed=false;bool InputIsGrabbed(){return grabbed;}void GrabInput(bool g){grabbed=g;}
} input,*pInput=&input;
struct IInputReceiver{virtual void IR_OnKeyboardPress(int){};virtual void IR_OnKeyboardRelease(int){};virtual void IR_OnMouseMove(int,int){};
    virtual void IR_OnActivate(){};virtual void IR_OnDeactivate(){};virtual void IR_OnControllerPress(int,const ControllerAxisState&){};
    void IR_Capture(){pInput->current=this;IR_OnActivate();}void IR_Release(){assert(pInput->current==this);IR_OnDeactivate();pInput->current=nullptr;}};
template<class T>struct Registry{T* owner=nullptr;void Add(T* o,int){assert(!owner);owner=o;}void Remove(T* o){assert(owner==o);owner=nullptr;}};
constexpr int rsClearBB=1;struct Flags{bool enabled=false;bool test(int){return enabled;}void set(int,bool v){enabled=v;}}psDeviceFlags;
struct DeviceSvc{bool b_is_Ready=true;unsigned dwPrecacheFrame=0,dwFrame=1,clears=0;void Clear(){assert(psDeviceFlags.enabled);++clears;}Registry<pureFrame> seqFrame;Registry<pureRender> seqRender;}Device;
struct Loading{bool IsActive(){return false;}}load_screen_renderer;
struct EnvWeather {std::vector<int> frames{1,2};std::vector<int>* CurrentWeather=&frames;bool eff_Rain=true,eff_LensFlare=true,eff_Thunderbolt=true;void OnFrame(){}};
struct Spatial{void update(){}};
struct Persistent{EnvWeather e;Spatial SpatialSpace,SpatialSpacePhysic;EnvWeather& Environment(){return e;}void ShowLoadingScreen(bool){}};
Persistent persistent,*g_pGamePersistent=&persistent;
bool caps=true,asset=true,live=true,camera=true,valid=true;
bool mesh=false,lease=false,controlled=false,allowed=true,body_available=false,requested=false;
bool rendering=false,drain_failure=false,drained=false;
bool g_bRendering=false; // stock Device::RenderBegin/End guard
bool native_actor_requested(){return false;}
bool control_requested(){return controlled;}
bool actions_opt=false,pair_requested=false,paired=false,pair_revoked=false;
bool actions_requested(){return controlled&&actions_opt;}
unsigned pairing_requests=0,action_requests=0;
observer_action::Kind last_action{};
std::optional<observer_action::Receipt> host_receipt;
std::vector<std::string> displayed;
bool shows(const char* part){for(const auto& line:displayed)if(line.find(part)!=std::string::npos)return true;return false;}
observer_control::View host_body{{{10,20,30},17990,1000},0,1,71};
companion_input::Move last_input{};
unsigned sends=0;
struct Renderer{unsigned renders=0;void DeferredLoad(bool){}void ResourcesDeferredUpload(){}void BeforeWorldRender(){}void Calculate(){}void Render(){assert(allowed);++renders;}void AfterWorldRender(){}};
Renderer renderer;
struct GEnvSvc{Renderer* Render=&renderer;}GEnv;
struct RendererLease{bool acquire(){lease=caps;allowed=!controlled;return caps;}bool live(){return lease;}bool camera_ready(bool ready){allowed=ready;return lease;}bool finish_render(){drained=lease&&!(rendering&&drain_failure);return drained;}void clear(){assert(!mesh);lease=false;}};
struct Events{bool dis=false;std::string PeekName;bool Peek(const char*s){return dis&&std::string(s)=="KERNEL:disconnect";}void Defer(const char*s,u32=0){if(std::string(s)=="KERNEL:disconnect")dis=true;}};struct {Events Event;} Engine;
using u64=std::uint64_t;
std::uintptr_t xr_strdup(const char*){return 0;}
struct CLevel{};
namespace bootstrap{struct Offer{};}
struct Endpoint{std::optional<observer_control::View> observer_control_view(const bootstrap::Offer&)const{return body_available?std::optional<observer_control::View>(host_body):std::nullopt;}};
struct Ticket{
    bool native_actor_capable(){return false;}bool control_capable(){return controlled;}bool request_observer_control(){requested=controlled&&live;return requested;}
    bool send_observer_control(const companion_input::Move& m,std::uint64_t grant){
        if(!requested||!body_available||!live||grant!=host_body.grant_serial)return false;
        assert(companion_input::valid(m));last_input=m;++sends;return true;
    }
    ActionView action_view(std::uint64_t grant){
        if(!actions_opt||grant!=host_body.grant_serial)return {};
        if(pair_revoked)return {PairingPhase::revoked,{}};
        return {paired?PairingPhase::paired:pair_requested?PairingPhase::requested:PairingPhase::unpaired,
            paired?host_receipt:std::nullopt};
    }
    bool request_observer_pairing(std::uint64_t grant){
        if(!actions_opt||grant!=host_body.grant_serial||pair_requested)return false;
        pair_requested=true;++pairing_requests;return true;
    }
    bool send_observer_action(observer_action::Kind kind,std::uint64_t grant){
        if(!actions_opt||!paired||pair_revoked||grant!=host_body.grant_serial)return false;
        last_action=kind;++action_requests;return true;
    }
    template<class V>bool visit(V visitor){if(!live)return false;visitor(Endpoint{},bootstrap::Offer{});return true;}int world(){return 1;}
};
struct World{bool current(int,CLevel*){return asset;}};
struct Pending{std::unique_ptr<Ticket> link;World world;};
bool level_matches(CLevel&,const Pending&){return valid;}
bool verified(CLevel&,const Pending&){return valid&&live&&asset;}
namespace remote_npc_display{struct Scene{bool apply_camera(const Endpoint&,const bootstrap::Offer&){return camera&&!controlled;}bool apply_observer_camera(const Endpoint&,const bootstrap::Offer&){return controlled&&body_available;}void update(const Endpoint&,const bootstrap::Offer&){assert(lease&&(controlled?body_available:camera));mesh=true;}void clear(){assert(!g_bRendering && "native RenderableBase inverse cannot run during RenderBegin/End");if(mesh)assert(drained && "model inverse must follow actual renderer drain");mesh=false;}};}
namespace observer_journal_display{struct View{
    bool shown=false;
    void update(const Endpoint&,const bootstrap::Offer&){}
    bool visible()const{return shown;}
    bool key(int key){if(key==SDL_SCANCODE_J){shown=!shown;return true;}if(key==SDL_SCANCODE_ESCAPE&&shown){shown=false;return true;}return shown&&key==SDL_SCANCODE_UP;}
    void draw(){}
    void clear(){shown=false;}
};}
namespace observer_action_display{void draw(const ActionPanel& p){displayed=p.lines(false);}}
enum class Outcome{spectator_closed,spectator_unavailable,control_closed,control_unavailable};Outcome outcome=Outcome::spectator_unavailable;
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
 // Stock Device keeps g_bRendering true until after Viewer::OnRender.
 // Force the actual renderer-finish failure branch; close may revoke now,
 // but must not destroy the live renderable before the outer owner cleanup.
 {auto v=start();assert(v->open());v->OnFrame();assert(mesh);
  const auto before=renderer.renders;
  rendering=g_bRendering=true;drain_failure=true;v->OnRender();
  assert(Engine.Event.dis&&mesh&&renderer.renders==before+1);
  v->OnRender();assert(renderer.renders==before+1); // closing is never rendered again
  rendering=g_bRendering=false;drain_failure=false;
  v.reset();assert(!mesh&&drained&&!lease&&!Device.seqRender.owner&&!Device.seqFrame.owner);
 }
 Engine.Event.dis=false;disconnect_requested=false;renderer.renders=0;

 {auto v=start();assert(v->open()&&pInput->current==v.get());
  v->OnRender();assert(renderer.renders==0); // no native frame yet
  v->OnFrame();v->OnRender();assert(renderer.renders==1);
  Device.dwFrame++;v->OnRender();assert(renderer.renders==1); // never display a stale frame
  live=false;v->OnFrame();assert(Engine.Event.dis&&mesh);v->OnRender();assert(renderer.renders==1);
 }
 assert(!lease&&!Device.seqFrame.owner&&!Device.seqRender.owner&&!pInput->current&&outcome==Outcome::spectator_closed);
 Engine.Event.dis=false;disconnect_requested=false;live=true;
 {auto v=start();assert(v->open());v->OnFrame();v->IR_OnKeyboardPress(SDL_SCANCODE_ESCAPE);
  assert(mesh&&Engine.Event.dis);v->OnRender();assert(renderer.renders==1);}
 assert(!lease&&!Device.seqFrame.owner&&!Device.seqRender.owner&&!pInput->current);
 // Explicit controlled body only after native resources (no host camera fallback).
 Engine.Event.dis=false;disconnect_requested=false;controlled=true;camera=false;requested=false;
 {auto v=start();assert(v->open()&&requested&&input.grabbed);
  v->OnFrame();v->OnRender();assert(Device.clears==1&&renderer.renders==1&&!allowed&&!sends);
  TestClock::at+=std::chrono::seconds(7);Device.dwFrame++;v->OnFrame();
  assert(Engine.Event.dis&&!mesh&&!sends);v->OnRender();assert(renderer.renders==1);}
 assert(!lease&&!input.grabbed&&outcome==Outcome::control_unavailable);
 Engine.Event.dis=false;disconnect_requested=false;body_available=true;
 {auto v=start();assert(v->open());
  v->OnFrame();v->OnRender();assert(allowed&&renderer.renders==2&&sends==1&&!last_input.forward);
  v->IR_OnKeyboardPress(SDL_SCANCODE_W);v->IR_OnKeyboardPress(SDL_SCANCODE_D);v->IR_OnMouseMove(40,-20);
  TestClock::at+=std::chrono::milliseconds(34);Device.dwFrame++;v->OnFrame();v->OnRender();
  assert(renderer.renders==3&&last_input.forward==70&&last_input.side==70&&last_input.yaw<0&&last_input.pitch==240);
  assert(host_body.body.position[0]==10&&host_body.body.yaw==17990&&host_body.pitch==0); // wishes did not alter host proof
  // Opening the exact journal neutralizes held wishes and traps all game
  // keys. Esc closes only the journal and doesn't disconnect or replay W/D.
  v->IR_OnKeyboardPress(SDL_SCANCODE_J);v->IR_OnKeyboardRelease(SDL_SCANCODE_J);
  v->IR_OnKeyboardPress(SDL_SCANCODE_UP);v->IR_OnKeyboardPress(SDL_SCANCODE_W);v->IR_OnMouseMove(40,-20);
  TestClock::at+=std::chrono::milliseconds(34);Device.dwFrame++;v->OnFrame();
  assert(!last_input.forward&&!last_input.side&&!Engine.Event.dis);
  v->IR_OnKeyboardPress(SDL_SCANCODE_ESCAPE);assert(!Engine.Event.dis);
  TestClock::at+=std::chrono::milliseconds(34);Device.dwFrame++;v->OnFrame();
  assert(!last_input.forward&&!last_input.side);
  v->IR_OnDeactivate();TestClock::at+=std::chrono::milliseconds(34);Device.dwFrame++;v->OnFrame();
  assert(!last_input.forward&&!last_input.side); // input loss sends neutral
  const auto prev=sends;host_body.grant_serial++;
  Device.dwFrame++;v->OnFrame();v->OnRender();assert(Engine.Event.dis&&!allowed&&mesh&&sends==prev&&renderer.renders==3);
 }
 assert(!lease&&!input.grabbed&&outcome==Outcome::control_closed&&!Device.seqFrame.owner&&!Device.seqRender.owner);
 // Interaction keys in the real Viewer owner: pairing is explicit and
 // key edges are never replayed. A host receipt alone updates inventory.
 Engine.Event.dis=false;disconnect_requested=false;actions_opt=true;paired=false;pair_requested=false;
 host_body.grant_serial++;host_receipt.reset();
 using Kind=observer_action::Kind;using Result=observer_action::Result;
 {auto v=start();assert(v->open());
  auto step=[&](){TestClock::at+=std::chrono::milliseconds(34);Device.dwFrame++;v->OnFrame();v->OnRender();};
  auto tap=[&](int key){v->IR_OnKeyboardPress(key);v->IR_OnKeyboardRelease(key);step();};
  step();assert(shows("P: request")&&!pairing_requests&&!action_requests);
  tap(SDL_SCANCODE_E);tap(SDL_SCANCODE_G);assert(!action_requests&&!pairing_requests);
  tap(SDL_SCANCODE_P);tap(SDL_SCANCODE_P);tap(SDL_SCANCODE_I);assert(pairing_requests==1&&!action_requests);
  paired=true;step();assert(shows("I: inventory"));
  tap(SDL_SCANCODE_G);assert(!action_requests&&shows("refresh count"));
  v->IR_OnKeyboardPress(SDL_SCANCODE_I);step();assert(action_requests==1&&last_action==Kind::inspect&&shows("Awaiting host result"));
  v->IR_OnKeyboardPress(SDL_SCANCODE_I);step();assert(action_requests==1); // held autorepeat
  host_receipt=observer_action::Receipt{1,Kind::inspect,Result::inspected,1,true};step();
  assert(shows("result): 1"));v->IR_OnKeyboardRelease(SDL_SCANCODE_I);
  tap(SDL_SCANCODE_F);assert(action_requests==1);
  tap(SDL_SCANCODE_G);assert(action_requests==2&&last_action==Kind::drop_medkit&&!shows("result): 1")&&shows("Awaiting host result"));
  host_receipt=observer_action::Receipt{2,Kind::drop_medkit,Result::dropped,0,true};step();assert(shows("result): 0"));
  tap(SDL_SCANCODE_F);assert(action_requests==3&&last_action==Kind::pickup_medkit);
  host_receipt=observer_action::Receipt{3,Kind::pickup_medkit,Result::picked_up,1,true};step();assert(shows("result): 1"));
  tap(SDL_SCANCODE_E);assert(action_requests==4&&last_action==Kind::use_nearby);
  host_receipt=observer_action::Receipt{4,Kind::use_nearby,Result::talk_requested,0,false};step();
  assert(shows("Host confirmation needed")&&!shows("result): 1")); // not quest completion, not a local count
  tap(SDL_SCANCODE_G);assert(action_requests==4);
  paired=false;pair_revoked=true;step();assert(shows("Pairing unavailable or lost")&&!shows("result):"));
  tap(SDL_SCANCODE_E);assert(action_requests==4);
  // A queued key before a body/grant replacement must never run.
  v->IR_OnKeyboardPress(SDL_SCANCODE_I);host_body.grant_serial++;step();
  assert(Engine.Event.dis&&mesh&&action_requests==4);
 }
 assert(!lease&&!input.grabbed&&!Device.seqFrame.owner&&!Device.seqRender.owner);
 {
  // Actual panel timestamp/latch behavior independent of renderer callbacks.
  ActionPanel p;p.update({PairingPhase::paired,{}},TestClock::at);
  p.action_attempt(Kind::inspect,true,TestClock::at);
  p.update({PairingPhase::paired,{}},TestClock::at+std::chrono::seconds(6));
  assert(!p.can_submit()); // no retry of an indeterminate action
  p.update({PairingPhase::revoked,observer_action::Receipt{20,Kind::inspect,Result::inspected,1,true}},TestClock::at);
  assert(!p.can_submit()&&p.lines(false).size()==2);
 }


}
''')
print('PINNED_SPECTATOR_FRAME_AND_RENDER_TASK_LIFETIME_OK')
