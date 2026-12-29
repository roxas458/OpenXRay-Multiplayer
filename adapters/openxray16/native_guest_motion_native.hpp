#pragma once
#include "native_guest_motion.hpp"
#include "oxrmp/native_solved_body.hpp"
#include "guest_story_native.hpp"
#include <array>
#include <memory>
#include <thread>

namespace oxrmp::guest_motion {
struct SolvedBody {
    companion_input::BodyPose body;
    std::int16_t pitch{};
    std::array<float,3> velocity{},dimensions{};
    float wheel_radius{},step_seconds{};
    double elapsed_seconds{}; // actual completed ordinary solver duration, never frame/wall clock
    Box stance=Box::standing;
    bool jumping{},moving{},grounded{},at_wall{},support_contact{};
    // Grounded/at_wall = stock control environment, not a floor assertion.
    // Positive support_contact requires actual contact in this same processed
    // body step. A sleeping body can retain an earlier real body_step.
    std::uint64_t step{},body_step{};
    native_solved_body::HudMotion hud_motion=native_solved_body::HudMotion::unknown;
};
// Only the exact managed native host participant owner is the caller.
// This control owner never registers/adopts a CActor, installs scheduler
// callbacks, opens a socket, accepts a stock packet or creates a pose.
// The provisioning witness independently proves real protected native owner,
// body/resource lifetime and sole movement ownership (ordinary stock actor
// motion excluded); only neutral input before actual local OV4 ACK. Guest
// input arrives as exact Endpoint-minted own-role receipt, never directly.
class HostController final {
    struct State;
    std::unique_ptr<State> state_;
    const std::thread::id thread_=std::this_thread::get_id();
    bool used_{}; // single-use exact native controller lifetime
public:
    HostController();HostController(const HostController&)=delete;HostController& operator=(const HostController&)=delete;
    ~HostController();
    bool open(const guest_story::Book::Ticket&,const guest_story::Book::Witness& owner_current);
    bool submit(const native_guest_motion::AcceptedWish&,const guest_story::Book::Ticket&,const guest_story::Book::Witness& owner_current);
    // Owner-thread native frame only, before ordinary active solver step.
    // The contact-matched kit can use a separate exact stance witness for
    // a same-radius stock capsule change. No dynamic probe/freeze or warp.
    bool drive(const guest_story::Book::Ticket&,const guest_story::Book::Witness& owner_current,
               const guest_story::Book::Witness& stance_phase={});
    // Read actual stock solved state only after the actual solver advances.
    // No command/wished pose is ever a host authority acknowledgement.
    std::optional<SolvedBody> observe(const guest_story::Book::Ticket&,const guest_story::Book::Witness& owner_current);
    // Only the Registry's exact original CMincer source supplies this
    // owner-local stock control force. Pending work blocks a new checkpoint.
    bool queue_zone_pull(CActor&,std::uint64_t step,std::uint64_t serial,const std::array<float,3>& force);
    // Called after the actual Wound condition transaction by that same
    // Registry owner. The original impulse may remain active across solves.
    bool apply_melee_impulse(CActor&,std::uint64_t step,std::uint64_t serial,const std::array<float,3>& direction,float impulse);
    bool zone_pull_pending()const noexcept; // all owned native external force/impulse work
    // After this actual solved step is published and acknowledged motion
    // is independently current, update only the private native stamina.
    bool stamina(const guest_story::Book::Ticket&,const guest_story::Book::Witness& owner_current,std::uint64_t step);
    // Synchronous before native lease/world/actor loss, while ownership still
    // proves valid. If false, do NOT keep the body in the solver: the actual
    // native owner must tear down its lifetime, then retire_after_detach() after actual body/actor/protected row removal.
    bool close(const guest_story::Book::Ticket&,const guest_story::Book::Witness& owner_current)noexcept;
    bool retire_after_detach()noexcept;
};
}
