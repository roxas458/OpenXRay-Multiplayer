#pragma once
#include "pending_resident_book.hpp"
#include "managed_avatar.hpp"
#include "managed_guest_party.hpp"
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
            if(!scope_.same(scope)){
                // A wrong-scene read cannot discard still-live exact seeds
                // of the other local owners on the established scene.
                for(const auto& row:rows_)if(row&&row->lease.alive())return false;
                forget_rows();scope_=scope;
            }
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
    struct Row{observer_control::Scope scope;observer_control::Lease lease;lifetime::Mark role;Sample initial;std::optional<personal::Binding> member;std::optional<SolvedSample> actual;bool retired{},withdrawn{};};
    struct Configured{observer_control::Scope scope;managed_guest_party::Roster roster;};
    std::optional<Configured> configured_;
    std::array<std::optional<Row>,bootstrap::max_managed_guests> rows_{};
    std::size_t active_limit_{};
    std::thread::id thread_{};
    bool thread()const noexcept{return thread_==std::this_thread::get_id();}
    static bool same_ticket(const observer_control::Lease& a,const observer_control::Lease& b)noexcept{
        return a.session()==b.session()&&a.world()==b.world()&&bootstrap::same(a.offer(),b.offer());
    }
    static bool reusable(const Row& row)noexcept{
        // All three weak owners must end after the exact inverse, not
        // merely the validity of the combined lease.
        return row.retired&&!row.role.alive()&&!row.lease.body_lifetime().alive()&&!row.lease.control_lifetime().alive();
    }
    const Row* live_row(const observer_control::Scope& scope,const observer_control::Lease& lease)const noexcept{
        if(!thread())return nullptr;
        for(const auto& row:rows_)if(row&&!row->retired&&!row->withdrawn&&row->scope.same(scope)&&
           row->lease.same_lifetime(lease)&&row->role.alive())return &*row;
        return nullptr;
    }
    Row* exact(const observer_control::Scope& scope,const observer_control::Lease& lease,const lifetime::Mark& role)noexcept{
        if(!thread())return nullptr;
        for(auto& row:rows_)if(row&&!row->retired&&!row->withdrawn&&row->scope.same(scope)&&
           row->lease.same_lifetime(lease)&&row->role.same(role))return &*row;
        return nullptr;
    }
