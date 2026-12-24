#pragma once
#include "prepared_guest_game_seed.hpp"
#include "oxrmp/local_lifetime.hpp"
#include <thread>
#include <memory>
#include <optional>
class IGame_Level;
class IGame_Persistent;
class CInifile;
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
class CLevel;
namespace oxrmp::guest_actor { class Prepared; }
#endif
namespace oxrmp::guest_game {
// This is a genuine stock single-player-typed client Game resource in the
// matched full-source fixture only. It has a private stock local_player,
// no registered scheduler, stock UI, profile access or native connection.
// It exposes no Game pointer and cannot be attached to CLevel::game.
// No runtime code currently calls allocate; a real owner/clock receipt and
// actual actor/physics/registry transaction must come before Game admission.
class Prepared final {
    class Dormant;
    std::unique_ptr<Dormant> game_;
    IGame_Persistent* persistent_{};
    IGame_Level* level_{};
    const CInifile* settings_{};
    Seed seed_;
    const std::thread::id thread_=std::this_thread::get_id();
    mutable lifetime::Owner life_;
    mutable bool fenced_{};
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
    CLevel* attached_level_{};
#endif
    void retire()const noexcept{fenced_=true;life_.retire();}
    explicit Prepared(const Seed&);
public:
    Prepared(const Prepared&)=delete;
    Prepared& operator=(const Prepared&)=delete;
    ~Prepared();
    static std::unique_ptr<Prepared> allocate(const Seed&);
    // Observe the actual native state through IGameState and game_PlayerState.
    // This is a resource observation, NOT a connected or enrolled player.
    struct Observation {
        std::uint16_t local_actor=UINT16_MAX;
        std::uint32_t local_client{};
        ClockSample clock;
    };
    std::optional<Observation> observe()const noexcept;
    bool matches(const Seed&)const noexcept;
    std::optional<lifetime::Mark> witness(const Seed&)const noexcept;
#if defined(OXRMP_PERSISTENT_GUEST_FRONTEND)
    // Install the real local Game resource on the actual restrictive Level
    // ONLY after exact protected CActor/body registration. The native local
    // PlayerState remains SKIP/not connected/not ready and not a stock packet
    // receiver. No host story actor or local task store is installed.
    bool attach_frontend(CLevel&,guest_actor::Prepared&,const Seed&,const ClockSample&);
    bool attached_current(const Seed&)const noexcept;
    bool refresh_frontend(const Seed&,const ClockSample&);
    bool detach_frontend()noexcept;
#endif
    void invalidate()const noexcept{retire();}
    void clear()noexcept;
};
}
