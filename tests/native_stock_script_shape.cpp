#include "stock_script_shape_lua.hpp"
#include "stock_level_condition_native.hpp"
#include <iostream>
#include <string>
using namespace oxrmp::stock_script_shape;
#define CHECK(x) do{if(!(x)){std::cerr<<"stock script shape "<<__LINE__<<": " #x "\n";return 1;}}while(false)
namespace { int hooks=0,level_calls=0;void hook(lua_State*,lua_Debug*){++hooks;} int level_name(lua_State* vm){++level_calls;lua_pushliteral(vm,"zaton");return 1;} }
int main(){
    // Dump-word candidate extraction is bounded and endian-correct, not
    // a trusted KSHORT decoder or a substitute for exact template matching.
    detail::Raw little{},big{};little.n=big.n=24;
    const std::array<unsigned char,24> code{0,0,0x7b,0, 0,0,0x20,0x4e, 0,0,0x21,0x4e,
                                          0,0,0xff,0xff, 0,0,0x7b,0, 0,0,0,0};
    for(std::size_t i=0;i<code.size();++i){little.bytes[i]=code[i];big.bytes[(i/4)*4+3-i%4]=code[i];}
    const std::vector<std::uint32_t> amounts{123u,20000u};
    CHECK(detail::money_literal_candidates(little,0,little.n,6,false)==amounts);
    CHECK(detail::money_literal_candidates(big,0,big.n,6,true)==amounts);
    CHECK(detail::money_literal_candidates(little,0,little.n,7,false).empty());
    CHECK(detail::money_literal_candidates(little,0,little.n+1,6,false).empty());
    auto* vm=luaL_newstate();CHECK(vm);
    // Original fixture, using the exact stock CScriptGameObject API names.
    const char* data=R"lua(
stock_fixture={}
stock_fixture.has_supply=function(player,npc,dialog,phrase,next_phrase)
    return player:object("medkit") ~= nil
end
stock_fixture.no_supply=function(player,npc,dialog,phrase,next_phrase)
    return player:object("medkit") == nil
end
stock_fixture.no_supply_reverse=function(player,npc,dialog,phrase,next_phrase)
    return nil == player:object("bandage")
end
stock_fixture.no_supply_other=function(player,npc)
    return npc:object("medkit") == nil
end
stock_fixture.no_unknown_supply=function(player,npc)
    return player:object("quest_artifact") == nil
end
stock_fixture.no_supply_impure=function(player,npc)
    player:give_money(100)
    return player:object("bread") == nil
end
stock_fixture.faction_eq=function(player,npc,dialog,phrase,next_phrase)
    return player:character_community() == "stalker"
end
stock_fixture.faction_reverse=function(player,npc,dialog,phrase,next_phrase)
    return "stalker" == player:character_community()
end
stock_fixture.faction_ne=function(player,npc)
    return player:character_community() ~= "dolg"
end
stock_fixture.faction_other=function(player,npc)
    return npc:character_community() == "stalker"
end
stock_fixture.faction_dynamic=function(player,npc)
    return player:character_community() == npc:character_community()
end
stock_fixture.faction_global=function(player,npc)
    return db.actor:character_community() == "stalker"
end
stock_fixture.faction_impure=function(player,npc)
    player:give_money(100)
    return player:character_community() == "stalker"
end
stock_fixture.faction_malformed=function(player,npc)
    return player:character_community() == "bad'flag"
end
stock_fixture.cash_condition=function(player,npc,dialog,phrase,next_phrase)
    return player:money() >= 700
end
stock_fixture.cash_reverse_condition=function(player,npc,dialog,phrase,next_phrase)
    return 700 <= player:money()
end
stock_fixture.cash_wrong_speaker=function(player,npc,dialog,phrase,next_phrase)
    return npc:money() >= 700
end
stock_fixture.cash_strict=function(player,npc,dialog,phrase,next_phrase)
    return player:money() > 700
end
stock_fixture.cash_upper=function(player,npc,dialog,phrase,next_phrase)
    return player:money() <= 700
end
stock_fixture.cash_literal_amount=function(player,npc,dialog,phrase,next_phrase)
    return player:money() >= 123
end
stock_fixture.cash_boundary_amount=function(player,npc)
    return 20000 <= player:money()
end
stock_fixture.cash_too_large=function(player,npc)
    return player:money() >= 20001
end
stock_fixture.cash_negative=function(player,npc)
    return player:money() >= -1
end
stock_fixture.cash_fraction=function(player,npc)
    return player:money() >= 123.5
end
stock_fixture.cash_impure=function(player,npc,dialog,phrase,next_phrase)
    player:give_money(100)
    return player:money() >= 700
end
stock_fixture.cash_dynamic=function(player,npc,dialog,phrase,next_phrase)
    return player:money() >= npc:money()
end
stock_fixture.has_story=function(player,npc,dialog,phrase,next_phrase)
    return player:has_info("zat_b30_actor_met")
end
stock_fixture.lacks_story=function(player,npc,dialog,phrase,next_phrase)
    return not player:has_info("zat_b30_job_done")
end
stock_fixture.dont_has_story=function(player,npc,dialog,phrase,next_phrase)
    return player:dont_has_info("zat_b30_job_done")
end
stock_fixture.not_dont_has_story=function(player,npc,dialog,phrase,next_phrase)
    return not player:dont_has_info("zat_b30_actor_met")
end
stock_fixture.info_wrong_speaker=function(player,npc,dialog,phrase,next_phrase)
    return npc:has_info("zat_b30_actor_met")
end
stock_fixture.info_dynamic=function(player,npc,dialog,phrase,next_phrase)
    return player:has_info(npc:name())
end
stock_fixture.info_impure=function(player,npc,dialog,phrase,next_phrase)
    player:give_money(100)
    return player:has_info("zat_b30_actor_met")
end
stock_fixture.info_combined=function(player,npc,dialog,phrase,next_phrase)
    return player:has_info("zat_b30_actor_met") and player:has_info("another_flag")
end
stock_fixture.info_escaped=function(player,npc,dialog,phrase,next_phrase)
    return player:has_info("bad'flag")
end
stock_fixture.info_empty=function(player,npc,dialog,phrase,next_phrase)
    return player:has_info("")
end
stock_fixture.info_embedded_zero=function(player,npc,dialog,phrase,next_phrase)
    return player:has_info("bad\000flag")
end
stock_fixture.grant_story=function(player)
    player:give_info_portion("zat_b30_job_received")
end
stock_fixture.turn_in_story=function(player,npc,dialog,phrase)
    return player:give_info_portion("zat_b30_job_done")
end
stock_fixture.forget_story=function(player)
    player:disable_info_portion("zat_b30_job_done")
end
stock_fixture.forget_story_return=function(player,npc,dialog,phrase)
    return player:disable_info_portion("zat_b30_job_done")
end
stock_fixture.forget_other=function(player,npc)
    npc:disable_info_portion("zat_b30_job_done")
end
stock_fixture.forget_then_grant=function(player)
    player:disable_info_portion("zat_b30_job_done")
    player:give_info_portion("different_flag")
end
stock_fixture.forget_dynamic=function(player,npc,flag)
    player:disable_info_portion(flag)
end
stock_fixture.info_wrong_api=function(player,npc)
    player:give_info("zat_b30_job_done")
end
stock_fixture.info_wrong_owner=function(player,npc)
    npc:give_info_portion("zat_b30_job_done")
end
stock_fixture.info_double_grant=function(player,npc)
    player:give_info_portion("zat_b30_job_received")
    player:give_info_portion("zat_b30_job_done")
end
stock_fixture.info_dynamic_grant=function(player,npc)
    player:give_info_portion(npc:name())
end
stock_fixture.info_grant_money=function(player,npc)
    player:give_info_portion("zat_b30_job_done")
    player:give_money(100)
end
stock_fixture.info_npc_reward=function(player,npc,dialog,phrase)
    player:give_info_portion("zat_b30_job_done")
    npc:transfer_money(500,player)
end
stock_fixture.info_reward_reversed=function(player,npc)
    npc:transfer_money(500,player)
    player:give_info_portion("zat_b30_job_done")
end
stock_fixture.info_reward_third=function(player,npc)
    player:give_info_portion("zat_b30_job_done")
    player:give_money(100)
    player:give_money(100)
end
stock_fixture.info_reward_other=function(player,npc)
    player:give_info_portion("zat_b30_job_done")
    npc:give_money(100)
end
stock_fixture.info_reward_fee=function(player,npc)
    player:give_info_portion("zat_b30_job_received")
    player:transfer_money(137,npc)
end
stock_fixture.info_fee_reversed=function(player,npc)
    player:transfer_money(137,npc)
    player:give_info_portion("zat_b30_job_received")
end
stock_fixture.info_reward_literal_amount=function(player,npc)
    player:give_info_portion("zat_b30_job_done")
    player:give_money(123)
end
stock_fixture.info_reward_too_large=function(player,npc)
    player:give_info_portion("zat_b30_job_done")
    player:give_money(20001)
end
stock_fixture.info_reward_dynamic=function(player,npc)
    player:give_info_portion("zat_b30_job_done")
    player:give_money(npc:money())
end
stock_fixture.info_reward_returned=function(player,npc)
    player:give_info_portion("zat_b30_job_done")
    return player:give_money(100)
end
stock_fixture.info_remove=function(player,npc)
    player:disable_info_portion("zat_b30_job_done")
end
stock_fixture.info_malformed_grant=function(player,npc)
    player:give_info_portion("bad'flag")
end
stock_fixture.sell=function(player,npc,dialog,phrase)
    player:transfer_item(player:object("medkit"),npc)
end
stock_fixture.bandage_payment=function(player,npc,dialog,phrase)
    player:transfer_item(player:object("bandage"),npc)
end
stock_fixture.handoff_reward=function(player,npc,dialog,phrase)
    player:transfer_item(player:object("medkit"),npc)
    npc:transfer_money(500,player)
end
stock_fixture.handoff_mint=function(player,npc,dialog,phrase)
    player:transfer_item(player:object("bandage"),npc)
    player:give_money(700)
end
stock_fixture.handoff_literal=function(player,npc,dialog,phrase)
    player:transfer_item(player:object("bandage"),npc)
    npc:transfer_money(173,player)
end
stock_fixture.handoff_too_large=function(player,npc,dialog,phrase)
    player:transfer_item(player:object("bandage"),npc)
    npc:transfer_money(20001,player)
end
stock_fixture.reward_before_handoff=function(player,npc,dialog,phrase)
    npc:transfer_money(500,player)
    player:transfer_item(player:object("medkit"),npc)
end
stock_fixture.handoff_extra_effect=function(player,npc,dialog,phrase)
    player:transfer_item(player:object("medkit"),npc)
    npc:transfer_money(500,player)
    player:give_info_portion("another_task")
end
stock_fixture.handoff_antirad=function(player,npc,dialog,phrase)
    player:transfer_item(player:object("antirad"),npc)
    npc:transfer_money(500,player)
end
stock_fixture.handoff_bread=function(player,npc,dialog,phrase)
    player:transfer_item(player:object("bread"),npc)
    player:give_money(173)
end
stock_fixture.handoff_sausage=function(player,npc,dialog,phrase)
    player:transfer_item(player:object("kolbasa"),npc)
    npc:transfer_money(97,player)
end
stock_fixture.handoff_tin=function(player,npc,dialog,phrase)
    player:transfer_item(player:object("conserva"),npc)
end
stock_fixture.handoff_tin_reward=function(player,npc,dialog,phrase)
    player:transfer_item(player:object("conserva"),npc)
    npc:transfer_money(11,player)
end
stock_fixture.handoff_multiple_food=function(player,npc,dialog,phrase)
    player:transfer_item(player:object("bread"),npc)
    player:transfer_item(player:object("kolbasa"),npc)
    npc:transfer_money(500,player)
end
stock_fixture.handoff_unknown_item=function(player,npc,dialog,phrase)
    player:transfer_item(player:object("unsupported_quest_section"),npc)
    npc:transfer_money(500,player)
end
stock_fixture.handoff_wrong_payment=function(player,npc,dialog,phrase)
    player:transfer_item(player:object("medkit"),npc)
    player:transfer_money(500,npc)
end
stock_fixture.handoff_wrong_owner=function(player,npc,dialog,phrase)
    player:transfer_item(player:object("medkit"),npc)
    npc:transfer_money(500,db.actor)
end
stock_fixture.exchange=function(player,npc,dialog,phrase)
    player:transfer_item(player:object("medkit"),npc)
    npc:transfer_item(npc:object("antirad"),player)
end
stock_fixture.pay=function(player,npc,dialog,phrase)
    npc:transfer_money(500,player)
end
stock_fixture.quest_fee=function(player,npc,dialog,phrase)
    player:transfer_money(700,npc)
end
stock_fixture.fee_wrong_owner=function(player,npc,dialog,phrase)
    player:transfer_money(700,player)
end
stock_fixture.fee_twice=function(player,npc,dialog,phrase)
    player:transfer_money(700,npc)
    player:transfer_money(700,npc)
end
stock_fixture.fee_dynamic=function(player,npc,dialog,phrase)
    player:transfer_money(npc:get_money(),npc)
end
stock_fixture.mint=function(player,npc,dialog,phrase)
    player:give_money(500)
end
stock_fixture.mint_wrong_owner=function(player,npc,dialog,phrase)
    npc:give_money(500)
end
stock_fixture.mint_literal_amount=function(player,npc,dialog,phrase)
    player:give_money(123)
end
stock_fixture.mint_small=function(player,npc)
    player:give_money(1)
end
stock_fixture.mint_too_large=function(player,npc)
    player:give_money(20001)
end
stock_fixture.mint_negative=function(player,npc)
    player:give_money(-1)
end
stock_fixture.mint_zero=function(player,npc)
    player:give_money(0)
end
stock_fixture.mint_fraction=function(player,npc)
    player:give_money(123.5)
end
stock_fixture.transfer_literal=function(player,npc)
    npc:transfer_money(137,player)
end
stock_fixture.fee_literal=function(player,npc)
    player:transfer_money(173,npc)
end
stock_fixture.mint_twice=function(player,npc,dialog,phrase)
    player:give_money(500)
    player:give_money(500)
end
stock_fixture.mint_dynamic=function(player,npc,dialog,phrase)
    player:give_money(npc:get_money())
end
stock_fixture.unknown=function(player,npc,dialog,phrase,next_phrase)
    return db.actor:object("medkit") ~= nil
end
stock_fixture.side_effect=function(player,npc,dialog,phrase,next_phrase)
    player:give_money(100)
    return player:object("medkit") ~= nil
end
local selected="medkit"
stock_fixture.upvalue=function(player,npc,dialog,phrase,next_phrase)
    return player:object(selected) ~= nil
end
stock_fixture.reversed=function(player,npc,dialog,phrase,next_phrase)
    return npc:object("medkit") ~= nil
end
stock_fixture.nested=function(player,npc,dialog,phrase,next_phrase)
    local function hidden() return player end
    return player:object("medkit") ~= nil
end
stock_fixture.bad_action=function(player,npc,dialog,phrase)
    player:transfer_item(player:object("medkit"),npc)
    npc:transfer_money(500,db.actor)
end
setmetatable(stock_fixture,{__index=function() error("must not run") end})
)lua";
    // Only the fixture construction chunk executes. No callback executes.
    luaL_openlibs(vm);CHECK(!luaL_loadbuffer(vm,data,std::strlen(data),"@unrelated/fixture.script")&&!lua_pcall(vm,0,0,0));
    CHECK(!luaL_dostring(vm,"dialogs={}; dialogs.break_dialog=function(x,y,k) x:stop_talk(); y:stop_talk() end"));
    CHECK(stock_close_pair(vm,"dialogs.break_dialog")&&!stock_close_pair(vm,"stock_fixture.exchange"));
    CHECK(!luaL_dostring(vm,"dialogs.break_dialog=function(x,y,k) y:stop_talk(); x:stop_talk() end"));
    CHECK(!stock_close_pair(vm,"dialogs.break_dialog")); // reversed speakers
    CHECK(!luaL_dostring(vm,"dialogs.break_dialog=function(x,y,k) x:stop_talk(); y:stop_talk(); x:give_money(10) end"));
    CHECK(!stock_close_pair(vm,"dialogs.break_dialog")); // extra native effect
    CHECK(!luaL_dostring(vm,"dialogs.break_dialog=function(x,y) x:stop_talk(); y:stop_talk() end"));
    CHECK(!stock_close_pair(vm,"dialogs.break_dialog")); // not the witnessed three-parameter prototype
    const auto top=lua_gettop(vm);const auto condition=review(vm,"stock_fixture.has_supply",Role::dialogue_condition);
    CHECK(condition&&condition->required==Supply::medkit);
    const auto absent_med=review(vm,"stock_fixture.no_supply",Role::dialogue_condition);
    const auto absent_bandage=review(vm,"stock_fixture.no_supply_reverse",Role::dialogue_condition);
    CHECK(absent_med&&absent_med->absent==Supply::medkit&&!absent_med->required&&!absent_med->debit&&!absent_med->money);
    CHECK(absent_bandage&&absent_bandage->absent==Supply::bandage&&!absent_bandage->required);
    for(const auto* name:{"stock_fixture.no_supply_other","stock_fixture.no_unknown_supply","stock_fixture.no_supply_impure"})
        CHECK(!review(vm,name,Role::dialogue_condition));
    CHECK(!review(vm,"stock_fixture.no_supply",Role::root_action)&&!review(vm,"stock_fixture.no_supply",Role::direct_info_action));
    for(const auto* name:{"stock_fixture.faction_eq","stock_fixture.faction_reverse"}){
        const auto faction=review(vm,name,Role::dialogue_condition);
        CHECK(faction&&faction->community_test&&faction->community_test->id=="stalker"&&faction->community_test->equals);
        CHECK(!faction->required&&!faction->absent&&!faction->money&&!faction->info_give&&!faction->debit&&!faction->credit);
        CHECK(!review(vm,name,Role::root_action)&&!review(vm,name,Role::direct_info_action));
    }
    const auto different_faction=review(vm,"stock_fixture.faction_ne",Role::dialogue_condition);
    CHECK(different_faction&&different_faction->community_test&&different_faction->community_test->id=="dolg"&&!different_faction->community_test->equals);
    for(const auto* name:{"stock_fixture.faction_other","stock_fixture.faction_dynamic","stock_fixture.faction_global","stock_fixture.faction_impure","stock_fixture.faction_malformed"})
        CHECK(!review(vm,name,Role::dialogue_condition));
    for(const auto* name:{"stock_fixture.cash_condition","stock_fixture.cash_reverse_condition"}){
        const auto cash=review(vm,name,Role::dialogue_condition);
        CHECK(cash&&cash->minimum_money==700&&!cash->required&&!cash->money&&!cash->money_transfer&&!cash->to_contact&&!cash->debit&&!cash->credit);
        CHECK(!review(vm,name,Role::root_action)); // a read cannot mint or pay
    }
    const auto literal_cash=review(vm,"stock_fixture.cash_literal_amount",Role::dialogue_condition);
    const auto boundary_cash=review(vm,"stock_fixture.cash_boundary_amount",Role::dialogue_condition);
    CHECK(literal_cash&&literal_cash->minimum_money==123&&boundary_cash&&boundary_cash->minimum_money==20000);
    CHECK(!review(vm,"stock_fixture.cash_literal_amount",Role::root_action));
    for(const auto* name:{"stock_fixture.cash_wrong_speaker","stock_fixture.cash_strict","stock_fixture.cash_upper",
                          "stock_fixture.cash_too_large","stock_fixture.cash_negative","stock_fixture.cash_fraction","stock_fixture.cash_impure","stock_fixture.cash_dynamic"})
        CHECK(!review(vm,name,Role::dialogue_condition));
    for(const auto* name:{"stock_fixture.has_story","stock_fixture.not_dont_has_story"}){
        const auto info=review(vm,name,Role::dialogue_condition);
        CHECK(info&&info->info_test&&info->info_test->id=="zat_b30_actor_met"&&info->info_test->expects_present());
        CHECK(!info->required&&!info->minimum_money&&!info->money&&!info->debit&&!info->credit);
        CHECK(!review(vm,name,Role::root_action));
    }
    for(const auto* name:{"stock_fixture.lacks_story","stock_fixture.dont_has_story"}){
        const auto info=review(vm,name,Role::dialogue_condition);
        CHECK(info&&info->info_test&&info->info_test->id=="zat_b30_job_done"&&!info->info_test->expects_present());
        CHECK(!review(vm,name,Role::root_action));
    }
    for(const auto* name:{"stock_fixture.info_wrong_speaker","stock_fixture.info_dynamic","stock_fixture.info_impure",
                          "stock_fixture.info_combined","stock_fixture.info_escaped","stock_fixture.info_empty","stock_fixture.info_embedded_zero"})
        CHECK(!review(vm,name,Role::dialogue_condition));
    CHECK(!detail::bounded_info_id(std::string(113,'x'))&&detail::bounded_info_id(std::string(112,'x')));
    const auto direct_grant=review(vm,"stock_fixture.grant_story",Role::root_action);
    CHECK(direct_grant&&direct_grant->info_give&&direct_grant->info_give->id=="zat_b30_job_received"&&!direct_grant->info_give->returned&&
          !direct_grant->money&&!direct_grant->debit&&!direct_grant->credit);
    const auto direct_finish=review(vm,"stock_fixture.turn_in_story",Role::root_action);
    CHECK(direct_finish&&direct_finish->info_give&&direct_finish->info_give->id=="zat_b30_job_done"&&direct_finish->info_give->returned);
    CHECK(!review(vm,"stock_fixture.grant_story",Role::dialogue_condition)&&!review(vm,"stock_fixture.turn_in_story",Role::dialogue_condition));
    CHECK(review(vm,"stock_fixture.grant_story",Role::direct_info_action)&&review(vm,"stock_fixture.turn_in_story",Role::direct_info_action));
    const auto direct_forget=review(vm,"stock_fixture.forget_story",Role::direct_info_action);
    CHECK(direct_forget&&direct_forget->info_give&&direct_forget->info_give->disable&&!direct_forget->info_give->returned&&
          direct_forget->info_give->id=="zat_b30_job_done");
    const auto returned_forget=review(vm,"stock_fixture.forget_story_return",Role::direct_info_action);
    CHECK(returned_forget&&returned_forget->info_give&&returned_forget->info_give->disable&&returned_forget->info_give->returned);
    CHECK(!review(vm,"stock_fixture.forget_story",Role::root_action)&&!review(vm,"stock_fixture.forget_story",Role::dialogue_condition));
    for(const auto* name:{"stock_fixture.forget_other","stock_fixture.forget_then_grant","stock_fixture.forget_dynamic"})
        CHECK(!review(vm,name,Role::direct_info_action));
    CHECK(!review(vm,"stock_fixture.pay",Role::direct_info_action)&&!review(vm,"stock_fixture.sell",Role::direct_info_action));
    const auto direct_mint=review(vm,"stock_fixture.info_grant_money",Role::direct_info_action);
    CHECK(direct_mint&&direct_mint->info_give&&direct_mint->info_give->id=="zat_b30_job_done"&&!direct_mint->info_give->returned&&
          direct_mint->money==100&&!direct_mint->money_transfer&&!direct_mint->to_contact&&!direct_mint->debit&&!direct_mint->credit);
    const auto direct_reward=review(vm,"stock_fixture.info_npc_reward",Role::direct_info_action);
    CHECK(direct_reward&&direct_reward->info_give&&direct_reward->info_give->id=="zat_b30_job_done"&&!direct_reward->info_give->returned&&
          direct_reward->money==500&&direct_reward->money_transfer&&!direct_reward->to_contact&&!direct_reward->debit&&!direct_reward->credit);
    CHECK(!review(vm,"stock_fixture.info_npc_reward",Role::root_action)&&!review(vm,"stock_fixture.info_grant_money",Role::root_action));
    CHECK(!review(vm,"stock_fixture.info_npc_reward",Role::dialogue_condition)&&!review(vm,"stock_fixture.info_grant_money",Role::dialogue_condition));
    const auto direct_fee=review(vm,"stock_fixture.info_reward_fee",Role::direct_info_action);
    CHECK(direct_fee&&direct_fee->info_give&&direct_fee->info_give->id=="zat_b30_job_received"&&direct_fee->money==137&&direct_fee->money_transfer&&direct_fee->to_contact);
    const auto direct_literal=review(vm,"stock_fixture.info_reward_literal_amount",Role::direct_info_action);
    CHECK(direct_literal&&direct_literal->info_give&&direct_literal->money==123&&!direct_literal->money_transfer&&!direct_literal->to_contact);
    CHECK(!review(vm,"stock_fixture.info_reward_fee",Role::root_action)&&!review(vm,"stock_fixture.info_reward_fee",Role::dialogue_condition));
    for(const auto* name:{"stock_fixture.info_reward_reversed","stock_fixture.info_reward_third","stock_fixture.info_reward_other",
                          "stock_fixture.info_fee_reversed","stock_fixture.info_reward_too_large","stock_fixture.info_reward_dynamic","stock_fixture.info_reward_returned",
                          "stock_fixture.info_double_grant","stock_fixture.info_dynamic_grant","stock_fixture.info_wrong_owner"})
        CHECK(!review(vm,name,Role::direct_info_action));

    for(const auto* name:{"stock_fixture.info_wrong_api","stock_fixture.info_wrong_owner","stock_fixture.info_double_grant",
                          "stock_fixture.info_dynamic_grant","stock_fixture.info_grant_money","stock_fixture.info_remove","stock_fixture.info_malformed_grant"})
        CHECK(!review(vm,name,Role::root_action));
    const auto sell=review(vm,"stock_fixture.sell",Role::root_action);CHECK(sell&&sell->debit==Supply::medkit&&!sell->credit&&!sell->money);
    const auto bandage=review(vm,"stock_fixture.bandage_payment",Role::root_action);
    CHECK(bandage&&bandage->debit==Supply::bandage&&!bandage->credit&&!bandage->money&&!bandage->money_transfer);
    const auto combined=review(vm,"stock_fixture.handoff_reward",Role::root_action);
    CHECK(combined&&combined->debit==Supply::medkit&&!combined->credit&&combined->money==500&&combined->money_transfer&&!combined->to_contact);
    const auto combined_mint=review(vm,"stock_fixture.handoff_mint",Role::root_action);
    CHECK(combined_mint&&combined_mint->debit==Supply::bandage&&!combined_mint->credit&&combined_mint->money==700&&!combined_mint->money_transfer&&!combined_mint->to_contact);
    const auto combined_literal=review(vm,"stock_fixture.handoff_literal",Role::root_action);
    CHECK(combined_literal&&combined_literal->debit==Supply::bandage&&combined_literal->money==173&&combined_literal->money_transfer&&!combined_literal->to_contact);
    const auto delivery_antirad=review(vm,"stock_fixture.handoff_antirad",Role::root_action);
    const auto food_bread=review(vm,"stock_fixture.handoff_bread",Role::root_action);
    const auto food_sausage=review(vm,"stock_fixture.handoff_sausage",Role::root_action);
    const auto food_tin=review(vm,"stock_fixture.handoff_tin",Role::root_action);
    const auto food_tin_reward=review(vm,"stock_fixture.handoff_tin_reward",Role::root_action);
    CHECK(delivery_antirad&&delivery_antirad->debit==Supply::antirad&&delivery_antirad->money==500&&delivery_antirad->money_transfer&&!delivery_antirad->credit);
    CHECK(food_bread&&food_bread->debit==Supply::bread&&food_bread->money==173&&!food_bread->money_transfer&&!food_bread->credit);
    CHECK(food_sausage&&food_sausage->debit==Supply::sausage&&food_sausage->money==97&&food_sausage->money_transfer&&!food_sausage->credit);
    CHECK(food_tin&&food_tin->debit==Supply::tin&&!food_tin->money&&!food_tin->credit);
    CHECK(food_tin_reward&&food_tin_reward->debit==Supply::tin&&food_tin_reward->money==11&&food_tin_reward->money_transfer&&!food_tin_reward->credit);
    CHECK(!review(vm,"stock_fixture.handoff_multiple_food",Role::root_action));
    CHECK(!review(vm,"stock_fixture.handoff_bread",Role::direct_info_action));
    CHECK(!review(vm,"stock_fixture.handoff_reward",Role::dialogue_condition)&&!review(vm,"stock_fixture.handoff_mint",Role::direct_info_action));
    for(const auto* name:{"stock_fixture.reward_before_handoff","stock_fixture.handoff_extra_effect","stock_fixture.handoff_unknown_item","stock_fixture.handoff_too_large","stock_fixture.handoff_wrong_payment","stock_fixture.handoff_wrong_owner"})
        CHECK(!review(vm,name,Role::root_action));
    const auto exchange=review(vm,"stock_fixture.exchange",Role::root_action);CHECK(exchange&&exchange->debit==Supply::medkit&&exchange->credit==Supply::antirad);
    const auto reward=review(vm,"stock_fixture.pay",Role::root_action);CHECK(reward&&reward->money==500&&reward->money_transfer&&!reward->to_contact);
    const auto cost=review(vm,"stock_fixture.quest_fee",Role::root_action);
    CHECK(cost&&cost->money==700&&cost->money_transfer&&cost->to_contact&&!cost->required&&!cost->debit&&!cost->credit);
    for(const auto* name:{"stock_fixture.fee_wrong_owner","stock_fixture.fee_twice","stock_fixture.fee_dynamic"})
        CHECK(!review(vm,name,Role::root_action));
    const auto mint=review(vm,"stock_fixture.mint",Role::root_action);
    CHECK(mint&&mint->money==500&&!mint->money_transfer&&!mint->to_contact&&!mint->required&&!mint->debit&&!mint->credit);
    CHECK(pure_terminal_credit(*mint)&&pure_terminal_credit(*reward));
    CHECK(!pure_terminal_credit(*cost)&&!pure_terminal_credit(*combined)&&!pure_terminal_credit(*combined_mint)&&!pure_terminal_credit(*direct_mint));
    CHECK(!pure_terminal_credit(*exchange)&&!pure_terminal_credit(*sell)&&!pure_terminal_credit(Plan{}));
    const auto literal_mint=review(vm,"stock_fixture.mint_literal_amount",Role::root_action);
    const auto small_mint=review(vm,"stock_fixture.mint_small",Role::root_action);
    const auto literal_transfer=review(vm,"stock_fixture.transfer_literal",Role::root_action);
    const auto literal_fee=review(vm,"stock_fixture.fee_literal",Role::root_action);
    CHECK(literal_mint&&literal_mint->money==123&&!literal_mint->money_transfer&&small_mint&&small_mint->money==1);
    CHECK(literal_transfer&&literal_transfer->money==137&&literal_transfer->money_transfer&&!literal_transfer->to_contact);
    CHECK(literal_fee&&literal_fee->money==173&&literal_fee->money_transfer&&literal_fee->to_contact);
    for(const auto* name:{"stock_fixture.mint_wrong_owner","stock_fixture.mint_too_large","stock_fixture.mint_negative","stock_fixture.mint_zero","stock_fixture.mint_fraction","stock_fixture.mint_twice","stock_fixture.mint_dynamic"})
        CHECK(!review(vm,name,Role::root_action));
    for(const auto* name:{"stock_fixture.unknown","stock_fixture.side_effect","stock_fixture.upvalue","stock_fixture.reversed","stock_fixture.nested","stock_fixture.missing"})
        CHECK(!review(vm,name,Role::dialogue_condition));
    CHECK(!review(vm,"stock_fixture.bad_action",Role::root_action));
    CHECK(!review(vm,"stock_fixture.has_supply",Role::root_action));
    CHECK(lua_gettop(vm)==top);
    lua_sethook(vm,hook,LUA_MASKCALL,0);
    CHECK(!review(vm,"stock_fixture.has_supply",Role::dialogue_condition)&&hooks==0);
    lua_sethook(vm,nullptr,0,0);
    lua_gc(vm,LUA_GCSTOP,0);CHECK(!lua_gc(vm,LUA_GCISRUNNING,0));
    CHECK(review(vm,"stock_fixture.has_supply",Role::dialogue_condition));
    CHECK(!lua_gc(vm,LUA_GCISRUNNING,0));lua_gc(vm,LUA_GCRESTART,0);
    // If a script rebinds the name, an old successful review is no capability.
    lua_pushnil(vm);lua_setglobal(vm,"stock_fixture");CHECK(!review(vm,"stock_fixture.has_supply",Role::dialogue_condition));
    {
        namespace sl=oxrmp::stock_level_condition;
        auto* level_vm=luaL_newstate();CHECK(level_vm);
        lua_newtable(level_vm);
        lua_pushinteger(level_vm,7);lua_pushcclosure(level_vm,level_name,1);lua_setfield(level_vm,-2,"name");
        lua_setglobal(level_vm,"level");
        CHECK(!sl::review(level_vm,"dialogs.level_zaton","zaton"));
        sl::capture_registered_level_name(level_vm);
        lua_newtable(level_vm);lua_newtable(level_vm);
        lua_pushvalue(level_vm,LUA_GLOBALSINDEX);lua_setfield(level_vm,-2,"__index");lua_setmetatable(level_vm,-2);
        lua_setglobal(level_vm,"dialogs");
        const auto install=[&](const char* key,const char* body){
            const int prior=lua_gettop(level_vm);
            lua_getglobal(level_vm,"dialogs");const int module=lua_gettop(level_vm);
            if(luaL_loadstring(level_vm,body)||lua_pcall(level_vm,0,1,0)){lua_settop(level_vm,prior);return false;}
            lua_pushvalue(level_vm,module);if(!lua_setfenv(level_vm,-2)){lua_settop(level_vm,prior);return false;}
            lua_setfield(level_vm,module,key);lua_settop(level_vm,prior);return true;
        };
        CHECK(install("level_zaton","return function(a,b) return level.name() == 'zaton' end"));
        CHECK(install("not_level_zaton","return function(a,b) return level.name() ~= 'zaton' end"));
        CHECK(install("level_jupiter","return function(a,b) return level.name() == 'jupiter' end"));
        CHECK(install("not_level_jupiter","return function(a,b) return level.name() ~= 'jupiter' end"));
        CHECK(install("level_pripyat","return function(a,b) return level.name() == 'pripyat' end"));
        CHECK(install("not_level_pripyat","return function(a,b) return level.name() ~= 'pripyat' end"));
        for(const auto* name:{"zaton","jupiter","pripyat"}){
            const auto eq=sl::review(level_vm,std::string("dialogs.level_")+name,name);
            const auto ne=sl::review(level_vm,std::string("dialogs.not_level_")+name,name);
            CHECK(eq&&eq->passed&&ne&&!ne->passed&&eq->identity!=ne->identity);
        }
        auto seen=sl::review(level_vm,"dialogs.not_level_jupiter","jupiter_underground");CHECK(seen&&seen->passed);
        auto absent=sl::review(level_vm,"dialogs.level_zaton","pripyat");CHECK(absent&&!absent->passed);
        CHECK(!sl::review(level_vm,"dialogs.level_zaton","")&&!sl::review(level_vm,"dialogs.fake","zaton"));
        lua_getglobal(level_vm,"level");const int level=lua_gettop(level_vm);
        lua_getfield(level_vm,level,"name");const int saved=luaL_ref(level_vm,LUA_REGISTRYINDEX);
        lua_pushinteger(level_vm,7);lua_pushcclosure(level_vm,level_name,1);lua_setfield(level_vm,level,"name");
        CHECK(!sl::review(level_vm,"dialogs.level_zaton","zaton"));
        lua_rawgeti(level_vm,LUA_REGISTRYINDEX,saved);lua_setfield(level_vm,level,"name");
        lua_getfield(level_vm,level,"name");lua_pushinteger(level_vm,8);
        CHECK(lua_setupvalue(level_vm,-2,1));lua_pop(level_vm,1);
        CHECK(!sl::review(level_vm,"dialogs.level_zaton","zaton"));
        lua_getfield(level_vm,level,"name");lua_pushinteger(level_vm,7);
        CHECK(lua_setupvalue(level_vm,-2,1));lua_pop(level_vm,1);
        CHECK(sl::review(level_vm,"dialogs.level_zaton","zaton"));
        lua_pop(level_vm,1);luaL_unref(level_vm,LUA_REGISTRYINDEX,saved);
        lua_getglobal(level_vm,"dialogs");const int module=lua_gettop(level_vm);
        lua_newtable(level_vm);lua_setfield(level_vm,module,"level");
        CHECK(!sl::review(level_vm,"dialogs.level_zaton","zaton"));
        lua_pushnil(level_vm);lua_setfield(level_vm,module,"level");
        lua_getfield(level_vm,module,"level_zaton");lua_newtable(level_vm);
        CHECK(lua_setfenv(level_vm,-2));lua_pop(level_vm,1);
        CHECK(!sl::review(level_vm,"dialogs.level_zaton","zaton"));
        CHECK(install("level_zaton","return function(a,b) return level.name() ~= 'zaton' end"));
        CHECK(!sl::review(level_vm,"dialogs.level_zaton","zaton"));
        CHECK(install("level_zaton","return function(a,b) a:give_money(100); return level.name() == 'zaton' end"));
        CHECK(!sl::review(level_vm,"dialogs.level_zaton","zaton"));
        CHECK(install("level_zaton","return function(a,b) return level.name() == 'zaton' end"));
        lua_newtable(level_vm);lua_pushcfunction(level_vm,level_name);lua_setfield(level_vm,-2,"__index");lua_setmetatable(level_vm,module);
        CHECK(!sl::review(level_vm,"dialogs.level_zaton","zaton"));
        CHECK(level_calls==0&&lua_gettop(level_vm)==module);lua_pop(level_vm,1);
        sl::capture_registered_level_name(nullptr);lua_close(level_vm);
    }
    CHECK(lua_gettop(vm)==top);lua_close(vm);
    std::cout<<"NATIVE_STOCK_SCRIPT_SHAPE_OK exact loaded LuaJIT prototype; no original callback executed\n";
}
