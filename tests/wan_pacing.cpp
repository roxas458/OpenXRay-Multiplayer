#include "oxrmp/motion_stream.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <vector>
using namespace oxrmp;
struct Result {double fixed_error=0,adaptive_error=0,delay=0;unsigned count=0;};
static Result trace(bool busy) {
 struct Update {unsigned seq;double t,source;};
 std::vector<Update> updates;
 constexpr int extra[]={2,9,1,39,76,2,58,8,2,89,6,9,60,8,37,2};
 for(unsigned i=0;i<400;++i)if(!busy || i%17!=11)updates.push_back({i+1,.05*i+.10+(busy?extra[i%16]:int(i%3))*.001,.05*i});
 std::stable_sort(updates.begin(),updates.end(),[](auto a,auto b){return a.t<b.t;});
 MotionStream stream;Result out;std::size_t next=0;double previous_a=0,previous_b=0;
 for(unsigned i=0;i<1180;++i){const double now=i/60.;
  while(next<updates.size()&&updates[next].t<=now){const auto& u=updates[next++];MotionPoint p;p.p[0]=4*u.source;
   stream.push(p,u.seq,static_cast<std::uint32_t>(std::lround(1000*u.source)),u.t);}
  auto a=stream.sample(now,.100),b=stream.sample(now,stream.render_delay(now));if(!a||!b)continue;
  if(now>3){const auto ea=60*(a->p[0]-previous_a)-4,eb=60*(b->p[0]-previous_b)-4;
   if(b->p[0]+1e-6<previous_b)throw 1;
   out.fixed_error+=ea*ea;out.adaptive_error+=eb*eb;out.delay+=stream.render_delay(now);++out.count;}
  previous_a=a->p[0];previous_b=b->p[0];
 }
 out.fixed_error=std::sqrt(out.fixed_error/out.count);out.adaptive_error=std::sqrt(out.adaptive_error/out.count);out.delay/=out.count;return out;
}
int main(){const auto clean=trace(false),bursty=trace(true);
 for(auto a:{clean,bursty})std::cout<<"100ms one-way, 4m/s: adaptive buffer "<<a.delay*1000<<"ms, velocity RMS fixed100="<<a.fixed_error<<" adaptive="<<a.adaptive_error<<"\n";
 return clean.count>950&&bursty.count>950&&clean.delay<.070&&bursty.delay>clean.delay+.020&&clean.adaptive_error<.1&&bursty.adaptive_error<bursty.fixed_error?0:1;
}
