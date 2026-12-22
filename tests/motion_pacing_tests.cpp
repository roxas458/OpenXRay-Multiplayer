#include "oxrmp/motion_stream.hpp"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <vector>
using namespace oxrmp;
int main() {
    struct Update { int seq;double arrival,source; };
    std::vector<Update> updates;
    constexpr int jitter[]={5,20,78,3,44,9,42,4,36,64,5,10,49,12,25,0};
    for(int n=0;n<240;++n)if(n%13!=9)updates.push_back({n+1,n*.05+jitter[n%16]/1000.,n*.05});
    std::stable_sort(updates.begin(),updates.end(),[](auto& a,auto& b){return a.arrival<b.arrival;});
    // Baseline is the v13 per-arrival retarget rule on identical packets, not a network bandwidth benchmark.
    std::size_t n=0;MotionStream stream;int seq=0,stale=0,samples=0;double start=0,end=0,at=0,duration=.1;
    auto old=[&](double t){return start+(end-start)*std::clamp((t-at)/duration,0.,1.);};
    double ov=0,nv=0,old_err=0,new_err=0;
    for(int frame=0;frame<700;++frame){const double now=frame/60.;
        while(n<updates.size()&&updates[n].arrival<=now){auto x=updates[n++];if(x.seq<=seq){++stale;continue;}
            const double value=3*x.source;start=seq?old(x.arrival):value;end=value;
            duration=seq?std::clamp(x.arrival-at,.06,.15):.1;at=x.arrival;seq=x.seq;
            MotionPoint p;p.p[0]=value;if(!stream.push(p,seq,std::uint32_t(std::lround(1000*x.source)),x.arrival))return 1;
        }
        auto x=stream.sample(now,.100);if(!x)continue;
        if(now>1.){const auto oe=(old(now)-ov)*60.-3.,ne=(x->p[0]-nv)*60.-3.;old_err+=oe*oe;new_err+=ne*ne;++samples;}
        ov=old(now);nv=x->p[0];
    }
    const auto a=std::sqrt(old_err/samples),b=std::sqrt(new_err/samples);
    std::cout<<"60 Hz render, 20 Hz capture, fixed 3 m/s, jitter 0-78 ms, intentional 1 in 13 omissions: "
             <<samples<<" evaluated frames, "<<stale<<" reordered arrivals, RMS speed error legacy="<<a<<" v14="<<b<<" m/s\n";
    return samples>500 && stale>8 && b<a*.85?0:2;
}
