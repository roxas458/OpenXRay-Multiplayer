#pragma once
#include <array>
#include <memory>
#include <optional>
#include <utility>
#include <cstdint>
#include <string>
#include <string_view>
class CGameObject;
class CActor;
class IGameObject;
namespace oxrmp { namespace guest_story { struct Scope; } namespace native_guest_dialogue { class Accepted; } namespace personal { class Binding; } namespace checkpoint_transfer { class NativeReceipt; } }
class CDialogScriptHelper;
class CPhraseDialog;

// Compatibility metadata only: the original member-side guide utterance
// requests its real source-owned scenario save before the subsequent NPC
// can set a travel flag, take a fee, or start a cutscene. No named save is
// synthesized from network data and no code here can initiate a route.
namespace oxrmp::stock_route_autosave {
struct Rule {
    std::string_view topic,phrase,source_level,profile,callback,translation;
    unsigned xml,begin,end;
};
inline constexpr std::array<Rule,11> rules{{
    {"zat_b215_stalker_guide_to_zaton","11","jupiter","zat_b215_stalker_guide","save_uni_travel_jup_to_zat","st_save_uni_travel_jup_to_zat",1,29711,29795},
    {"zat_b215_stalker_guide_to_zaton","21","jupiter","zat_b215_stalker_guide","save_uni_travel_jup_to_zat","st_save_uni_travel_jup_to_zat",1,29711,29795},
    {"zat_b215_stalker_guide_to_pripyat","41","zaton","zat_b215_stalker_guide","save_uni_travel_zat_to_pri","st_save_uni_travel_zat_to_pri",1,29557,29641},
    {"zat_b215_stalker_guide_to_pripyat","51","zaton","zat_b215_stalker_guide","save_uni_travel_zat_to_pri","st_save_uni_travel_zat_to_pri",1,29557,29641},
    {"zat_b215_stalker_guide_to_jupiter","11","zaton","zat_b215_stalker_guide","save_uni_travel_zat_to_jup","st_save_uni_travel_zat_to_jup",1,29403,29487},
    {"zat_b215_stalker_guide_to_jupiter","21","zaton","zat_b215_stalker_guide","save_uni_travel_zat_to_jup","st_save_uni_travel_zat_to_jup",1,29403,29487},
    {"jup_b43_stalker_assistant_guide_to_jupiter","11","pripyat","jup_b43_stalker_assistant","save_uni_travel_pri_to_jup","st_save_uni_travel_pri_to_jup",2,30173,30257},
    {"jup_b43_stalker_assistant_guide_to_pripyat","11","jupiter","jup_b43_stalker_assistant","save_uni_travel_jup_to_pri","st_save_uni_travel_jup_to_pri",2,29865,29949},
    {"jup_b43_stalker_assistant_guide_to_zaton","21","pripyat","jup_b43_stalker_assistant","save_uni_travel_pri_to_zat","st_save_uni_travel_pri_to_zat",2,30019,30103},
    {"jup_b15_zulus_go_to_pripyat","1","jupiter","jup_b15_zulus","save_jup_b218_travel_jup_to_pas","st_save_jup_b218_travel_jup_to_pas",2,30332,30421},
    {"jup_b15_zulus_go_to_pripyat","2","jupiter","jup_b15_zulus","save_jup_b218_travel_jup_to_pas","st_save_jup_b218_travel_jup_to_pas",2,30332,30421}
}};
inline const Rule* find(std::string_view topic,std::string_view phrase)noexcept{
    for(const auto& r:rules)if(r.topic==topic&&r.phrase==phrase)return &r;
    return nullptr;
}
// Exact original assistant guide branches. Free departure can continue
// immediately; the paid return requires a new authenticated role on the
// exact just-written pre-fee common checkpoint.
inline constexpr std::string_view remote_topic="jup_b43_stalker_assistant_guide_to_jupiter";
inline constexpr std::string_view remote_flag="jup_b43_teleport_actor_from_pripyat_to_jupiter";
inline constexpr std::string_view remote_reply="111";
inline constexpr std::string_view remote_known="pri_a16_stalker_guide_met";
inline constexpr std::string_view route_profile="jup_b43_stalker_assistant";
inline constexpr std::string_view paid_topic="jup_b43_stalker_assistant_guide_to_pripyat";
inline constexpr std::string_view paid_flag="jup_b43_teleport_actor_from_jupiter_to_pripyat";
inline constexpr std::string_view paid_callback="dialogs_jupiter.pay_cost_to_guide_to_pripyat";
inline constexpr std::string_view zulus_topic="jup_b15_zulus_go_to_pripyat";
inline constexpr std::string_view zulus_flag="jup_b218_gather_squad_complete";
inline constexpr std::string_view zulus_start="jup_b15_zulus_about_dialog";
inline constexpr std::string_view zulus_setup="jup_b15_zulus_setup";
inline constexpr std::string_view zulus_finished_intro="jup_b15_cameff_end";
inline constexpr bool npc_save(const Rule& r)noexcept{return r.topic==zulus_topic;}

inline constexpr std::uint32_t paid_fee=5000;
inline constexpr std::string_view pilot_start="zat_b215_stalker_guide_start",pilot_met="zat_b215_first_meet";
inline constexpr std::string_view pilot_maps="zat_b215_gave_maps",pilot_known="zat_b215_asked_about_locations";
inline constexpr std::string_view to_jupiter="zat_b215_stalker_guide_to_jupiter",to_zaton="zat_b215_stalker_guide_to_zaton";
inline constexpr std::string_view to_pripyat="zat_b215_stalker_guide_to_pripyat",return_zaton="jup_b43_stalker_assistant_guide_to_zaton";
inline constexpr bool pilot_route(std::string_view topic)noexcept{return topic==to_jupiter||topic==to_zaton||topic==to_pripyat;}
inline constexpr bool remote_route(std::string_view topic)noexcept{return topic==remote_topic||topic==paid_topic||topic==return_zaton||topic==zulus_topic||pilot_route(topic);}
// All paid guide terms are closed host-owned constants. Some original
// names/labels misstate the real charge: preserve the *actual* Lua values,
// including the Pripyat assistant's higher wallet eligibility threshold.
struct Fare {
    std::string_view topic;const char *section,*flag,*enough,*poor,*callback,*offer,*choose,*decline,*finish;
    std::uint32_t price,threshold;
    const char* decline_reply{};bool close_first{};
};
inline constexpr Fare garik_fare{paid_topic,"jup_b43_stalker_assistant",paid_flag.data(),
    "dialogs_jupiter.jup_b43_actor_has_5000_money","dialogs_jupiter.jup_b43_actor_do_not_has_5000_money",paid_callback.data(),"1","11","12","111",paid_fee,paid_fee,"121"};
inline constexpr Fare pilot_fare(std::string_view topic,const char* section,const char* flag,bool maps)noexcept{
    const auto price=maps?1000u:3000u;
    return {topic,section,flag,maps?"dialogs_zaton.zat_b215_actor_has_money_poor":"dialogs_zaton.zat_b215_actor_has_money_rich",
        maps?"dialogs_zaton.zat_b215_actor_has_no_money_poor":"dialogs_zaton.zat_b215_actor_has_no_money_rich",
        maps?"dialogs_zaton.zat_b215_relocate_money_poor":"dialogs_zaton.zat_b215_relocate_money_rich",
        maps?"2":"1",maps?"21":"11",maps?"23":"13",maps?"211":"111",price,price};
}
inline constexpr Fare pilot_pripyat(bool maps)noexcept{
    const auto price=maps?4000u:6000u;
    // Both stock insufficient-funds rows call the *poor* Pripyat predicate.
    return {to_pripyat,"zat_b215_stalker_guide_zaton","zat_b215_guide_to_pripyat",
        maps?"dialogs_zaton.zat_b215_actor_has_money_poor_pripyat":"dialogs_zaton.zat_b215_actor_has_money_rich_pripyat",
        "dialogs_zaton.zat_b215_actor_has_no_money_poor_pripyat",
        maps?"dialogs_zaton.zat_b215_relocate_money_poor_pripyat":"dialogs_zaton.zat_b215_relocate_money_rich_pripyat",
        maps?"5":"4",maps?"51":"41",maps?"53":"43",maps?"511":"411",price,price,nullptr,true};
}
inline constexpr Fare garik_zaton(bool maps)noexcept{
    return {return_zaton,"jup_b43_stalker_assistant_pri","jup_b43_teleport_actor_from_pripyat_to_zaton",
        "dialogs_pripyat.jup_b43_actor_has_10000_money","dialogs_pripyat.jup_b43_actor_do_not_has_10000_money",
        "dialogs_pripyat.pay_cost_to_guide_to_zaton",maps?"3":"2","21","22","211",maps?1000u:3000u,maps?3000u:5000u,"221"};
}
inline constexpr std::array<Fare,8> pilot_fares{{
    pilot_fare(to_jupiter,"zat_b215_stalker_guide_zaton","zat_b215_guide_to_jupiter",false),
    pilot_fare(to_jupiter,"zat_b215_stalker_guide_zaton","zat_b215_guide_to_jupiter",true),
    pilot_fare(to_zaton,"zat_b215_stalker_guide_jupiter","zat_b215_guide_to_zaton",false),
    pilot_fare(to_zaton,"zat_b215_stalker_guide_jupiter","zat_b215_guide_to_zaton",true),
    pilot_pripyat(false),pilot_pripyat(true),garik_zaton(false),garik_zaton(true)
}};
inline constexpr const Fare* fare(std::string_view topic,bool maps)noexcept{
    return topic==paid_topic?&garik_fare:topic==to_jupiter?&pilot_fares[maps?1:0]:topic==to_zaton?&pilot_fares[maps?3:2]:
        topic==to_pripyat?&pilot_fares[maps?5:4]:topic==return_zaton?&pilot_fares[maps?7:6]:nullptr;
}
inline constexpr bool funded(const Fare& t,std::uint32_t money)noexcept{return t.price<=t.threshold&&money>=t.threshold;}
// Exact authored action order differs by destination. Do not waive the
// native close or permit repeated/early payment for a close-first term.
inline constexpr bool fee_turn(const Fare& t,bool claimed,bool paid,bool closed)noexcept{return !claimed&&!paid&&closed==t.close_first;}
inline constexpr bool close_turn(const Fare& t,bool claimed,bool paid,bool closed)noexcept{return !closed&&(t.close_first?(!claimed&&!paid):(claimed&&paid));}

// Native owner-only. No network receiver supplies topic, callbacks, flags,
// save name or route destination. The ordinary original stock UI remains.
bool remote_available(const CGameObject&,std::string_view topic=remote_topic,std::optional<std::uint32_t> money={})noexcept;
bool stage_remote(const native_guest_dialogue::Accepted&,const guest_story::Scope&,const CGameObject&,std::string_view topic,
                  std::optional<std::uint32_t> money,const Fare* offered,bool zulus_full_crew=false)noexcept;
std::optional<bool> zulus_branch(const CGameObject&)noexcept;
bool paid_wallet_contact(const guest_story::Scope&,const CGameObject&)noexcept;
bool zulus_finished_opening(const CGameObject&)noexcept;
bool zulus_resume_ready(const guest_story::Scope&,const CGameObject&,const checkpoint_transfer::NativeReceipt&)noexcept;
bool finish_zulus(const native_guest_dialogue::Accepted&,const guest_story::Scope&,const CGameObject&,
                  const checkpoint_transfer::NativeReceipt&,bool confirm)noexcept;
// Called by the actual two-speaker native helper. Zero leaves stock
// unchanged. Positive consumes ONLY the original fee via conserved native
// member/NPC transfer. Negative stops an uncertain original continuation.
int paid_action(const char* action,const CGameObject* first,const CGameObject* second,const char* topic,const char* phrase)noexcept;
void tick_remote()noexcept;
bool remote_capture_required()noexcept;
void observe_remote_capture(const personal::Binding&)noexcept;
void observe_remote_wallet(const personal::Binding&,std::optional<std::uint32_t>)noexcept;
bool remote_capture_ready()noexcept;
void confirm_remote_retirement()noexcept;
// Entire route is synchronous after the authenticated visitor unwinds.
// A proved old role can be retired ONLY by the exact stock writer. A
// stale member, absent capture, old serial, or failed common save is not
// permission to run the original subsequent NPC helper.
class RemoteEscrow final {
    enum class Phase {selected,captured,retired,consumed,failed};
    Phase phase_{Phase::selected};
public:
    void capture()noexcept {phase_=phase_==Phase::selected?Phase::captured:Phase::failed;}
    void retire()noexcept {phase_=phase_==Phase::captured?Phase::retired:Phase::failed;}
    bool captured()const noexcept{return phase_==Phase::captured;}
    bool consume(bool exact_save,bool exact_scene)noexcept {
        if(phase_!=Phase::retired||!exact_save||!exact_scene){phase_=Phase::failed;return false;}
        phase_=Phase::consumed;return true;
    }
};
// The only proof of completion is a *new* matching successful original
// common writer feedback during this actual native Action call. An already
// existing save, older feedback, missing save, wrong slot or re-entry is
// not success. The original ImportantSave-off setting remains meaningful.
class Attempt final {
    std::string expected_;
    bool required_{},seen_{},verified_{},fault_{};
    std::uint64_t packet_{};
public:
    Attempt(std::string expected,bool required):expected_(std::move(expected)),required_(required){}
    bool matches(std::string_view slot)const noexcept{return slot==expected_;}
    void packet(std::string_view slot,std::uint64_t serial)noexcept{
        if(!required_||packet_||!serial||!matches(slot)){fault_=true;return;}
        packet_=serial;
    }
    void feedback(const char* slot,std::uint64_t serial,bool verified)noexcept{
        if(!required_||seen_||!packet_||serial!=packet_||!slot||!matches(slot)){fault_=true;return;}
        seen_=true;verified_=verified;
    }
    bool settled()const noexcept{return !fault_&&(required_?(seen_&&verified_):!seen_);}
    std::uint64_t verified_serial()const noexcept{return required_&&settled()?packet_:0;}
};
inline thread_local Attempt* active{};
inline void observe_packet(std::string_view slot,std::uint64_t serial)noexcept{if(active)active->packet(slot,serial);}
inline void observe_feedback(const char* slot,std::uint64_t serial,bool verified)noexcept{if(active)active->feedback(slot,serial,verified);}
// A refused guide action will remain at its original choice. Its save must
// not be replayed after the visitor/request has gone away or auto-trigger a
// later travel side effect. Other ordinary stock save queue entries are unchanged.
inline bool owns_slot(std::string_view slot)noexcept{return active&&active->matches(slot);}

class Guard final {
    const Rule* rule_{};
    const CGameObject* actor_{};const CGameObject* npc_{};
    const void* scene_{};
    std::uint64_t scene_serial_{},load_{};
    std::uint32_t actor_birth_{},npc_birth_{};
    std::uint16_t npc_id_{};
    std::unique_ptr<Attempt> attempt_;
    bool denied_{};
public:
    Guard(const char* topic,const char* phrase,const CGameObject* first,const CGameObject* second,
          const CPhraseDialog&,const CDialogScriptHelper&,bool offered)noexcept;
    ~Guard();
    Guard(const Guard&)=delete;Guard& operator=(const Guard&)=delete;
    bool denied()const noexcept{return denied_;}
    bool tracked()const noexcept{return rule_!=nullptr;}
    bool finish()noexcept;
};
// Host-only physical button gate around the actual native use callback.
// A duplicate stock packet can acknowledge only the already verified
// same-frame pre-use checkpoint; never mint a new slot or travel request.
class PhysicalGuard final {
    bool denied_{},tracked_{};
public:
    PhysicalGuard(CGameObject&,IGameObject*)noexcept;
    ~PhysicalGuard();
    PhysicalGuard(const PhysicalGuard&)=delete;PhysicalGuard& operator=(const PhysicalGuard&)=delete;
    bool denied()const noexcept{return denied_;}
    bool finish()noexcept;
};
bool physical_replay_active()noexcept;
std::optional<std::uint64_t> consume_physical_replay(std::string_view)noexcept;
void physical_replay_feedback(const char*,std::uint64_t,bool)noexcept;

}
