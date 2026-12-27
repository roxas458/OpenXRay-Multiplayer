#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <optional>
#include <string_view>

namespace oxrmp::stock_actor_wallet_condition {
// Exact active original CoP callback names, whole private source leaf
// ranges and the finite numerical comparison. No original script is copied.
struct Rule{
    std::string_view callback;
    unsigned file,begin,end,threshold;
    bool at_least;
    std::string_view delegate;
};
inline constexpr std::array<Rule,24> rules{{
    {"dialogs_jupiter.jup_a10_actor_has_outfit_money",0,12795,12834,5000,true,""},
    {"dialogs_jupiter.jup_a12_actor_has_15000_money",0,13731,13771,15000,true,""},
    {"dialogs_jupiter.jup_a12_actor_do_not_has_15000_money",0,13851,13890,15000,false,""},
    {"dialogs_jupiter.jup_b43_actor_has_5000_money",0,35804,35843,5000,true,""},
    {"dialogs_jupiter.jup_b43_actor_do_not_has_5000_money",0,35922,35960,5000,false,""},
    {"dialogs_jupiter.jup_b10_ufo_has_money_1000",0,46085,46124,1000,true,""},
    {"dialogs_jupiter.jup_b10_ufo_has_money_3000",0,46194,46233,2000,true,""},
    {"dialogs_zaton.zat_b30_actor_has_1000",1,2217,2256,1000,true,""},
    {"dialogs_zaton.zat_b30_actor_has_200",1,2321,2359,200,true,""},
    {"dialogs_zaton.zat_b33_actor_has_needed_money",1,16755,16841,500,true,""},
    {"dialogs_zaton.actor_has_more_then_need_money_to_buy_battery",1,43389,43428,2000,true,""},
    {"dialogs_zaton.actor_has_less_then_need_money_to_buy_battery",1,43517,43555,2000,false,""},
    {"dialogs_zaton.zat_b215_actor_has_money_poor",1,45229,45268,1000,true,""},
    {"dialogs_zaton.zat_b215_actor_has_no_money_poor",1,45344,45382,1000,false,""},
    {"dialogs_zaton.zat_b215_actor_has_money_poor_pripyat",1,45463,45502,4000,true,""},
    {"dialogs_zaton.zat_b215_actor_has_no_money_poor_pripyat",1,45586,45624,4000,false,""},
    {"dialogs_zaton.zat_b215_actor_has_money_rich",1,45697,45736,3000,true,""},
    {"dialogs_zaton.zat_b215_actor_has_no_money_rich",1,45812,45850,3000,false,""},
    {"dialogs_zaton.zat_b215_actor_has_money_rich_pripyat",1,45931,45970,6000,true,""},
    {"dialogs_zaton.zat_b57_actor_has_money",1,53950,53989,2000,true,""},
    {"dialogs_jupiter.jup_a10_actor_has_not_outfit_money",0,12912,12992,5000,false,"dialogs_jupiter.jup_a10_actor_has_outfit_money"},
    {"dialogs_jupiter.jup_b10_ufo_hasnt_money_1000",0,46305,46381,1000,false,"dialogs_jupiter.jup_b10_ufo_has_money_1000"},
    {"dialogs_jupiter.jup_b10_ufo_hasnt_money_3000",0,46453,46529,2000,false,"dialogs_jupiter.jup_b10_ufo_has_money_3000"},
    {"dialogs_zaton.zat_b33_actor_hasnt_needed_money",1,16917,16998,500,false,"dialogs_zaton.zat_b33_actor_has_needed_money"},
}};
inline const Rule* find(std::string_view callback)noexcept{
    const auto at=std::find_if(rules.begin(),rules.end(),[&](const Rule& rule){return rule.callback==callback;});
    return at==rules.end()?nullptr:&*at;
}
// The caller reads only the independently proved finite personal wallet
// against the actual immutable bag stamp. Unknown is not insufficient;
// in particular it must never unlock a below-threshold branch.
template<class Read>std::optional<bool> evaluate(const Rule& rule,Read&& read){
    if(!rule.threshold||rule.threshold>20000u)return {};
    const auto enough=read(rule.threshold);if(!enough)return {};
    return *enough==rule.at_least;
}
}
