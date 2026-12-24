#include "prepared_guest_view_contract.hpp"
#include <stdexcept>
#include <string>
#include <cmath>
#include <limits>
using namespace oxrmp;
namespace c=guest_actor::view_contract;
#define CHECK(x) do { if (!(x)) throw std::runtime_error(std::string("prepared view line ") + std::to_string(__LINE__) + ": " #x); } while(false)

int main(){
    const auto cfg=c::height_config("0.83",1.85f,.05f);
    CHECK(cfg&&std::abs(cfg->height-1.494f)<.00001f); // no 1.55 spectator fallback
    for(const char* x:{"","0","-0.1","nan","inf","1.001",".87stuff","0.87,1"})CHECK(!c::height_config(x,1.85f,.05f));
    CHECK(!c::height_config(".83",.04f,.05f));
    const native_guest_actor::View host{{17,3,{{100,200,-300},9000,750},3000,6,{44,71,2,7},{5,17},5},11,19};
    c::Bounds bounds{{-10,-10,-10},{10,10,10}};
    c::NativeSample sample{{1,2,-3},{1,0,0},{1,3.494f,-3},{.8660254f,.5f,0},{-.5f,.8660254f,0}};
    CHECK(c::verify_camera(host,*cfg,bounds,sample));
    auto wrong=sample;wrong.camera[1]=3.55f;CHECK(!c::verify_camera(host,*cfg,bounds,wrong));
    wrong=sample;wrong.foot[2]=0;CHECK(!c::verify_camera(host,*cfg,bounds,wrong));
    wrong=sample;wrong.direction[0]*=-1;CHECK(!c::verify_camera(host,*cfg,bounds,wrong));
    wrong=sample;wrong.top={0,1,0};CHECK(!c::verify_camera(host,*cfg,bounds,wrong));
    wrong=sample;wrong.camera[0]=std::numeric_limits<float>::quiet_NaN();CHECK(!c::verify_camera(host,*cfg,bounds,wrong));
    auto outside=bounds;outside.maximum[1]=3.4f;CHECK(!c::verify_camera(host,*cfg,outside,sample));
    auto stale=host;stale.sequence=0;CHECK(!c::verify_camera(stale,*cfg,bounds,sample));
    auto changed=host;changed.body.yaw=-9000;CHECK(!c::verify_camera(changed,*cfg,bounds,sample));
    CHECK(c::local_model("Actors/neutral/hero.ogf")=="actors\\neutral\\hero");
    CHECK(c::local_model("actors/../host").empty());CHECK(c::local_model("monsters/dog").empty());
    CHECK(c::local_model("actors/").empty());CHECK(c::local_model("").empty());
}
