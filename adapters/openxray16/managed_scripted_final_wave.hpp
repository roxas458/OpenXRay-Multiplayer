#pragma once
#include "managed_scripted_first_wave.hpp"

namespace oxrmp::managed_scripted_emission {
// Original second wave spends the player's stage at the first exposed OR
// sheltered crossing. Only unconditional shelter can presently be resolved:
// the original survival/anabiotic predicates are personal, not party flags.
enum class FinalWaveDecision{none,sheltered,unresolved_survival};
class FinalWaveBook final{
    static constexpr std::size_t members=8;
    struct Stage{WaveOwner owner;std::uint64_t observation{};bool armed{},spent{};};
    std::optional<WaveBirth> birth_;
    std::optional<WavePlane> plane_;
    std::array<std::optional<Stage>,members> stages_{};
    std::uint64_t observation_{};
    bool live_{},gap_{},consecutive_{};
    // Publish only the hold for a genuinely observed, admitted companion.
    // The writer can read this from outside the Lua owner thread.
    std::atomic<bool> held_{false};
    Stage* find(const WaveMember& member)noexcept{
        for(auto& row:stages_)if(row&&row->owner.member==member)return &*row;
        return nullptr;
    }
    void close()noexcept{
        live_=gap_=consecutive_=false;plane_.reset();stages_={};observation_=0;
        held_.store(false,std::memory_order_release);
    }
public:
    bool checkpoint_blocked()const noexcept{return held_.load(std::memory_order_acquire);}
    void reset_stock_world()noexcept{birth_.reset();close();}
    bool born(const WaveBirth& b)noexcept{
        if(live_||!b.world.valid()||!b.serial||!b.game||b.tick>100000||b.previous_phase>=168||
           b.phase<168||b.phase>170||b.phase-b.previous_phase>2||!wave_coordinate(b.origin))return false;
        if(birth_&&(b.world.same_history(birth_->world)?
           (!b.world.transport_current(birth_->world)||b.serial<=birth_->serial||b.game<=birth_->game):
           !b.world.newer_history(birth_->world)))return false;
        birth_=b;live_=true;return true;
    }
    bool observe_plane(const WavePlane& p)noexcept{
        const auto refuse=[&]{gap_=true;return false;};
        if(!live_||!birth_||!p.world.same_history(birth_->world)||!p.world.transport_current(birth_->world)||
           p.serial!=birth_->serial||p.tick<birth_->tick||p.tick>100000||p.game<birth_->game||
           !wave_coordinate(p.z)||observation_==UINT64_MAX)return refuse();
        const float expected=static_cast<float>(double(birth_->origin)-double(p.tick-birth_->tick)*3.);
        if(p.z!=expected)return refuse();
        if(plane_&&(p.tick<=plane_->tick||p.game<=plane_->game||!p.world.transport_current(plane_->world)))return refuse();
        consecutive_=plane_&&!gap_&&p.tick==plane_->tick+1&&p.world==plane_->world;
        plane_=p;++observation_;gap_=false;return true;
    }
    FinalWaveDecision observe_guest(const WaveOwner& owner,float z,WaveCover cover)noexcept{
        using D=FinalWaveDecision;
        if(!live_||!plane_||gap_||!owner.valid()||!wave_coordinate(z)||
           owner.epoch!=plane_->world.epoch||owner.world!=plane_->world.generation)return D::none;
        auto* row=find(owner.member);
        if(!row){
            // A late join already behind the wave has no observed crossing.
            if(z>plane_->z-.02f)return D::none;
            for(auto& cell:stages_)if(!cell){cell=Stage{owner};row=&*cell;break;}
        }
        if(!row||row->spent||row->observation==observation_)return D::none;
        const bool current=row->owner.same_body(owner)&&owner.step>=row->owner.step&&consecutive_&&
            row->observation&&row->observation+1==observation_;
        if(!current)row->armed=false;
        row->owner=owner;row->observation=observation_;
        if(z<=plane_->z-.02f){
            held_.store(true,std::memory_order_release);
            row->armed=true;return D::none;
        }
        if(z<=plane_->z+.02f||!row->armed)return D::none;
        // Exact full raw cover roster and current native body were already
        // revalidated by the caller. A conditional-only cover means unknown
        // guest predicate, NOT a proved shelter or an inferred death.
        row->spent=true;row->armed=false;
        return cover==WaveCover::unconditional?D::sheltered:D::unresolved_survival;
    }
    bool end(std::uint32_t serial,std::uint64_t scene,std::uint64_t load)noexcept{
        if(!live_||!birth_||!serial||serial!=birth_->serial||scene!=birth_->world.scene||load!=birth_->world.load)return false;
        close();return true;
    }
};
inline FinalWaveBook& final_wave_book(){static FinalWaveBook value;return value;}
}
