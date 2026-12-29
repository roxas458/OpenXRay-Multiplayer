#pragma once
#include <array>
#include <memory>
#include <utility>
#include <cstdint>
#include <string>
#include <string_view>
class CGameObject;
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
}
