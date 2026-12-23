#include <initializer_list>
#include <cassert>
#include <cstdio>
#define START_PROFILE(x)
#define STOP_PROFILE
static bool exact=false,parallel=false;
class CAI_Stalker;
namespace oxrmp::remote_tick { bool suppress(const CAI_Stalker&) {return exact;} }
enum {mtObjectHandler,mtAiVision};
struct {bool test(int)const{return parallel;}} g_mt_config;
int handlers=0,queued=0,agents=0,vis=0,enemies=0,memories=0,delayed=0;
namespace fastdelegate {template<class=void> struct FastDelegate0 {template<class A,class B> FastDelegate0(A,B){}};}
struct {struct {void push_back(fastdelegate::FastDelegate0<>){++queued;}} seqParallel;} Device;
struct CObjectHandler {struct Plan{bool ready{};bool initialized()const{return ready;}} plan;
    Plan& planner(){return plan;}};
class CCustomMonster {public:void Exec_Visibility(){++vis;}};
class CAI_Stalker:public CCustomMonster,public CObjectHandler{
public:
    bool living=true;bool g_Alive()const{return living;}
    struct Anim {void play_delayed_callbacks(){++delayed;}} anim;
    struct Agent{void update(){++agents;}} agent;
    struct Mem{void update(float){++memories;}} mem;
    void update_object_handler(){++handlers;}
    Anim& animation(){return anim;} Agent& agent_manager(){return agent;} Mem& memory(){return mem;}
    void process_enemies(){++enemies;}
    void frame(){ /* EXACT STOCK FRAME BLOCK */ }
    void schedule(float dt){ /* EXACT STOCK SCHEDULE BLOCKS */ }
};
int main(){
    CAI_Stalker a;
    for(bool observer:{false,true})for(bool mt:{false,true})for(bool planned:{false,true}){
        exact=observer;parallel=mt;a.plan.ready=planned;
        handlers=queued=agents=vis=enemies=memories=delayed=0;
        a.frame();a.schedule(.02f);
        assert(delayed==1); // retained: callback/animation management is NOT claimed isolated
        assert(agents==!exact&&enemies==!exact&&memories==!exact&&vis==!exact);
        assert(handlers==(exact?0:((!mt||!planned)?1:0)+(!planned?1:0)));
        assert(queued==(!exact&&mt&&planned));
    }
    puts("PINNED_REMOTE_STALKER_TICKS_OK: planner/vision/enemy memory gated; animation and render path retained");
}
