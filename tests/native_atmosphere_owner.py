"""Exercise the actual native atmosphere owner with local descriptor spies.
The real pinned CEnvironment/renderer entry point compiles separately; this
is not a retail sky/GPU/physical emission test.
"""
from pathlib import Path
import subprocess, tempfile
root=Path(__file__).resolve().parents[1]
code=(root/'adapters/openxray16/native_atmosphere_display.hpp').read_text()
owner=code[code.index('namespace oxrmp::environment_native'):]
fixture=r'''
#include "oxrmp/native_atmosphere.hpp"
#include <iostream>
#include <stdexcept>
using namespace oxrmp;namespace ns=oxrmp::native_atmosphere;
#define CHECK(x) do{if(!(x))throw std::runtime_error(std::string("atmosphere owner line ")+std::to_string(__LINE__)+": " #x);}while(false)
struct CEnvironment{bool projected=false;int frames=0,host_frames=0;void OnFrame(){++frames;if(projected)++host_frames;}};
bool installed=true;
namespace oxrmp::environment_render{
struct Resources{bool live=false;};unsigned released=0;
void release(Resources& r){if(r.live)++released;r.live=false;}
struct Frame{CEnvironment& e;bool applied;
    Frame(CEnvironment& view,const EnvironmentState&,const EnvironmentView&,Resources& local):e(view),applied(installed){if(applied){local.live=true;e.projected=true;}}
    ~Frame(){e.projected=false;}
    bool active()const{return applied;}
};
}
'''+owner+r'''
int main()try{
    CEnvironment environment;environment_native::Atmosphere owner;
    const bootstrap::Token token{44,71,2,7};const native_guest_actor::View actor{{17,91,{{100,200,300},9000,750},0,3,token,{5,17},5},16,12};
    const ns::Scope scope{token,16,5,11,native_guest_actor::game_identity(actor)};
    EnvironmentState sky;sky.level=123;sky.revision=7;sky.cycle="clear";sky.effect="surge_day";sky.remaining_ms=1000;sky.frame_key={77,78};sky.shelter={ShelterPhase::target,{100,200,300}};
    auto sample=ns::presentation(std::make_shared<const ns::Frame>(ns::Frame{ns::Op::snapshot,scope,1,ns::Sample{sky,{}}}),0,actor);CHECK(sample);
    owner.frame(environment,sample);CHECK(environment.frames==1&&environment.host_frames==1&&!environment.projected&&owner.status().find("surge_day")!=std::string::npos&&owner.shelter()=="HOST SHELTER OBJECTIVE | 0 m");
    owner.frame(environment,sample);CHECK(environment.frames==2&&environment.host_frames==2&&environment_render::released==0);
    installed=false;owner.frame(environment,sample);CHECK(environment.frames==3&&environment.host_frames==2&&environment_render::released==1&&owner.status().find("UNAVAILABLE")!=std::string::npos&&owner.shelter()=="HOST SHELTER OBJECTIVE | 0 m");
    installed=true;owner.frame(environment,sample);CHECK(environment.frames==4&&environment.host_frames==3);
    owner.frame(environment,std::nullopt);CHECK(environment.frames==5&&environment.host_frames==3&&environment_render::released==2&&owner.shelter().empty());
    owner.frame(environment,sample);owner.clear();CHECK(environment.frames==6&&environment.host_frames==4&&environment_render::released==3&&owner.status().find("UNAVAILABLE")!=std::string::npos);
    auto spent=*sample;spent.timing.remaining_ms=0;owner.frame(environment,spent);
    CHECK(environment.frames==7&&environment.host_frames==4&&owner.status().find("UNAVAILABLE")!=std::string::npos&&owner.shelter()=="HOST SHELTER OBJECTIVE | 0 m");
    auto with_contact=*sample;with_contact.contact=ns::ContactState::inside;owner.frame(environment,with_contact);
    CHECK(environment.frames==8&&environment.host_frames==5&&owner.shelter()=="HOST SHELTER OBJECTIVE | 0 m | INSIDE MARKED AREA");
    owner.frame(environment,sample);CHECK(environment.frames==9&&owner.shelter()=="HOST SHELTER OBJECTIVE | 0 m");
    std::cout<<"NATIVE_ATMOSPHERE_OWNER_ONE_PASS_AND_RENDERER_INVERSE_OK\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
'''
with tempfile.TemporaryDirectory() as td:
    source=Path(td)/'owner.cpp';source.write_text(fixture);exe=Path(td)/'owner'
    subprocess.run(['c++','-std=c++17','-DNDEBUG','-Dnear=','-Dfar=','-Wall','-Wextra','-Werror','-fsanitize=undefined','-I'+str(root/'core/include'),str(source),'-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
