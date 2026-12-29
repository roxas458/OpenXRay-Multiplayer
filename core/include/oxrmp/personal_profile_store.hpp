#pragma once
#include "oxrmp/personal_profile.hpp"
#include <filesystem>
#include <functional>

namespace oxrmp::personal {
// Only a future trusted enrollment decision may select first. An absent,
// corrupted or foreign record on reconnect is NEVER a reason to grant a kit.
enum class Arrival { first,returning };
enum class StarterKit { standard, managed_supplies, managed_armed };
inline bool managed_kit(StarterKit kit) noexcept{return kit==StarterKit::managed_supplies||kit==StarterKit::managed_armed;}
inline State managed_recipe(StarterKit kit){return kit==StarterKit::managed_armed?managed_armed_starter():managed_starter();}
enum class Status { created,restored,updated,missing,conflict,invalid,unreadable,unavailable,full };
struct Result {Status status;std::optional<Record> record{};};
// Immutable common-save group. A caller must already possess the native save
// witness and trust the local member roster. IDs identify bytes; they are not
// credentials. No per-person profile is rewritten and a read never mints gear.
struct CheckpointKey {std::uint64_t level{},receipt{},byte_count{};};
struct CheckpointMember {Binding key;std::uint32_t expected_revision{};State state;};
struct CheckpointResult {Status status;std::vector<CheckpointMember> members{};};
class Store {
    std::filesystem::path root_; // locally configured private application directory
    Result access(const Binding&,Arrival,const State*,std::uint32_t,StarterKit) const noexcept;
public:
    explicit Store(std::filesystem::path trusted_local_root):root_(std::move(trusted_local_root)){}
    std::filesystem::path file_for(const Binding&) const;
    std::filesystem::path checkpoint_file(const Profile&,Guid,CheckpointKey) const;
    CheckpointResult seal_checkpoint(const Profile&,Guid,CheckpointKey,const std::vector<CheckpointMember>&) const noexcept;
    // Durable initial publication only: native admission must independently
    // prove the complete, live, authenticated cohort on this same thread.
    // A previous or partially written namespace is never resumed here.
    CheckpointResult create_first_armed_group(const Profile&,Guid,CheckpointKey,const std::vector<Binding>&,
        const std::function<bool()>& current) const noexcept;
    CheckpointResult load_checkpoint(const Profile&,Guid,CheckpointKey) const noexcept;
    // Per-campaign private root only. Verify the ENTIRE already existing
    // independent profile roster (no omitted/extra/corrupt record), and exact
    // immutable source group, against the locally approved stable members.
    // An approved but not yet enrolled member has no profile; no starter or
    // per-member rewrite is performed. These helpers are not admission.
    CheckpointResult load_closed_checkpoint(const Profile&,Guid,CheckpointKey,const std::vector<Guid>& approved) const noexcept;
    CheckpointResult copy_closed_checkpoint(const Profile& profile,Guid campaign,CheckpointKey source,CheckpointKey destination,
        const std::vector<Guid>& approved,const std::vector<CheckpointMember>& expected) const noexcept{
        return copy_closed_checkpoint(profile,profile,campaign,source,destination,approved,expected);
    }
    // Same exact campaign identity, independently proven destination level.
    // The durable member IDs never change with a level's adapter name.
    CheckpointResult copy_closed_checkpoint(const Profile& source_profile,const Profile& destination_profile,Guid,
        CheckpointKey source,CheckpointKey destination,const std::vector<Guid>& approved,
        const std::vector<CheckpointMember>& expected) const noexcept;
    // Actual independently audited live/retired bag overlays. Verify the complete
    // previous group and every independent profile under the same store lock;
    // only a new immutable common checkpoint key may contain the new states.
    CheckpointResult seal_closed_checkpoint(const Profile& profile,Guid campaign,CheckpointKey source,CheckpointKey destination,
        const std::vector<Guid>& approved,const std::vector<CheckpointMember>& expected,
        const std::vector<CheckpointMember>& audited) const noexcept{
        return seal_closed_checkpoint(profile,profile,campaign,source,destination,approved,expected,audited);
    }
    // The local stock arrival writer independently proves a different
    // destination level. Only the exact same campaign/manifest members may
    // be carried, with the old immutable image and every profile untouched.
    CheckpointResult seal_closed_checkpoint(const Profile& source_profile,const Profile& target_profile,Guid,
        CheckpointKey source,CheckpointKey destination,const std::vector<Guid>& approved,
        const std::vector<CheckpointMember>& expected,const std::vector<CheckpointMember>& audited) const noexcept;
    // A genuinely new authenticated stock trial after an existing campaign.
    // The local native writer supplies a distinct verified stock key and an
    // exact audited standard starter. The old immutable group and every
    // existing profile stay untouched; never infer a first member from a
    // damaged/missing returning profile or incomplete roster.
    CheckpointResult seal_closed_checkpoint_enroll(const Profile&,Guid,CheckpointKey source,CheckpointKey destination,
        const std::vector<Guid>& approved,const std::vector<CheckpointMember>& expected,
        const std::vector<CheckpointMember>& audited,const CheckpointMember& first)const noexcept;
    Result join(const Binding& key,Arrival arrival,StarterKit kit=StarterKit::standard) const noexcept{return access(key,arrival,nullptr,0,kit); }
    // Caller presents the revision it actually observed. This API has no reset,
    // undo or "overwrite whatever exists" mode.
    Result update(const Binding& key,std::uint32_t expected,const State& state) const noexcept{
        return access(key,Arrival::returning,&state,expected,StarterKit::standard);
    }
};
}
