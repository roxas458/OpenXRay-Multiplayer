// Headless command capture around the same draw adapter used by pinned UIMap.cpp.
// Not a game screenshot: supplies a test map projector and records emitted geometry.
#include <cstdint>
#include <vector>
#include <algorithm>
#include <array>
#include <cmath>
#include <memory>
#include <string>
using u32=std::uint32_t;
struct Fvector2{float x,y;};
struct Frect{float x1,y1,x2,y2;};
struct MapName{const char* n;const char* c_str()const{return n;}};
struct CUICustomMap {
    const char* level="zaton";
    Frect area{0,0,100,100}, rect{0,0,100,100};
    bool rotation{};int projected{};
    ::MapName MapName(){return {level};}
    Frect WorkingArea(){return area;}
    void GetAbsolutePos(Fvector2& p){p={rect.x1,rect.y1};}
    void GetAbsoluteRect(Frect& r){r=rect;}
    Fvector2 ConvertRealToLocal(Fvector2 p,bool draw){++projected;if(!draw)return {-9999,-9999};return rotation?Fvector2{50+p.y,50-p.x}:Fvector2{50+p.x,50-p.y};}
};
constexpr float UI_BASE_WIDTH=1024,UI_BASE_HEIGHT=768;
struct {unsigned dwWidth=1024,dwHeight=768,dwFrame=1;} Device;
struct Data{int m_currentPointType{};float get_current_kx()const{return 1.f;}};
inline Data& UI(){static Data d;return d;}
struct IShader{bool active{};bool inited()const{return active;}void create(const char*){active=true;}};
using ui_shader=std::shared_ptr<IShader>;
struct IUIRender{enum{ptTriList};};
struct Render{unsigned batches{},capacity{},count{};bool over{};std::vector<std::array<float,2>> inner;std::uint32_t wanted{};
 void SetShader(IShader&){} void StartPrimitive(unsigned n,int,int){++batches;capacity=n;count=0;}
 void PushPoint(float x,float y,float,std::uint32_t color,int,int){if(color==wanted)inner.push_back({x,y});if(++count>capacity)over=true;}
 void FlushPrimitive(){} };
