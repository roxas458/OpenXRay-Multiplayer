#include "coop_peer_view.hpp"
#include "oxrmp/replica.hpp"
#include <atomic>
#include <limits>
#include <thread>
#include <vector>
using namespace oxrmp;
using namespace oxrmp::peer_view;
using namespace std::chrono_literals;
#define CHECK(x) do{if(!(x))return __LINE__;}while(false)
struct View {std::uint64_t id;Point position; double pose_age_s;std::uint16_t health=1000;};
int main(){
    using namespace std::chrono;
    auto now=Clock::time_point{}+seconds(10);
    std::vector<View> views{{3,{3,0,0},0.},{4,{0,4,0},0.3},{2,{0,0,0},1.95},
        {0,{},0},{5,{std::numeric_limits<float>::quiet_NaN(),0,0},0},{6,{},2.1}};
    auto f=capture(1,"zaton",{},views,now);
    CHECK(f.count==3 && current(f,"zaton") && !current(f,"jupiter") && !current({}, "zaton"));
    CHECK(nearby({},f.peers[0],now) && !nearby({},f.peers[1],now) && !nearby({},f.peers[2],now));
    CHECK(!nearby({},f.peers[0],now+351ms) && !fresh(f.peers[2],now+51ms,2000));
    CHECK(!fresh(f.peers[0],now-1ms,2000) && !current(capture(0,"zaton",{},views,now),"zaton"));
    auto down=views; down[0].health=0;
    auto corpse=capture(1,"zaton",{},down,now);CHECK(corpse.count==3&&!nearby({},corpse.peers[0],now)); // still a map contact, not a transfer target
    CHECK(color(1)!=color(2) && color(1)==color(9));
    Clip clip{5,0,105,100};
    CHECK(inside(clip,true,.75f,55,50,4,4) && !inside(clip,true,.75f,86,74,4,4));
    CHECK(inside(clip,false,.75f,10,5,4,4) && !inside(clip,true,.75f,10,5,4,4));
    CHECK(!inside(clip,false,.75f,7,10,4,4));
    Replicas reps;
    Message j{Kind::joined,11};CHECK(reps.apply(j,0.0));
    Message p{Kind::pose,11};p.pose.sequence=1;p.pose.look={0,0,1000};p.pose.position={125,40,-300};
    CHECK(!reps.apply(p,0.0) && reps.visible(0.0).empty());
    CHECK(reps.apply({Kind::ready,11},0.1) && reps.apply(p,0.2));
    auto snapshot=[&](double t){std::vector<View> a;for(auto& it:reps.visible(t))a.push_back({it.first,it.second.position,it.second.pose_age_s,it.second.health});
        return capture(1,"zaton",{},a,now);};
    CHECK(snapshot(0.3).count==1 && snapshot(.3).peers[0].pos[2]==-3.f);
    CHECK(snapshot(2.21).count==0 && reps.apply({Kind::left,11},2.3) && snapshot(2.3).count==0);
    CHECK(reps.apply(j,3.0) && reps.apply({Kind::ready,11},3.1) && snapshot(3.1).count==0);
    CHECK(reps.apply(p,3.2) && snapshot(3.3).count==1);reps.clear();CHECK(snapshot(3.4).count==0);
    Mailbox box;std::atomic<bool> bad{false};
    auto fn=[&]{for(unsigned i=0;i<10000;++i){auto s=box.read();if(s.count && (!current(s,"zaton") || s.peers[0].id!=3))bad=true;}};
    std::thread a(fn),b(fn);for(unsigned i=0;i<10000;++i)box.publish((i%2)?f:Frame{});a.join();b.join();CHECK(!bad);
}
