#include "player_collision.hpp"
#include <cstdio>
#include <limits>
#include <vector>
using namespace oxrmp;
using namespace oxrmp::player_collision;
namespace pc = oxrmp::player_collision;
namespace {
struct View {
    std::uint64_t id=1; Point position{}; Motion motion=Motion::idle;
    Direction direction=Direction::forward; std::uint16_t health=1000; double pose_age_s=0.;
};
struct V {
    float x=0,y=0,z=0;
    V& set(float px,float py,float pz) { x=px; y=py; z=pz; return *this; }
};
struct Movement {
    V pos{},v{}; bool exists=true,bNonInteractiveMode=false; unsigned writes=0;
    struct { float y1=0,y2=1.80f; } box;
    bool CharacterExist() const { return exists; }
    float FootRadius() const { return 0.35f; }
    const auto& Box() const { return box; }
    void GetCharacterPosition(V& out) const { out=pos; }
    void GetCharacterVelocity(V& out) const { out=v; }
    void SetPosition(const V& p) { ++writes; pos=p; }
    void SetVelocity(const V& vel) { ++writes; v=vel; }
};
#define CHECK(x) do { if (!(x)) { std::fprintf(stderr,"player collision line %d: %s\n",__LINE__,#x); return false; } } while (false)
bool run() {
    int level=0,actor=0,other=0;
    const auto now=Clock::now();
    std::vector<View> views(1);
    auto page=[&](auto t) { publish(views,7,&level,&actor,t); return current(&level,&actor); };
    auto f=page(now);
    CHECK(f && f->count==1 && !current(&other,&actor) && !current(&level,&other));
    bool other_thread_active=true;
    std::thread([&] { other_thread_active=bool(current(&level,&actor)); }).join();
    CHECK(!other_thread_active);

    Movement m; m.pos={2,0,0}; m.v={12,2,3};
    CHECK(constrain(f,7,V{-2,0,0},m,now)==1 && m.writes==2);
    CHECK(m.pos.x<-.699f && m.pos.x>-.705f && m.v.x==0 && m.v.y==2 && m.v.z==3);
    m.pos={2,0,0}; m.writes=0;
    CHECK(constrain(f,8,V{-2,0,0},m,now)==0 && !m.writes);
    m.bNonInteractiveMode=true; CHECK(!constrain(f,7,V{-2,0,0},m,now)); m.bNonInteractiveMode=false;
    m.exists=false; CHECK(!constrain(f,7,V{-2,0,0},m,now)); m.exists=true;
    m.pos={30,0,0}; CHECK(!constrain(f,7,V{-2,0,0},m,now) && !m.writes);

    // Stay on the world-accepted segment. A wall stopping us before the peer
    // must not be bypassed, nor can a stationary actor be expelled into it.
    m.pos={-1,0,0}; CHECK(!constrain(f,7,V{-2,0,0},m,now) && !m.writes);
    m.pos={-.2f,0,0}; CHECK(!constrain(f,7,m.pos,m,now) && !m.writes);
    m.pos={-1,0,0}; CHECK(!constrain(f,7,V{-.2f,0,0},m,now) && !m.writes); // overlap escape
    m.pos={1,0,0}; CHECK(!constrain(f,7,V{0,0,0},m,now) && !m.writes); // exact co-spawn
    CHECK(constrain(f,7,V{-.2f,0,0},m,now) && m.pos.x==-.2f); // no crossing from overlap
    m.pos={1,.9f,.3f}; m.v={3,1,.2f};
    CHECK(constrain(f,7,V{-1,.5f,-.3f},m,now));
    const auto t=(m.pos.x+1.f)*.5f;
    CHECK(t>=0.f && t<=1.f && std::abs(m.pos.y-(.5f+t*.4f))<.00001f && std::abs(m.pos.z-(-.3f+t*.6f))<.00001f);

    // Cap contacts: standing can block where crouching would clear.
    m.pos={0,.75f,0}; m.v={0,-7,0}; CHECK(constrain(f,7,V{0,2.1f,0},m,now));
    CHECK(m.pos.y>=1.8f && m.pos.y<1.805f && m.v.y==0);
    m.pos={2,1.3f,0}; CHECK(constrain(f,7,V{-2,1.3f,0},m,now));
    views[0].motion=Motion::crouch_idle; f=page(now);
    m.pos={2,1.3f,0}; CHECK(!constrain(f,7,V{-2,1.3f,0},m,now));
    views[0].position={0,1.3f,0}; f=page(now);
    m.pos={2,0,0}; m.box.y2=1.15f; CHECK(!constrain(f,7,V{-2,0,0},m,now));
    m.box.y2=1.8f; CHECK(constrain(f,7,V{-2,0,0},m,now));

    views={View{}}; views[0].pose_age_s=.39; f=page(now);
    m.pos={1,0,0}; m.writes=0;
    CHECK(!constrain(f,7,V{-1,0,0},m,now+std::chrono::milliseconds(61)) && !m.writes);
    views[0].pose_age_s=.47; CHECK(!page(now+std::chrono::milliseconds(80)));
    views[0].pose_age_s=std::numeric_limits<double>::quiet_NaN(); CHECK(!page(now));
    views={View{}}; views[0].health=0; CHECK(!page(now));
    views[0].health=1000; views[0].id=0; CHECK(!page(now));
    views[0].id=1; views[0].position[0]=std::numeric_limits<float>::infinity(); CHECK(!page(now));
    views.assign(9,View{}); CHECK(!page(now));
    views.assign(2,View{}); CHECK(!page(now)); // duplicate IDs never make a solid
    views[0].id=17; views[0].position={1,0,0}; views[1].id=20;
    f=page(now); m.pos={3,0,0}; CHECK(constrain(f,7,V{-2,0,0},m,now)==20); // nearest, not first received
    views.clear(); CHECK(!page(now)); // peer left; even a retained frame is invalid
    m.pos={3,0,0}; m.writes=0; CHECK(!constrain(f,7,V{-2,0,0},m,now) && !m.writes);
    views.push_back(View{}); CHECK(page(now)); pc::clear(); CHECK(!current(&level,&actor));
    return true;
}
}
int main() {
    if (!run()) return 1;
    std::puts("player collision: sweep, velocity, overlap escape, crouch/caps, bounds, teardown and freshness passed");
    return 0;
}
