#pragma once
#include "oxrmp/local_lifetime.hpp"
#include <memory>
#include <optional>
#include <thread>
#if defined(OXRMP_PREPARED_GUEST_BODY)
#include "oxrmp/native_guest_actor.hpp"
#include "prepared_guest_body_config.hpp"
#include "prepared_guest_game_seed.hpp"
#endif

class CActor;
class IGame_Level;
class IGame_Persistent;
class CInifile;
class CObjectSpace;
class CObjectList;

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
#if defined(OXRMP_PREPARED_GUEST_BODY)
    struct Body {
        std::uint64_t serial{};
        CObjectSpace* space{};CObjectList* objects{};
        native_guest_actor::View host;
        body_config::Config config;
        std::uint16_t material{},default_material{};
        float damage{};
        bool active{};
    };
    std::optional<Body> body_;
    std::optional<guest_game::Seed> physics_seed_;
#endif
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
#if defined(OXRMP_PREPARED_GUEST_BODY)
    struct BodySnapshot {
        std::array<float,3> foot, model_forward, view_direction;
        float health{};
    };
    // Only the explicit exact native world owner may present this verified
    // pending receipt; no scene ID, stock player registration or solver.
    bool open_body(std::uint64_t serial,CObjectSpace&,CObjectList&,const Witness&,const lifetime::Mark& game,
        const guest_game::Seed&,const native_guest_actor::View&);
    std::optional<BodySnapshot> body_snapshot(const native_guest_actor::View&)const noexcept;
    bool close_body()noexcept;
#endif
    // Fence immediately even when renderer callbacks defer physical teardown.
    void invalidate() noexcept{birth_.retire();}
    void clear() noexcept;
};
}
