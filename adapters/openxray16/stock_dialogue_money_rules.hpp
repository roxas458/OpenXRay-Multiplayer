#pragma once
#include <cstdint>
#include <string_view>
namespace oxrmp::stock_dialogue_money {
// Source metadata from owner-provided original local CoP archives. One
// exact stock relocation family, no arbitrary callback or amount from wire.
struct Rule{std::string_view callback;unsigned file;std::uint32_t amount;bool payment,reversed;unsigned begin,end;};
inline constexpr Rule rules[]{
    {"dialogs_zaton.zat_b30_transfer_1000",0,1000,true,false,3879,3957},
    {"dialogs_zaton.zat_b30_transfer_200",0,200,true,false,4021,4098},
    {"dialogs_zaton.zat_b14_bar_transfer_money",0,1000,false,false,8361,8437},
    {"dialogs_zaton.zat_b57_transfer_gas_money",0,2000,true,false,54201,54279},
    {"dialogs_zaton.zat_b5_dealer_full_revard",0,6000,false,false,56912,56988},
    {"dialogs_zaton.zat_b5_dealer_easy_revard",0,3000,false,false,57057,57133},
    {"dialogs_jupiter.jupiter_a9_freedom_leader_jupiter_delivery",1,500,false,false,2143,2218},
    {"dialogs_jupiter.jupiter_a9_freedom_leader_jupiter_evacuation",1,500,false,false,2306,2381},
    {"dialogs_jupiter.jupiter_a9_freedom_leader_jupiter_losses",1,500,false,false,2465,2540},
    {"dialogs_jupiter.jupiter_a9_freedom_leader_jupiter_meeting",1,500,false,false,2625,2700},
    {"dialogs_jupiter.jupiter_a9_dolg_leader_jupiter_delivery",1,500,false,false,2832,2907},
    {"dialogs_jupiter.jupiter_a9_dolg_leader_jupiter_evacuation",1,500,false,false,2992,3067},
    {"dialogs_jupiter.jupiter_a9_dolg_leader_jupiter_losses",1,500,false,false,3148,3223},
    {"dialogs_jupiter.jupiter_a9_dolg_leader_jupiter_meeting",1,500,false,false,3305,3380},
    {"dialogs_jupiter.jup_a10_vano_give_money",1,5000,false,false,12492,12568},
    {"dialogs_jupiter.jup_a10_actor_give_outfit_money",1,5000,true,false,12643,12721},
    {"dialogs_jupiter.jupiter_b16_reward",1,7000,false,false,13384,13460},
    {"dialogs_jupiter.jup_b1_reward_actor",1,6000,false,false,24188,24264},
    {"dialogs_jupiter.jup_b6_first_reward_for_actor",1,2500,false,false,24559,24635},
    {"dialogs_jupiter.jup_b6_second_reward_for_actor",1,2500,false,false,24709,24785},
    {"dialogs_jupiter.jup_b6_all_reward_for_actor",1,5000,false,false,24856,24932},
    {"dialogs_jupiter.jup_b6_first_reward_for_actor_extra",1,3500,false,false,25011,25087},
    {"dialogs_jupiter.jup_b6_second_reward_for_actor_extra",1,3500,false,false,25167,25243},
    {"dialogs_jupiter.jup_b6_all_reward_for_actor_extra",1,7000,false,false,25320,25396},
    {"dialogs_jupiter.pay_cost_to_guide_to_pripyat",1,5000,true,false,35589,35667},
    {"dialogs_jupiter.jup_b43_reward_for_first_artefact",1,2500,false,false,36064,36140},
    {"dialogs_jupiter.jup_b43_reward_for_second_artefact",1,3500,false,false,36218,36294},
    {"dialogs_jupiter.jup_b43_reward_for_both_artefacts",1,6000,false,false,36371,36447},
    {"dialogs_jupiter.jup_b47_gauss_rifle_revard",1,12000,false,false,45220,45297},
    {"dialogs_jupiter.jup_b10_ufo_relocate_money_1000",1,1000,true,false,46604,46682},
    {"dialogs_jupiter.jup_b10_ufo_relocate_money_3000",1,2000,true,false,46757,46835},
    {"dialogs_jupiter.jup_b211_kill_bludsuckers_reward",1,3000,false,true,47091,47167},
    {"dialogs_jupiter.jupiter_b6_sell_halfartefact",1,2000,false,false,47441,47517},
};
inline const Rule* find(std::string_view name)noexcept{for(const auto& r:rules)if(r.callback==name)return &r;return nullptr;}
}
