#pragma once
#include "managed_scripted_emission.hpp"
#include <array>
#include <optional>

namespace oxrmp::managed_scripted_emission {
// Only the private exact original playing first-wave observer supplies
// these values. No timer synthesizes a birth, path or hit. Durable identity
// survives a socket rebind; transient solved-body evidence does not.
using WaveMember=std::array<std::uint64_t,2>;
inline bool wave_coordinate(float value)noexcept{return std::isfinite(value)&&std::abs(value)<=1000000.f;}
struct WaveBirth{
    World world;std::uint32_t serial{},tick{},previous_phase{},phase{};std::uint64_t game{};float origin{};
};
inline bool valid(const WaveBirth& b)noexcept{
    return b.world.valid()&&b.serial&&b.game&&b.tick<=100000&&b.previous_phase<120&&b.phase>=120&&b.phase<=122&&
        b.phase-b.previous_phase<=2&&wave_coordinate(b.origin);
}
struct WavePlane{
    World world;std::uint32_t serial{},tick{};std::uint64_t game{};float z{};
};
struct WaveOwner{
    WaveMember member{};std::uint64_t epoch{},birth{},step{};std::uint32_t world{},client{};std::uint16_t actor{};
    bool valid()const noexcept{return member!=WaveMember{}&&epoch&&birth&&step&&world&&client&&actor&&actor!=UINT16_MAX;}
    bool same_body(const WaveOwner& o)const noexcept{
        return member==o.member&&epoch==o.epoch&&world==o.world&&client==o.client&&birth==o.birth&&actor==o.actor;
    }
};
enum class WaveCover{unknown,outside,unconditional};

// The original first wave checks whether its actual plane is behind the
// actor, whether the actor is exposed and whether the one-shot stage is
// unspent. For a late/rebound native guest, first establish a real ahead
// observation. Missing owner/cover or a source gap never applies a catch-up
// hit. A covered crossing does NOT spend the original first-wave stage.
class FirstWaveBook final{
    static constexpr std::size_t members=8;
    struct Stage{
        WaveOwner owner;std::uint64_t observation{};bool armed{},ready{},spent{};
    };
    std::optional<WaveBirth> birth_;
    std::optional<WavePlane> plane_;
    std::array<std::optional<Stage>,members> stages_{};
    std::uint64_t observation_{};
    // Checkpoint observation may run outside the native Lua owner thread.
    std::atomic<bool> held_{false};bool gap_{},consecutive_{};
    Stage* find(const WaveMember& member)noexcept{
        for(auto& row:stages_)if(row&&row->owner.member==member)return &*row;
        return nullptr;
    }
public:
    bool checkpoint_blocked()const noexcept{return held_.load(std::memory_order_acquire);}
    void reset_stock_world()noexcept{
        birth_.reset();plane_.reset();stages_={};observation_=0;gap_=consecutive_=false;
        held_.store(false,std::memory_order_release);
    }
    bool born(const WaveBirth& b)noexcept{
        if(!valid(b)||held_.load(std::memory_order_relaxed))return false;
        if(birth_&&(b.world.same_history(birth_->world)?
           (!b.world.transport_current(birth_->world)||b.serial<=birth_->serial||b.game<=birth_->game):
           !b.world.newer_history(birth_->world)))return false;
        // Publish the write fence BEFORE admitting this irreversible
        // non-persisted stage. Only its native owner reads the details.
        held_.store(true,std::memory_order_release);
        birth_=b;plane_.reset();stages_={};observation_=0;gap_=consecutive_=false;return true;
    }
    bool observe_plane(const WavePlane& p)noexcept{
        const auto refuse=[&]{gap_=true;return false;};
        if(!held_.load(std::memory_order_relaxed)||!birth_||!p.world.same_history(birth_->world)||!p.world.transport_current(birth_->world)||
           p.serial!=birth_->serial||p.tick<birth_->tick||p.tick>100000||p.game<birth_->game||!wave_coordinate(p.z)||observation_==UINT64_MAX)return refuse();
        // Pinned original moves the actual wave plane at 3 native metres
        // per observed relative game tick. Compare the original stock
        // Float32 vector component, not a received extrapolated plane.
        const float expected=static_cast<float>(double(birth_->origin)-double(p.tick-birth_->tick)*3.);
        if(p.z!=expected)return refuse();
        if(plane_&&(p.tick<=plane_->tick||p.game<=plane_->game||!p.world.transport_current(plane_->world)))return refuse();
        consecutive_=plane_&&!gap_&&p.tick==plane_->tick+1&&p.world==plane_->world;
        plane_=p;++observation_;gap_=false;return true;
    }
    bool observe_guest(const WaveOwner& owner,float z,WaveCover cover)noexcept{
        if(!held_.load(std::memory_order_relaxed)||!plane_||gap_||!owner.valid()||!wave_coordinate(z)||owner.epoch!=plane_->world.epoch||owner.world!=plane_->world.generation)return false;
        auto* row=find(owner.member);
        if(!row){for(auto& cell:stages_)if(!cell){cell=Stage{owner};row=&*cell;break;}}
        if(!row||row->spent||row->observation==observation_)return false;
        const bool current=row->owner.same_body(owner)&&owner.step>=row->owner.step&&consecutive_&&
            row->observation&&row->observation+1==observation_;
        if(!current)row->armed=false;
        row->owner=owner;row->observation=observation_;row->ready=false;
        // A two-centimetre conservative edge avoids minting a crossing from
        // the centimetre-quantized companion pose while retaining original
        // strict plane ordering for every unequivocal observed crossing.
        if(z<=plane_->z-.02f){row->armed=true;return false;}
        if(z<=plane_->z+.02f)return false;
        if(cover==WaveCover::unknown){row->armed=false;return false;}
        row->ready=row->armed&&cover==WaveCover::outside;return row->ready;
    }
    bool eligible(const WaveOwner& owner,const WavePlane& p)noexcept{
        const auto* row=find(owner.member);
        return held_.load(std::memory_order_relaxed)&&plane_&&!gap_&&plane_->world==p.world&&plane_->serial==p.serial&&plane_->tick==p.tick&&plane_->game==p.game&&plane_->z==p.z&&
            row&&!row->spent&&row->ready&&row->observation==observation_&&row->owner.same_body(owner)&&row->owner.step==owner.step;
    }
    bool settle(const WaveOwner& owner,const WavePlane& p,Result result)noexcept{
        if(!eligible(owner,p))return false;
        auto* row=find(owner.member);row->ready=false;
        if(result==Result::applied||result==Result::recovery){row->spent=true;row->armed=false;return true;}
        return result==Result::unavailable;
    }
    // Only the exact original manager's completed end_surge callback or a
    // successful stock load may release the non-persisted one-shot stage.
    // Transport loss/rebind and weather descriptor gaps cannot release it.
    bool end(std::uint32_t serial,std::uint64_t scene,std::uint64_t load)noexcept{
        if(!held_.load(std::memory_order_relaxed)||!birth_||!serial||serial!=birth_->serial||scene!=birth_->world.scene||load!=birth_->world.load)return false;
        plane_.reset();stages_={};gap_=consecutive_=false;
        held_.store(false,std::memory_order_release);return true;
    }
};
inline FirstWaveBook& first_wave_book(){static FirstWaveBook value;return value;}
}