struct {Render* UIRender{};} GEnv;
#define DELIMITER "/"
#include "coop_map_draw.hpp"
#define CHECK(x) do{if(!(x))return __LINE__;}while(false)
int main(){
 using namespace oxrmp;using namespace peer_view;
 Render r;GEnv.UIRender=&r;ui_shader shader=std::make_shared<IShader>();CUICustomMap m;
 Frame f{};f.epoch=3;std::copy_n("zaton",6,f.level.data());f.count=1;auto now=Clock::now();
 f.peers[0]={12,{10,777,7},now};mailbox().publish(f);r.wanted=color(12);
 coop_map::draw(m,shader,true,false);
 CHECK(m.projected==1 && r.batches==1 && r.count>18 && !r.over && r.inner.size()>6);
 CHECK(std::abs(r.inner[0][0]-60.f)<.01f && std::abs(r.inner[0][1]-(43.f-2.8f))<.01f);
 r.inner.clear();m.rotation=true;coop_map::draw(m,shader,true,false);CHECK(r.batches==2 && std::abs(r.inner[0][0]-57.f)<.01f);
 m.level="jupiter";coop_map::draw(m,shader,false,true);CHECK(r.batches==2);
 m.level="zaton";f.peers[0].sampled-=std::chrono::seconds(3);mailbox().publish(f);coop_map::draw(m,shader,true,false);CHECK(r.batches==2);
 f.peers[0]={12,{-46,0,46},now};mailbox().publish(f);m.rotation=false;coop_map::draw(m,shader,true,false);CHECK(r.batches==2);
 coop_map::draw(m,shader,false,true);CHECK(r.batches==3);
 m.area={45,45,95,95};coop_map::draw(m,shader,false,true);CHECK(r.batches==3);
 f.peers[0]={0xffffffffffffffffull,{0,0,0},now};m.area={-2000,-2000,2000,2000};m.rect=m.area;
 // Wide rectangular viewport with full 20-digit peer ID: geometry stays in reservation.
 m.rect={0,0,1024,768};m.area=m.rect;f.peers[0].pos={200,0,-200};mailbox().publish(f);
 coop_map::draw(m,shader,false,true);CHECK(r.batches==4 && !r.over);
 mailbox().publish({});coop_map::draw(m,shader,false,false);CHECK(r.batches==4);
 // Logged-in guest with no nearby players still sees the host's real goal on this level.
 f.count=0;mailbox().publish(f);m.area=m.rect={0,0,100,100};m.rotation=false;
 EnvironmentState sky{};sky.level=campaign_level_id("openxray16:zaton");sky.cycle="clear";sky.frame_key={5,6};sky.revision=1;
 sky.shelter={ShelterPhase::target,{1000,0,700}};
 CHECK(environment_view::update(f.epoch,sky.level,sky,true));r.inner.clear();r.wanted=0xffffbf58u;
 coop_map::draw(m,shader,true,false);CHECK(r.batches==5&&r.count==12&&!r.over&&r.inner.size()==9);
 CHECK(std::abs(r.inner[1][0]-60.f)<.01f&&std::abs(r.inner[1][1]-(43.f-4.7f))<.01f);
 m.level="jupiter";coop_map::draw(m,shader,false,true);CHECK(r.batches==5);
 m.level="zaton";f.epoch=4;mailbox().publish(f);coop_map::draw(m,shader,false,true);CHECK(r.batches==5);
 f.epoch=3;mailbox().publish(f);environment_view::hide_shelter();
 CHECK(!environment_view::update(f.epoch,sky.level,sky,true)); // a replay cannot resurrect a masked pre-rollback goal
 coop_map::draw(m,shader,false,true);CHECK(r.batches==5);
 ++sky.revision;CHECK(environment_view::update(f.epoch,sky.level,sky,false));coop_map::draw(m,shader,false,true);CHECK(r.batches==5);
 ++sky.revision;sky.shelter={ShelterPhase::unlocated,{}};CHECK(environment_view::update(f.epoch,sky.level,sky,true));
 coop_map::draw(m,shader,false,true);CHECK(r.batches==5);
 ++sky.revision;sky.shelter={ShelterPhase::target,{-4600,0,4600}};CHECK(environment_view::update(f.epoch,sky.level,sky,true));
 coop_map::draw(m,shader,true,false);CHECK(r.batches==5); // minimap clipped
 sky.shelter={};++sky.revision;CHECK(environment_view::update(f.epoch,sky.level,sky,true));
 coop_map::draw(m,shader,false,true);CHECK(r.batches==5);environment_view::clear();

 // Remote guests are not ordinary Ready players. Verify all three actual
 // slots render, then disappear individually on role loss and as a group
 // on frame/level loss, without creating an inventory transfer candidate.
 mailbox().publish({});m.level="zaton";m.area=m.rect={0,0,100,100};m.rotation=false;r.batches=0;
 lifetime::Owner link,body2,body3,body4,role2,role3,role4;
 host_checkpoint_map::Frame marks;
 CHECK(host_checkpoint_map::add(marks,4,{1200,0,1000},link.mark(),body4.mark(),role4.mark(),now));
 CHECK(host_checkpoint_map::add(marks,2,{1000,0,700},link.mark(),body2.mark(),role2.mark(),now));
 CHECK(!host_checkpoint_map::add(marks,2,{0,0,0},link.mark(),body3.mark(),role3.mark(),now));
 CHECK(!host_checkpoint_map::add(marks,3,{0,0,0},link.mark(),body2.mark(),role2.mark(),now));
 CHECK(host_checkpoint_map::add(marks,3,{-700,0,800},link.mark(),body3.mark(),role3.mark(),now));
 host_checkpoint_map::publish(marks,"zaton",Device.dwFrame);
 auto dots=host_checkpoint_map::view("zaton",Device.dwFrame);
 CHECK(dots[0]&&dots[0]->id==2&&dots[0]->pos[0]==10.f&&dots[2]&&dots[2]->id==4);
 coop_map::draw(m,shader,true,false);CHECK(r.batches==3&&mailbox().read().count==0);
 role3.retire();coop_map::draw(m,shader,false,true);CHECK(r.batches==5);
 m.level="jupiter";coop_map::draw(m,shader,false,true);CHECK(r.batches==5);
 m.level="zaton";++Device.dwFrame;coop_map::draw(m,shader,true,false);CHECK(r.batches==5);
 host_checkpoint_map::publish(marks,"zaton",Device.dwFrame);link.retire();
 coop_map::draw(m,shader,true,false);CHECK(r.batches==5);host_checkpoint_map::clear();

}
