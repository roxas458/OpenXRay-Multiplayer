#pragma once
#if defined(OXRMP_NATIVE_GUEST_HOST_PARTICIPANT_FIXTURE)
#include "oxrmp/native_guest_actor.hpp"
#include "pending_resident_book.hpp"
#include "native_host_participant_bank.hpp"
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
#include "managed_avatar.hpp"
#include "oxrmp/native_pm_presentation.hpp"
#include "managed_medkit.hpp"
#include "oxrmp/managed_wound.hpp"
#include "oxrmp/managed_metabolism.hpp"
#include "oxrmp/managed_survival.hpp"
#include "managed_sleep_condition.hpp"
#include "oxrmp/managed_medusa_belt.hpp"
namespace oxrmp::guest_motion {struct SolvedBody;}
namespace oxrmp::managed_projectile {struct Impact;struct ArmorImpact;}
namespace oxrmp::managed_zone_damage {struct Impact;}
namespace oxrmp::managed_scripted_emission {struct Readback;}
namespace oxrmp::managed_consumable {struct Recipe;}
namespace oxrmp::managed_pstor {class Store;}
#endif
#include <thread>
#include <array>
#include <functional>
class CActor;
class CCustomOutfit;
class CSE_Abstract;
class CSE_ALifeCreatureActor;
class CSE_ALifeItem;
class xrClientData;
class IGame_Persistent;
class CInifile;
class CLevel;
class IRenderVisual;
namespace oxrmp::managed_supply {class StockRuck;class LocalJacket;}
namespace oxrmp::native_guest {
class Registry;
// Exact native host scene ownership, NOT native gameplay admission. Only the
// owner Registry can allocate, register, sample and erase this actual CActor.
// A stock CActor owns a distinct real CInventory; no stock actor singleton,
// ALife, ASPLAYER, net_Ready, native packet, solver or Lua transition here.
class HostParticipant final {
    friend class Registry;
    using Observation=native_guest_actor::Observation;
    const std::thread::id thread_=std::this_thread::get_id();
    const observer_control::Scope scope_;
    const CSE_Abstract* const entity_;
    const xrClientData* const native_client_;
    const xrClientData* const story_client_;
    const lifetime::Mark registry_,row_,client_;
    const Observation identity_;
    IGame_Persistent* const persistent_;
    const CInifile* const settings_;
    CActor* actor_{};
    bool registered_=false,owner_claimed_=false;
    static participant_ownership::Owners<HostParticipant>& owner_bank() noexcept;
    participant_ownership::Source owner_source() const noexcept;
    bool reserve_owner(CLevel&);
    bool owner_bank_exact(CLevel&) const noexcept;
    bool release_owner() noexcept;
    bool base_owners_distinct() const noexcept;
    // Native local actor identity is distinct from the committed CSE/owner
    // marks. Mint only after actual exact native scene row insertion.
    std::optional<lifetime::Owner> actor_life_;
    std::optional<lifetime::Mark> actor_witness()const noexcept;
#if defined(OXRMP_NATIVE_GUEST_HOST_RESOURCES_FIXTURE)
    struct Resources;
    std::unique_ptr<Resources> resources_;
    // Dormant controller resource witness only, NOT an active body or solver
    // admission. A future body/role has its own independently proven mark.
    std::optional<lifetime::Owner> controller_life_;
    std::optional<lifetime::Mark> controller_resource_witness()const noexcept;
    bool resource_busy_=false;
    bool prepare_resources();
    bool refresh_resources();
    bool resources_intact()const noexcept;
    bool foreign_visual(const IRenderVisual*)const noexcept;
    bool resource_owners_distinct()const noexcept;
    bool close_resources()noexcept;
#endif
#if defined(OXRMP_NATIVE_GUEST_HOST_BODY_FIXTURE)
    // Bootstrap physical owner: independently minted only after the actual
    // exact ordinary stock solver body/index has been registered. No role
    // grant or stock gameplay Ready from this mark or the static-only sample.
    managed_supply::StockRuck* ruck_{}; // non-owning: exact mutable Registry::Row bag; cleared before teardown
    u32& managed_balance();
    std::optional<lifetime::Owner> active_body_life_;
    lifetime::Mark active_role_;
    bool active_body_bound_=false;
    struct ActiveSample {companion_input::BodyPose body;std::int16_t pitch;std::uint64_t step;double path_distance;std::optional<managed_avatar::Frame> rig;};
    std::optional<ActiveSample> active_sample_;
    bool activate_body(const lifetime::Mark& managed_role);
    bool jacket_skin_preflight(managed_supply::LocalJacket&,const CSE_ALifeItem&,u16,const std::function<bool(bool)>& slot,bool& inverse_fault,
        const std::function<bool(const personal::NativeWornOutfit&)>& inspect={},bool retain=false);
    const CCustomOutfit* committed_jacket()const noexcept;
    std::optional<personal::NativeWornOutfit> worn_jacket_identity(managed_supply::LocalJacket&,const CSE_ALifeItem&,u16)const noexcept;
    bool return_original_jacket_skin(const std::function<bool()>& inspect={})noexcept;
    bool jacket_skin_remove(managed_supply::LocalJacket&,const CSE_ALifeItem&,u16,const std::function<bool(bool)>& slot,
        bool& inverse_fault,const std::function<bool()>& inspect);
    bool checkpoint_resources_clear()const noexcept;
    using WornStaticApply=std::function<bool(float,const std::array<float,3>&)>;
    bool apply_static_impact(u64 after,u64 step,bool eligible,const WornStaticApply& worn={});
    bool prepare_worn_static_damage(const CCustomOutfit* armor);
    bool apply_worn_static_damage(float,const std::array<float,3>&,const managed_projectile::ArmorImpact&,bool& attempted);
    bool medkit_condition(bool continuation=false,const CCustomOutfit* armor=nullptr)const noexcept;
    bool apply_managed_medkit_health(float amount,bool continuation=false);
    bool medkit_treatment_ready(const managed_medkit::Recipe&,const CCustomOutfit* armor=nullptr)const noexcept;
    bool apply_medkit_treatment(const managed_medkit::Recipe&,const CCustomOutfit* armor=nullptr);
    managed_medkit::WoundRestore wound_medicine_;
    const CCustomOutfit* worn_medicine_armor_{}; // pointer identity only, always reborrow committed_jacket()
    lifetime::Mark worn_medicine_role_;
    u16 worn_medicine_belt_{}; // actual exact logical V13 child; only exact paid original food or medicine
    bool worn_medicine_radiation_paid_{}; // actual stock antirad timer, never a belt dose
    int damage_difficulty_=-1;
    bool prepare_damage_difficulty();
    bool prepare_damage_bones(const CCustomOutfit* armor=nullptr);
    bool prepare_projectile_damage(const CCustomOutfit* armor=nullptr);
    bool prepare_melee_damage(const CCustomOutfit* armor=nullptr);
    bool melee_motion_ready(u64)const noexcept;
    bool prepare_zone_damage(ALife::EHitType,const CCustomOutfit* armor=nullptr,bool stock_field=false);
    bool apply_zone_damage(const managed_zone_damage::Impact&,const managed_projectile::ArmorImpact* armor=nullptr,bool* attempted=nullptr);
    bool apply_zone_motion(const managed_zone_damage::Impact&,u64);
    bool scripted_emission_ready(const CCustomOutfit* armor=nullptr);
    bool apply_scripted_emission(float,managed_scripted_emission::Readback&);
    bool scripted_telepatic_ready(const CCustomOutfit* armor=nullptr);
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    bool cop_terminal_ready(u64);
    bool apply_cop_terminal(u64,managed_scripted_emission::Readback&);
    bool cop_marked_ready(u64);
    bool apply_cop_marked(u64,managed_scripted_emission::Readback&);
#endif
    bool apply_scripted_telepatic(float,managed_scripted_emission::Readback&,bool first_wave,const managed_projectile::ArmorImpact* armor=nullptr,bool* attempted=nullptr,bool protected_zero=false);
    bool apply_projectile_damage(const managed_projectile::Impact&,const managed_projectile::ArmorImpact* armor=nullptr,bool* attempted=nullptr);
    // Actual clock-owned durable wound state, never an action permission.
    bool damage_wound_owner(const CCustomOutfit* armor=nullptr)const noexcept;
    std::optional<managed_wound::Snapshot> capture_wounds(u64 step,const CCustomOutfit* armor=nullptr)const noexcept;
    bool restore_wounds(u64 step,const managed_wound::Snapshot&)noexcept;
    bool advance_wound_clock(u64 step)noexcept;
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    lifetime::Mark material_radiation_body_,material_radiation_role_;
    u64 material_radiation_step_{}; // actual consumed own native solve, not game time
    // Private continuation for ONE real contact dose. Only the exact
    // currently consumed native sample can invoke its condition receiver.
    using MaterialDose=std::function<bool(const managed_projectile::ArmorImpact&,bool&)>;
    using MaterialWear=std::function<bool(float,const MaterialDose&)>;
    bool apply_material_radiation(u64 after,u64 step,const std::function<bool()>& custody,const MaterialWear& worn_material={})noexcept;
#endif
    std::optional<managed_metabolism::Snapshot> capture_metabolism(u64 step,const CCustomOutfit* armor=nullptr)const noexcept;
    bool restore_metabolism(u64 step,const managed_metabolism::Snapshot&)noexcept;
    std::optional<u32> capture_psy(u64 step,const CCustomOutfit* armor=nullptr)const noexcept;
    bool restore_psy(u64 step,u32 word)noexcept;
    std::unique_ptr<managed_pstor::Store> survival_pstor_; // only this exact role, never db.actor
    std::optional<std::optional<managed_survival::Snapshot>> capture_survival_info(u64 step)const noexcept;
    bool bind_survival_info(u64 step,const std::optional<managed_survival::Snapshot>& saved,bool fresh)noexcept;
    void reset_survival_info()noexcept;
    std::optional<managed_metabolism::SupplyEffect> preview_metabolism_supply(u64 step,const managed_consumable::Recipe&,const CCustomOutfit* armor=nullptr)const noexcept;
    bool apply_metabolism_supply(u64 step,const managed_consumable::Recipe&,const managed_metabolism::SupplyEffect&,const CCustomOutfit* armor=nullptr)noexcept;
    // One staged private sleep receipt. No arbitrary clock, power or health
    // write API: only Registry's exact original stock clock transaction calls.
    struct SleepCondition {
        lifetime::Mark body,role;
        u64 step{},before{},consumed{};
        u8 hours{};
        managed_sleep_condition::Source source;
        bool durable_psy{};
        u16 belt{};std::optional<managed_medusa_belt::Clock> belt_clock;
        const CCustomOutfit* armor{}; // actual committed private outfit, reborrow before the stock skip
    };
    std::optional<SleepCondition> sleep_condition_;
    bool prepare_sleep(u64 step,u8 hours,u64 before_game,std::optional<u32> saved_psy,u16 belt,const std::optional<managed_medusa_belt::Clock>& clock) noexcept;
    bool commit_sleep(u64 step,u64 before_game,u64 after_game,std::optional<u32>& resulting_psy,std::optional<managed_medusa_belt::Clock>& resulting_clock) noexcept;
    void cancel_sleep() noexcept {sleep_condition_.reset();}
    bool metabolism_clock_bound_{}; // shared genuine wound/game clock, no independent time source
    bool psy_clock_bound_{}; // exact known V6 psyche uses the SAME consumed condition clock
    bool wound_clock_current(u64 step)const noexcept;
    u64 wound_clock_step_{},wound_clock_game_{};
    bool wound_clock_bound_{};
    u16 projectile_bones_{};
    std::array<float,64> projectile_health_{},projectile_wound_{};
    bool body_native_exact(u64& step)const noexcept;
    bool active_body_intact()const noexcept;
    std::optional<lifetime::Mark> active_body_witness()const noexcept;
    std::optional<ActiveSample> observe_body(const guest_motion::SolvedBody&);
    void note_paid_pm(u64 step,bool reload,bool empty_reload)noexcept;
    std::optional<native_pm_presentation::Sample> paid_pm_presentation()const noexcept;
    std::optional<float> private_weapon_accuracy(u64 step)const noexcept; // exact current readback, not shot authority
#if defined(OXRMP_NATIVE_GUEST_HOST_CONTACT_FIXTURE)
    bool managed_admission_preflight(HostParticipant* const*,u32)const noexcept;
    bool primary_motion_pair(bool arm)const noexcept;
#endif
    bool close_body()noexcept;
#endif
    HostParticipant(observer_control::Scope,const CSE_Abstract*,const xrClientData*,const xrClientData*,
        lifetime::Mark,lifetime::Mark,lifetime::Mark,Observation);
    CLevel* anchor()const noexcept;
    bool base_dormant()const noexcept;
    bool dormant()const noexcept;
    static std::unique_ptr<HostParticipant> create(observer_control::Scope,const CSE_Abstract*,const xrClientData*,
        const xrClientData*,lifetime::Mark,lifetime::Mark,lifetime::Mark,const Observation&);
    bool attach();
    bool linked()const noexcept;
    bool refresh(const Observation&);
    bool matches(const Observation&)const noexcept;
    bool close()noexcept;
public:
    ~HostParticipant();
    HostParticipant(const HostParticipant&)=delete;
    HostParticipant& operator=(const HostParticipant&)=delete;
};
}
#endif
