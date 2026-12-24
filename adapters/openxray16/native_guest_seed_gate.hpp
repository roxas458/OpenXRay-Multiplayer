#pragma once
#include "pending_resident_book.hpp"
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
}