public:
    // Bare construction keeps a one-live fixture policy. The production
    // owner uses configure_party only with a sealed exact local transport
    // roster; independent stock body/recovery authorization still occurs
    // in the actual native Registry before every new role.
    explicit Handoff(std::size_t active_limit=1)noexcept:
        active_limit_(active_limit&&active_limit<=rows_.size()?active_limit:0){}
    bool configure_party(const observer_control::Scope& scope,const managed_guest_party::Roster& roster)noexcept{
        try{
            if((thread_!=std::thread::id{}&&!thread())||!scope.active()||!managed_guest_party::valid(roster))return false;
            if(configured_&&configured_->scope.same(scope)&&managed_guest_party::same(configured_->roster,roster))return true;
            // Do not increase/decrease or change identity of an occupied
            // lane bank. A change requires complete old native inverses.
            for(const auto& row:rows_)if(row&&!reusable(*row))return false;
            configured_.emplace(Configured{scope,roster});thread_=std::this_thread::get_id();return true;
        }catch(...){return false;}
    }
    bool held(const observer_control::Lease& lease)const noexcept{
        if(!thread())return false;
        // Immutable offer equality even after role retirement: no stale
        // pending Body fallback until the actual role/control inverse.
        for(const auto& row:rows_)if(row&&same_ticket(row->lease,lease))return true;
        return false;
    }
    bool available(const observer_control::Lease& lease,const personal::Binding* member=nullptr)const noexcept{
        if((thread_!=std::thread::id{}&&!thread())||!lease.alive()||held(lease))return false;
        const auto limit=configured_?configured_->roster.members.size():active_limit_;
        if(!limit)return false;
        if(configured_){
            const auto& scope=configured_->scope;
            if(!member||!managed_guest_party::contains(configured_->roster,*member)||
               !observer_action::matches(*member,lease.offer())||scope.session!=lease.session()||
               scope.world!=lease.world()||scope.level!=lease.offer().base.level)return false;
        }else if(member)return false; // no unconfigured stable-member grant
        std::size_t occupied=0;
        for(const auto& row:rows_)if(row&&!reusable(*row)){
            if(row->lease.peer()==lease.peer()||row->lease.body_lifetime().same(lease.body_lifetime())||
               row->lease.control_lifetime().same(lease.control_lifetime())||
               (member&&row->member&&observer_action::same(*row->member,*member)))return false;
            ++occupied;
        }
        return occupied<limit;
    }
    bool begin(const observer_control::Scope& scope,const observer_control::Lease& lease,const lifetime::Mark& role,const Sample& initial,std::uint64_t now,const personal::Binding* member=nullptr)noexcept{
        try{
            if(!scope.active()||!lease.alive()||lease.session()!=scope.session||lease.world()!=scope.world||
               lease.offer().base.level!=scope.level||!role.alive()||role.same(lease.body_lifetime())||role.same(lease.control_lifetime())||
               !valid(initial.seed)||now<initial.sampled_ms||now-initial.sampled_ms>=150||!available(lease,member)||
               (configured_&&!configured_->scope.same(scope)))return false;
            std::optional<Row>* slot=nullptr;
            for(auto& row:rows_){
                if(!row||reusable(*row)){if(!slot)slot=&row;continue;}
                if(!row->scope.same(scope)||row->role.same(role)||role.same(row->lease.body_lifetime())||
                   role.same(row->lease.control_lifetime())||row->role.same(lease.body_lifetime())||
                   row->role.same(lease.control_lifetime()))return false;
            }
            if(!slot)return false;
            slot->emplace(Row{scope,lease,role,initial,member?std::optional<personal::Binding>(*member):std::nullopt,{},false,false});thread_=std::this_thread::get_id();return true;
        }catch(...){return false;}
    }
    bool live(const observer_control::Scope& scope,const observer_control::Lease& lease,const lifetime::Mark& role)const noexcept{
        const auto* row=live_row(scope,lease);return row&&row->role.same(role);
    }
    bool live(const observer_control::Scope& scope,const observer_control::Lease& lease)const noexcept{
        return bool(live_row(scope,lease));
    }
    bool record(const observer_control::Scope& scope,const observer_control::Lease& lease,const lifetime::Mark& role,const Solved& sample,std::uint64_t now)noexcept{
        auto* row=exact(scope,lease,role);
        if(!row||!valid(sample.seed)||!sample.step||sample.direction>Direction::right||now<row->initial.sampled_ms||
           (sample.rig&&(sample.rig->step!=sample.step||!managed_avatar::valid(*sample.rig,sample.seed.body)))||
           (row->actual&&(sample.step<=row->actual->solved.step||now<row->actual->sampled_ms)))return false;
        row->actual=SolvedSample{sample,now,role};return true;
    }
    std::optional<SolvedSample> solved(const observer_control::Scope& scope,const observer_control::Lease& lease,std::uint64_t now)const noexcept{
        const auto* row=live_row(scope,lease);
        return row&&row->actual&&now>=row->actual->sampled_ms&&now-row->actual->sampled_ms<150?row->actual:std::nullopt;
    }
    // Local actual observation only. The one initial seed is available
    // before the first genuine native step; afterwards an older transmitted
    // seed cannot reappear during a network backlog. No grant/ACK renewal.
    std::optional<Sample> observed_seed(const observer_control::Scope& scope,const observer_control::Lease& lease,std::uint64_t now)const noexcept{
        const auto* row=live_row(scope,lease);if(!row)return {};
        const Sample sample=row->actual?Sample{row->actual->solved.seed,row->actual->sampled_ms}:row->initial;
        return now>=sample.sampled_ms&&now-sample.sampled_ms<150?std::optional<Sample>{sample}:std::nullopt;
    }
    bool retire(const observer_control::Lease& lease,const lifetime::Mark& role)noexcept{
        if(!thread())return false;
        for(auto& row:rows_)if(row&&same_ticket(row->lease,lease)&&row->lease.same_retirement_lifetime(lease)&&row->role.same(role)){
            row->retired=true;row->actual.reset();return true;
        }
        return false;
    }
    // Reject seals all exact controls, but preserves each independent
    // tombstone until Registry closes the actual role in its ordered inverse.
    template<class Stop>void withdraw(Stop&& stop){
        if(!thread())return;
        for(auto& row:rows_)if(row){row->withdrawn=true;row->actual.reset();stop(row->lease);}
    }
    bool clear()noexcept{
        for(const auto& row:rows_)if(row&&(!thread()||!reusable(*row)))return false;
        for(auto& row:rows_)row.reset();configured_.reset();thread_={};return true;
    }
};
}
