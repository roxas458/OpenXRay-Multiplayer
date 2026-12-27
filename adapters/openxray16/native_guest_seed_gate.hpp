#pragma once
#include "pending_resident_book.hpp"
#include "managed_avatar.hpp"
#include <thread>

namespace oxrmp::native_guest_seed {
// This is read-only owner-side evidence from the private native Body. Caller
// records ONLY after actual host collision drive and successful same-lease
// feedback. No client pose, arbitrary ID, teleport or actor creation.
struct Seed {companion_input::BodyPose body;std::int16_t pitch{};};
inline bool valid(const Seed& s){return companion_input::valid(s.body)&&s.pitch>=-8900&&s.pitch<=8900;}
struct Nomination {observer_control::Lease lease;observer_control::Scope scope;Seed seed;std::uint64_t sampled_ms{};};
struct Sample {Seed seed;std::uint64_t sampled_ms{};};
class Seeds final {
    struct Row {observer_control::Lease lease;Seed seed;std::uint64_t sampled;};
    observer_control::Scope scope_{};
    std::thread::id thread_{};
    std::array<std::optional<Row>,bootstrap::max_guests> rows_{};
    static constexpr std::uint64_t fresh_ms=150;
    bool thread()const noexcept{return thread_==std::this_thread::get_id();}
    static bool matches(const observer_control::Scope& s,const observer_control::Lease& l)noexcept{
        return s.active()&&l.alive()&&s.session==l.session()&&s.world==l.world()&&s.level==l.offer().base.level;
    }
    void forget_rows()noexcept{for(auto& r:rows_)r.reset();scope_={};}
public:
    Seeds()=default;Seeds(const Seeds&)=delete;Seeds& operator=(const Seeds&)=delete;
    void clear()noexcept{if(thread_!=std::thread::id{}&&!thread())return;forget_rows();thread_={};}
    void forget(const observer_control::Lease& lease)noexcept{
        if(!thread())return;
        for(auto& row:rows_)if(row&&row->lease.same_lifetime(lease))row.reset();
    }
    bool record(const observer_control::Scope& scope,const observer_control::Lease& lease,const Seed& seed,std::uint64_t now)noexcept{
        try{
            if((thread_!=std::thread::id{}&&!thread())||!matches(scope,lease))return false;
            if(thread_==std::thread::id{})thread_=std::this_thread::get_id();
            if(!scope_.same(scope)){forget_rows();scope_=scope;}
            if(!valid(seed)){forget(lease);return false;}
            std::optional<Row>* available=nullptr;
            for(auto& row:rows_){
                if(row&&!row->lease.alive())row.reset();
                if(!row){if(!available)available=&row;continue;}
                if(row->lease.same_lifetime(lease)){
                    if(now<row->sampled){row.reset();return false;}
                    row->seed=seed;row->sampled=now;return true;
                }
                // A live second Body with same peer/token cannot replace
                // this actual private owner even if the scope names agree.
                if(row->lease.peer()==lease.peer())return false;
            }
            if(!available)return false;
            available->emplace(Row{lease,seed,now});return true;
        }catch(...){return false;}
    }
    std::optional<Sample> current_sample(const observer_control::Scope& scope,const observer_control::Lease& lease,std::uint64_t now)const noexcept{
        try{
            if(!thread()||!scope_.same(scope)||!matches(scope,lease))return {};
            for(const auto& row:rows_)if(row&&row->lease.same_lifetime(lease)&&now>=row->sampled&&now-row->sampled<fresh_ms&&valid(row->seed))
                return Sample{row->seed,row->sampled};
        }catch(...){}return {};
    }
    std::optional<Seed> current(const observer_control::Scope& scope,const observer_control::Lease& lease,std::uint64_t now)const noexcept{
        const auto sample=current_sample(scope,lease,now);return sample?std::optional<Seed>{sample->seed}:std::nullopt;
    }
};

// Actual pending-resident owner stops the kinematic body as soon as its exact
// native managed role is provisioned. The old offer stays fenced even after
// role withdrawal (no falling back to an older pending pose or input path).
struct Solved{Seed seed;std::uint64_t step{};bool moving{};Direction direction=Direction::forward;std::optional<managed_avatar::Frame> rig{};};
struct SolvedSample{Solved solved;std::uint64_t sampled_ms{};lifetime::Mark role;};
class Handoff final{
    struct Row{observer_control::Scope scope;observer_control::Lease lease;lifetime::Mark role;std::optional<SolvedSample> actual;bool retired{},withdrawn{};};
    std::optional<Row> row_;std::thread::id thread_{};
    bool thread()const noexcept{return thread_==std::this_thread::get_id();}
    bool reusable()const noexcept{
        return row_&&row_->retired&&!row_->role.alive()&&
            !row_->lease.body_lifetime().alive()&&!row_->lease.control_lifetime().alive();
    }
    bool exact(const observer_control::Scope& scope,const observer_control::Lease& lease,const lifetime::Mark& role)const noexcept{
        return thread()&&row_&&!row_->retired&&!row_->withdrawn&&row_->scope.same(scope)&&row_->lease.same_lifetime(lease)&&row_->role.same(role);
    }
public:
    bool held(const observer_control::Lease& lease)const noexcept{
        // Immutable offer equality even after native role is dead: a stale
        // pending body must never become the world authority again.
        return thread()&&row_&&row_->lease.session()==lease.session()&&row_->lease.world()==lease.world()&&bootstrap::same(row_->lease.offer(),lease.offer());
    }
    // Only the exact native role inverse plus actual role, Book body and
    // control-link end releases the slot. Death of one weak mark alone is
    // insufficient: a surviving immutable offer could revive the old Body.
    bool available(const observer_control::Lease& lease)const noexcept{
        return (thread_==std::thread::id{}||thread())&&lease.alive()&&
            (!row_||(!held(lease)&&reusable()));
    }
    bool begin(const observer_control::Scope& scope,const observer_control::Lease& lease,const lifetime::Mark& role,const Sample& initial,std::uint64_t now)noexcept{
        try{
            if((thread_!=std::thread::id{}&&!thread())||!scope.active()||!lease.alive()||lease.session()!=scope.session||lease.world()!=scope.world||
               lease.offer().base.level!=scope.level||!role.alive()||role.same(lease.body_lifetime())||!valid(initial.seed)||now<initial.sampled_ms||now-initial.sampled_ms>=150)return false;
            if(!available(lease))return false;
            if(row_)row_.reset();
            thread_=std::this_thread::get_id();row_.emplace(Row{scope,lease,role,{},false,false});return true;
        }catch(...){return false;}
    }
    bool live(const observer_control::Scope& scope,const observer_control::Lease& lease,const lifetime::Mark& role)const noexcept{return exact(scope,lease,role);}
    bool live(const observer_control::Scope& scope,const observer_control::Lease& lease)const noexcept{
        return thread()&&row_&&exact(scope,lease,row_->role);
    }
    bool record(const observer_control::Scope& scope,const observer_control::Lease& lease,const lifetime::Mark& role,const Solved& sample,std::uint64_t now)noexcept{
        if(!exact(scope,lease,role)||!valid(sample.seed)||!sample.step||sample.direction>Direction::right||
           (sample.rig&&(sample.rig->step!=sample.step||!managed_avatar::valid(*sample.rig,sample.seed.body)))||
           (row_->actual&&(sample.step<=row_->actual->solved.step||now<row_->actual->sampled_ms)))return false;
        row_->actual=SolvedSample{sample,now,role};return true;
    }
    std::optional<SolvedSample> solved(const observer_control::Scope& scope,const observer_control::Lease& lease,std::uint64_t now)const noexcept{
        return live(scope,lease)&&row_->actual&&now>=row_->actual->sampled_ms&&now-row_->actual->sampled_ms<150?row_->actual:std::nullopt;
    }
    bool retire(const observer_control::Lease& lease,const lifetime::Mark& role)noexcept{
        if(!held(lease)||!row_->lease.same_retirement_lifetime(lease)||!row_->role.same(role))return false;
        row_->retired=true;row_->actual.reset();return true;
    }
    // PendingResidents may reject its local read frame before Registry
    // closes the role. Withdraw the exact control now, retain the tombstone
    // and let the ordered native inverse mark it retired later.
    template<class Stop>void withdraw(Stop&& stop){
        if(!thread()||!row_)return;
        row_->withdrawn=true;row_->actual.reset();stop(row_->lease);
    }
    bool clear()noexcept{
        if(row_&&(!thread()||!reusable()))return false;
        row_.reset();thread_={};return true;
    }
};
}
