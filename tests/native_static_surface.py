"""Compile the actual pinned static resource sequence without a CoP installation.
Mock only engine services; this checks boundaries/order, not a loaded retail map.
"""
from pathlib import Path
import subprocess, sys, tempfile
sys.dont_write_bytecode=True
root=Path(__file__).resolve().parents[1];sys.path.insert(0,str(root/'tools'))
from patch_static_surface import resource_inc
engine=Path(sys.argv[1]); resource=resource_inc(engine)
src=r'''
#include <cassert>
#include <string>
#include <cstring>
#include <vector>
#include "static_surface_layout.hpp"
using oxrmp::static_surface::retail_cform;
constexpr int fsL_SHADERS=2,fsL_VISUALS=3,fsL_SECTORS=4;
static bool has_geom=true;
static std::vector<unsigned char> form(36+4*12+2*16,0);
void put(size_t off,unsigned val){std::memcpy(form.data()+off,&val,4);}
using u32=unsigned;using string_path=char[256];struct hdrLEVEL{unsigned XRLC_version;};
constexpr int fsL_HEADER=1,XRCL_PRODUCTION_VERSION=14;static std::vector<std::string> calls;
#define ZoneScoped
#define R_ASSERT2(a,b) assert(a)
#define DEBUG_INFO 0
struct xrDebug{static void Fatal(int,const char*,const char*){assert(false);}};
struct CInifile{explicit CInifile(const char*){calls.push_back("ltx");}};
template<class T,class... A>T* xr_new(A...a){return new T(a...);}
static bool has_ltx=true,has_stream=true;static unsigned version=14;
static unsigned chunk_size=sizeof(hdrLEVEL);
struct IReader{unsigned find_chunk(int id){if(id!=fsL_HEADER)return has_geom?12:0;calls.push_back("hdr");return chunk_size;}
const void* pointer()const{return form.data();}size_t length()const{return form.size();}void r(hdrLEVEL* h,size_t){h->XRLC_version=version;}};
struct FSsvc{IReader stream,form_reader;bool exist(char*,const char*,const char*){return has_ltx;}IReader* r_open(const char*,const char* n){if(std::string(n)=="level.cform")return &form_reader;calls.push_back("stream");return has_stream?&stream:nullptr;}void r_close(IReader*&s){if(s==&form_reader){s=nullptr;return;}assert(s==&stream);s=nullptr;calls.push_back("close");}}FS;
struct Spatial{void initialize(int){calls.push_back("spatial");}};
struct Persistent{Spatial SpatialSpace,SpatialSpacePhysic;void Level_Set(u32){calls.push_back("select");}void LoadTitle(const char*){}}persistent,*g_pGamePersistent=&persistent;
struct RenderSvc{void level_Load(IReader* r){assert(r==&FS.stream);calls.push_back("gpu");}}renderer;
struct Env{RenderSvc* Render=&renderer;}GEnv;
struct CObjectSpace{void Load(IReader* r,int,int,int,int){assert(r==&FS.form_reader);FS.r_close(r);calls.push_back("cform");}int GetBoundingVolume(){return 1;}};
struct CLevel{CObjectSpace ObjectSpace;CInifile* pLevel=nullptr;};
constexpr int build_callback=1,serialize_callback=2,deserialize_callback=3,remapping_materials_callback=4;
'''+resource.decode()+r'''
int main(){put(0,4);put(4,4);put(8,2);
 assert(retail_cform(form.data(),form.size()));assert(!retail_cform(form.data(),35));
 auto last=form.size();form.resize(last+1);assert(!retail_cform(form.data(),form.size()));form.resize(last);
 put(36+48,4);assert(!retail_cform(form.data(),form.size()));put(36+48,0);
 put(36,0x7f800000u);assert(!retail_cform(form.data(),form.size()));put(36,0);
 put(8,UINT32_MAX);assert(!retail_cform(form.data(),form.size()));put(8,2);
 CLevel level;assert(acquire_static(level,0));assert((calls==std::vector<std::string>{"select","ltx","stream","hdr","cform","spatial","spatial","gpu","close"}));delete level.pLevel;level.pLevel=nullptr;
 calls.clear();has_ltx=false;assert(!acquire_static(level,0)&&!level.pLevel);assert(calls==std::vector<std::string>{"select"});
 calls.clear();has_ltx=true;has_stream=false;assert(!acquire_static(level,0));assert((calls==std::vector<std::string>{"select","ltx","stream"}));delete level.pLevel;level.pLevel=nullptr;
 calls.clear();has_stream=true;version=0;assert(!acquire_static(level,0));assert((calls==std::vector<std::string>{"select","ltx","stream","hdr","close"}));delete level.pLevel;level.pLevel=nullptr;
 calls.clear();chunk_size=999;assert(!acquire_static(level,0));assert((calls==std::vector<std::string>{"select","ltx","stream","hdr","close"}));delete level.pLevel;level.pLevel=nullptr;
 chunk_size=sizeof(hdrLEVEL);version=14;has_geom=false;calls.clear();assert(!acquire_static(level,0));assert((calls==std::vector<std::string>{"select","ltx","stream","hdr","close"}));delete level.pLevel;level.pLevel=nullptr;
 has_geom=true;put(0,0);calls.clear();assert(!acquire_static(level,0));assert((calls==std::vector<std::string>{"select","ltx","stream","hdr","close"}));delete level.pLevel;
}
'''
with tempfile.TemporaryDirectory() as td:
 p=Path(td)/'test.cpp';p.write_text(src);exe=p.with_suffix('');subprocess.run(['c++','-std=c++17','-Wall','-Wextra','-Werror','-fsanitize=undefined','-I'+str(root/'adapters/openxray16'),str(p),'-o',str(exe)],check=True);subprocess.run([str(exe)],check=True)
print('PINNED_STATIC_MAP_GEOMETRY_COLLISION_RENDER_NO_OBJECTS_READY_AI_INPUT_OK')
