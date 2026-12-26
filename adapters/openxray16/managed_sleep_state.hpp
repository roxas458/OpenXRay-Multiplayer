#pragma once
#include "oxrmp/local_lifetime.hpp"
#include <atomic>
#include <cstdint>
#include <thread>

namespace oxrmp::managed_sleep {
// Value-only transaction identity. No borrowed CActor/CSE/scene pointer can
// survive a role replacement or stock load; marks are weak, not ownership.
struct Scope {
    std::uint64_t epoch{},level{},scene{},load{};
    std::uint32_t generation{};
    lifetime::Mark lease,role;
    bool valid()const noexcept{return epoch&&level&&scene&&load&&(generation&1u)&&lease.alive()&&role.alive()&&!lease.same(role);}
    bool same(const Scope& b)const noexcept{return valid()&&b.valid()&&epoch==b.epoch&&level==b.level&&scene==b.scene&&load==b.load&&
        generation==b.generation&&lease.same(b.lease)&&role.same(b.role);}
};
enum class Phase : std::uint8_t {idle,proposal,started,authorized,applying,applied,finishing,echo_wait,cancelled_ui,cancelled_echo,fault};
// Only the owner thread changes the phase; independent save/travel guards
// read the published phase atomically. The real network consent, stock
// effects and current-owner proof are required externally at each transition.
class Gate final {
    std::atomic<Phase> phase_{Phase::idle};
    std::thread::id thread_{};
    Scope scope_{};
    std::uint64_t ticket_{},until_{},before_{};
    std::uint8_t hours_{};
    bool owner()const noexcept{return thread_==std::this_thread::get_id();}
    bool bind_owner()noexcept{if(thread_==std::thread::id{})thread_=std::this_thread::get_id();return owner();}
    void stage(Phase p)noexcept{phase_.store(p,std::memory_order_release);}
    bool current(const Scope& s,std::uint64_t ticket,std::uint8_t hours,std::uint64_t now)const noexcept{
        return owner()&&ticket&&ticket==ticket_&&hours==hours_&&now&&now<until_&&scope_.same(s);
    }
    void clear()noexcept{scope_={};ticket_=until_=before_=0;hours_=0;stage(Phase::idle);}
public:
    Phase phase()const noexcept{return phase_.load(std::memory_order_acquire);}
    bool busy()const noexcept{return phase()!=Phase::idle;}
    bool faulted()const noexcept{return phase()==Phase::fault;}
    bool matching(const Scope& s,std::uint64_t ticket,std::uint8_t hours,std::uint64_t now)const noexcept{return current(s,ticket,hours,now);}
    bool expired(std::uint64_t now)const noexcept{return owner()&&busy()&&!faulted()&&(!now||now>=until_);}
    bool propose(const Scope& s,std::uint64_t ticket,std::uint8_t hours,std::uint64_t now)noexcept{
        if(busy()||!s.valid()||!ticket||!hours||hours>24||!now||now>UINT64_MAX-30000||!bind_owner())return false;
        scope_=s;ticket_=ticket;hours_=hours;until_=now+30000;stage(Phase::proposal);return true;
    }
    bool begin(const Scope& s,std::uint64_t ticket,std::uint8_t hours,std::uint64_t now)noexcept{
        if(phase()!=Phase::proposal||!current(s,ticket,hours,now)||now>UINT64_MAX-120000)return false;
        until_=now+120000;stage(Phase::started);return true;
    }
    bool authorize(const Scope& s,std::uint64_t ticket,std::uint8_t hours,std::uint64_t now)noexcept{
        if(phase()!=Phase::started||!current(s,ticket,hours,now))return false;
        stage(Phase::authorized);return true;
    }
    bool prepare_clock(const Scope& s,std::uint64_t ticket,std::uint8_t hours,std::uint64_t now,
        std::uint32_t seconds,std::uint32_t ms,std::uint64_t before)noexcept{
        if(phase()!=Phase::authorized||!current(s,ticket,hours,now)||!before||seconds!=std::uint32_t(hours)*3600u||ms!=seconds*1000u||before>UINT64_MAX-ms)return false;
        before_=before;stage(Phase::applying);return true;
    }
    bool clock_matches(const Scope& s,std::uint64_t ticket,std::uint8_t hours,std::uint64_t now,
        std::uint32_t seconds,std::uint32_t ms,std::uint64_t before,std::uint64_t after)const noexcept{
        return phase()==Phase::applying&&current(s,ticket,hours,now)&&seconds==std::uint32_t(hours)*3600u&&ms==seconds*1000u&&
            before==before_&&after>=before&&after-before>=ms&&after-before-ms<=5000;
    }
    bool applied(const Scope& s,std::uint64_t ticket,std::uint8_t hours,std::uint64_t now,
        std::uint32_t seconds,std::uint32_t ms,std::uint64_t before,std::uint64_t after)noexcept{
        if(!clock_matches(s,ticket,hours,now,seconds,ms,before,after))return false;
        stage(Phase::applied);return true;
    }
    bool end_clock(const Scope& s,std::uint64_t ticket,std::uint8_t hours,std::uint64_t now)noexcept{
        if(phase()!=Phase::applied||!current(s,ticket,hours,now))return false;
        stage(Phase::finishing);return true;
    }
    bool ui_finished(const Scope& s,std::uint64_t ticket,std::uint8_t hours,std::uint64_t now)noexcept{
        if(phase()!=Phase::finishing||!current(s,ticket,hours,now))return false;
        stage(Phase::echo_wait);return true;
    }
    bool finish(const Scope& s,std::uint64_t ticket,std::uint8_t hours,std::uint64_t now)noexcept{
        if(phase()!=Phase::echo_wait||!current(s,ticket,hours,now))return false;
        clear();return true;
    }
    bool cancelled_ui_finished(std::uint64_t scene,std::uint64_t load)noexcept{
        if(!owner()||phase()!=Phase::cancelled_ui||!scene||scene!=scope_.scene||load!=scope_.load)return false;
        stage(Phase::cancelled_echo);return true;
    }
    bool cancelled_echo_drained(std::uint64_t scene,std::uint64_t load)noexcept{
        if(!owner()||phase()!=Phase::cancelled_echo||!scene||scene!=scope_.scene||load!=scope_.load)return false;
        clear();return true;
    }
    // Prior to actual stock clock admission, cancellation causes no time
    // mutation, but the original started UI still must clean its flags/echoes. Once
    // both native effects might have begun, only verified completion or a
    // genuine stock world load/new-game recovery can release the fence.
    void cancel()noexcept{
        if(!owner())return;
        switch(phase()){
        case Phase::applying:case Phase::applied:case Phase::finishing:case Phase::echo_wait:case Phase::fault:stage(Phase::fault);break;
        case Phase::started:case Phase::authorized:stage(Phase::cancelled_ui);break;
        case Phase::cancelled_ui:case Phase::cancelled_echo:break;
        default:clear();break;
        }
    }
    // Only the trusted completed stock world reader/new-game boundary
    // calls this, after old native owners have been retired. Loading may
    // run on a different native loading thread; never let that thread own
    // the next gameplay vote. Independent guard readers only touch phase_.
    void reset_loaded_world()noexcept{clear();thread_={};}
};
inline Gate& gate()noexcept{static Gate value;return value;}
inline bool busy()noexcept{return gate().busy();}
inline bool faulted()noexcept{return gate().faulted();}
inline void reset_stock_world()noexcept{gate().reset_loaded_world();}
}
