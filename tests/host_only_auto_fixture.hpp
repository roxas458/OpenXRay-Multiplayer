#pragma once
#include "host_only_recovery.hpp"
#include <string_view>

namespace oxrmp::host_only_rollback {
// Deliberately test-only: no engine events, stock callbacks, network packets,
// launcher flags or retail activation. A future native auto-confirm policy
// must wait for actual matched Windows recovery verification. Reuse exactly
// the existing Recovery gate and its one-shot stock preparation, never mint
// an eligible death from a timer, an observer report or guest health.
class AutoFixture final {
    static constexpr std::uint64_t delay_ms=3000,expiry_ms=8000;
    const bool enabled_;
    const Recovery* source_{}; // compare identity only while a fixture countdown is pending
    std::string spent_,pending_;
    std::uint64_t started_{};
    void cancel()noexcept{source_=nullptr;pending_.clear();started_=0;}
public:
    AutoFixture(bool explicit_fixture_command,const char* flag)noexcept
        :enabled_(explicit_fixture_command&&flag&&std::string_view(flag)=="1"){}
    bool enabled()const noexcept{return enabled_;}
    bool arm(const Recovery& recovery,const Context& live,Life life,std::uint64_t now)noexcept{
        if(!enabled_||!pending_.empty()||!recovery.offered()||!recovery.current_dead(live,life,now))return false;
        try{
            auto slot=recovery.proposed_slot();if(slot.empty()||slot==spent_)return false;
            spent_=slot;pending_=std::move(slot);source_=&recovery;started_=now;return true;
        }catch(...){cancel();return false;}
    }
    std::optional<Command> poll(Recovery& recovery,const Context& live,Life life,
                               const std::filesystem::path& saves,std::uint64_t ticket,std::uint64_t now)noexcept{
        if(pending_.empty())return {};
        try{
            // Manual confirmation, new offer, cancellation or rewind wins;
            // do not touch the new authority or rewrite the same native slot.
            if(source_!=&recovery||!recovery.offered()||pending_!=recovery.proposed_slot()){cancel();return {};}
            if(!recovery.current_dead(live,life,now)){cancel();recovery.clear();return {};}
            if(now<started_||now-started_>=expiry_ms){cancel();return {};} // leave operator's manual option
            if(now-started_<delay_ms)return {};
            cancel(); // one attempt even if disk/group validation or staging subsequently fails
            return recovery.prepare(live,life,saves,ticket,now);
        }catch(...){cancel();return {};}
    }
};
}
