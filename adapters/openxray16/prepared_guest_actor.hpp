#pragma once
#include "oxrmp/local_lifetime.hpp"
#include <memory>
#include <optional>
#include <thread>

class CActor;
class IGame_Level;
class IGame_Persistent;
class CInifile;

namespace oxrmp::guest_game { class Prepared; struct Seed; }

namespace oxrmp::guest_actor {
// Owns an *unregistered* real native CActor resource candidate. A birth mark
// means only that the detached camera/condition (and optionally dormant
// physics resources) exist, not host membership,
// level admission, an installed actor, stock HUD or scheduler permission.
// There is deliberately no accessor for the CActor and no gameplay caller.
// Main/UI owner thread only; clear before changing/destroying the level.
class Prepared final {
    IGame_Persistent* persistent_{};
    IGame_Level* level_{};
    CActor* actor_{};
    const CInifile* settings_{};
    mutable lifetime::Owner birth_;
    const std::thread::id thread_=std::this_thread::get_id();
    const void* condition_{};
    const void* camera_{};
    lifetime::Mark game_;
    bool physics_{};
    bool physics_intact()const noexcept;
    Prepared();
public:
    using Witness=lifetime::Mark;
    Prepared(const Prepared&)=delete;
    Prepared& operator=(const Prepared&)=delete;
    ~Prepared();
    static std::unique_ptr<Prepared> allocate();
    bool unregistered() const noexcept;
    std::optional<Witness> witness() const noexcept;
    bool matches(const Witness&) const noexcept;
    // Only the explicit full-source physics resource fixture. Does not
    // activate a physics world, body, stock Game, renderer or registration.
    bool prepare_physics(const guest_game::Prepared&,const guest_game::Seed&);
    bool physics_prepared()const noexcept;
    // Fence immediately even when renderer callbacks defer physical teardown.
    void invalidate() noexcept{birth_.retire();}
    void clear() noexcept;
};
}
