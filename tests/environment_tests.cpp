#include "oxrmp/environment.hpp"
#include "../adapters/openxray16/environment_scope.hpp"
#include <cstdlib>
#include <iostream>
using namespace oxrmp;
#define CHECK(v) do { if(!(v)) {std::cerr<<"line "<<__LINE__<<": "<<#v<<"\n";std::abort();} } while(false)
struct Fixture {
 int* Current[2]{};struct{bool soc_style=true;}CurrentEnv;
 bool bWFX=true;float wfx_time=127.f,fTimeFactor=10.f,t=86399;unsigned ended=0,steps=0;
 void StopWFX(){++ended;bWFX=false;}
 void SelectEnvs(float){++steps;}
 float GetGameTime(){return t;}
 void SetGameTime(float v,float f){if(bWFX)wfx_time-=v>=t?v-t:86400+v-t;t=v;fTimeFactor=f;}
};
void test_scope(){
 int a=1,b=2,c=3,d=4;Fixture e;e.Current[0]=&a;e.Current[1]=&b;
 {oxrmp::environment_render::PresentationScope<Fixture,int> guard;
  guard.enter(e,&c,&d,2.f,8.f,false);CHECK(!e.bWFX&&e.wfx_time==127.f&&e.t==2.f&&e.Current[0]==&c&&!e.CurrentEnv.soc_style);
  guard.enter(e,&d,&c,32.f,2.f,true);CHECK(e.Current[0]==&c&&e.fTimeFactor==8.f);}
 CHECK(e.bWFX&&e.wfx_time==127.f&&e.t==86399&&e.fTimeFactor==10.f&&e.Current[0]==&a&&e.Current[1]==&b&&e.CurrentEnv.soc_style);
 CHECK(e.steps==1&&e.ended==0);e.wfx_time=0;
 {oxrmp::environment_render::PresentationScope<Fixture,int> guard;guard.enter(e,&c,&d,120.f,0.f,false);}
 CHECK(!e.bWFX&&e.ended==1&&e.Current[1]==&b&&e.fTimeFactor==10.f);
 {oxrmp::environment_render::PresentationScope<Fixture,int> inactive;}CHECK(e.steps==2);
}
void test_catalog_retry(){
 EnvironmentState s{};s.level=99;s.cycle="clear";s.frame_key={5,6};
 const auto miss=EnvironmentCatalogMiss::record(s,100);
 // Simulate multiple 60Hz frames and host weather snapshots, including
 // game-time changes such as sleep; only catalog inputs govern lookup.
 for(unsigned t=100;t<1100;t+=16){
    ++s.revision;s.sky_ms+=250;s.clock_ms+=250;s.frame_ms[1]+=20;
    CHECK(miss.matches(s,t));
 }
 CHECK(!miss.matches(s,99)&&!miss.matches(s,1100));
 auto other=s;other.level=100;CHECK(!miss.matches(other,101));
 other=s;other.effect="fx_surge_day_3";CHECK(!miss.matches(other,101));
 other=s;other.cycle="rain";CHECK(!miss.matches(other,101));
 other=s;std::swap(other.frame_key[0],other.frame_key[1]);CHECK(!miss.matches(other,101));
 const auto near_wrap=EnvironmentCatalogMiss::record(s,UINT64_MAX-2);
 CHECK(near_wrap.matches(s,UINT64_MAX)&&!near_wrap.matches(s,0));
}
void test_host_clock_jump(){
 EnvironmentState a{};a.sky_ms=environment_day-1000;a.clock_ms=5000;
 a.factor_milli=10000;a.clock_factor_milli=1000;
 auto b=a;b.sky_ms=1000;b.clock_ms=5200; // 200ms normal, midnight, independent rates
 CHECK(!environment_clock_jump(a,b,200));CHECK(!environment_clock_jump(a,a,200));
 b.clock_ms+=3*3600000;CHECK(environment_clock_jump(a,b,200)); // no weather key change needed
 b=a;b.sky_ms=3600000;CHECK(environment_clock_jump(a,b,220)); // sky only
 b=a;b.clock_ms=environment_day-60000;CHECK(environment_clock_jump(a,b,250)); // back into yesterday
 a.sky_ms=600000;a.factor_milli=1000000;b=a;b.sky_ms+=250000;
 CHECK(!environment_clock_jump(a,b,250)); // fast but natural
 a.factor_milli=a.clock_factor_milli=0;b=a;b.sky_ms-=3;CHECK(!environment_clock_jump(a,b,250));
 b.clock_ms+=60000;CHECK(environment_clock_jump(a,b,250)); // large skip despite paused factor
 CHECK(!environment_clock_jump(a,b,400));CHECK(!environment_clock_jump(a,b,UINT64_MAX));
}
int main(){
 test_scope();test_catalog_retry();test_host_clock_jump();
 EnvironmentState s{};s.level=99;s.revision=1;s.sky_ms=86399000;s.clock_ms=1200;s.factor_milli=10000;s.clock_factor_milli=2000;
 s.cycle="clear";s.frame_key={5,6};s.frame_ms={86000000,400000};s.effect="surge";s.remaining_ms=12000;
 std::vector<std::uint8_t> b;CHECK(encode_environment(b,s));CHECK(b.size()<150);EnvironmentState d;CHECK(decode_environment(b.data(),b.size(),d)&&d==s);
 for(std::size_t n=0;n<b.size();++n)CHECK(!decode_environment(b.data(),n,d));
 for(const auto& bad:{"../surge","a/b","x\\y","NAME%0","a:"," "}){auto x=s;x.effect=bad;CHECK(!valid_environment(x));}
 auto x=s;x.sky_ms=86400000;CHECK(!valid_environment(x));x=s;x.effect.clear();CHECK(!valid_environment(x));x=s;x.frame_key[1]=0;CHECK(!valid_environment(x));
 auto extra=b;extra.push_back(1);CHECK(!decode_environment(extra.data(),extra.size(),d));extra=b;extra[extra.size()-2]=0; /* final effect byte, before shelter status */CHECK(!decode_environment(extra.data(),extra.size(),d));
 EnvironmentMirror mirror;CHECK(!mirror.sample(1,99,500));CHECK(!mirror.accept(1,22,s,500));CHECK(mirror.accept(1,99,s,500));
 auto p=mirror.sample(1,99,700);CHECK(p&&p->sky_ms==1000&&p->clock_ms==1600&&p->remaining_ms==10000);
 CHECK(!mirror.accept(1,99,s,1400));CHECK(!mirror.sample(1,99,3101));CHECK(!mirror.sample(2,99,700));CHECK(!mirror.sample(1,14,700));
 s.revision=2;s.factor_milli=0;s.clock_factor_milli=0;CHECK(mirror.accept(1,99,s,3200));p=mirror.sample(1,99,4000);CHECK(p&&p->sky_ms==s.sky_ms&&p->remaining_ms==s.remaining_ms);
 s.revision=1;CHECK(!mirror.accept(1,99,s,4100));mirror.clear();CHECK(mirror.accept(2,99,s,4200));CHECK(!mirror.sample(2,99,4199));
 // True stock WFX edges bypass the ordinary slow cadence while timeline
 // progress does not. A restarted same-name WFX and a spent effect are edges.
 auto previous=s;previous.effect="surge";previous.remaining_ms=12000;
 auto current=previous;current.remaining_ms=11000;current.sky_ms=1000;current.clock_ms=2000;
 CHECK(!environment_phase_edge(previous,current));
 current.remaining_ms=13000;CHECK(environment_phase_edge(previous,current));
 current=previous;current.remaining_ms=0;CHECK(environment_phase_edge(previous,current));
 CHECK(!environment_visual_current(current,{current.sky_ms,current.clock_ms,0}));
 current=previous;current.effect.clear();current.remaining_ms=0;CHECK(environment_phase_edge(previous,current));
 CHECK(environment_visual_current(current,{current.sky_ms,current.clock_ms,0}));
 current=previous;current.frame_key[1]++;CHECK(environment_phase_edge(previous,current));
 current=previous;current.factor_milli=previous.factor_milli==0?1000:0;CHECK(environment_phase_edge(previous,current));
 CHECK(bracket_clock(86000000,400000,1000)==1000);CHECK(bracket_clock(1000,2000,2100)==2000);
 CHECK(bracket_clock(1000,2000,900)==1000);CHECK(bracket_clock(86000000,400000,401000)==400000);
 std::cout<<"environment: codec, interpolation, clocks, bad data, stale/late join/epochs OK\n";
}
