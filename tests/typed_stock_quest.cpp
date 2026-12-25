#include "typed_stock_quest.hpp"
#include <iostream>
using namespace oxrmp;namespace tq=typed_stock_quest;
#define CHECK(x) do{if(!(x)){std::cerr<<"typed stock quest "<<__LINE__<<": " #x "\n";return 1;}}while(false)
const party_profile::World world{{11,12},{13,14}};
const stock_quest::Context ctx{world,2,7,1,reinterpret_cast<void*>(1),reinterpret_cast<void*>(2)};
const JournalKey old_key{91,100,0},new_key{journal_capture::content("test_stock_task"),102,0};
const void* old_root=reinterpret_cast<void*>(3);const void* new_root=reinterpret_cast<void*>(4);
stock_quest::View before(){stock_quest::View v{ctx,{},{}};v.roots.emplace(old_key,old_root);v.book.rows.push_back({old_key,0,QuestPhase::completed,true,"Old task",""});return v;}
stock_quest::View granted(){auto v=before();v.book.rows[0].selected=false;v.roots.emplace(new_key,new_root);v.book.rows.push_back({new_key,0,QuestPhase::active,true,"Actual task","Objective"});return v;}
int main(){
    tq::Definition grant{tq::Kind::grant,"actual_loaded_dialog","0","canonical_info","test_stock_task","finish_info","title",{"world_ready"},{"old_info"},{},{"phrase","caption","title","objective","1"}};
    CHECK(tq::valid(grant)&&tq::compatible(grant,before()));auto finish=grant;finish.kind=tq::Kind::finish;finish.give_info="finish_info";finish.root=new_key;
    CHECK(tq::valid(finish)&&tq::compatible(finish,granted())&&!tq::compatible(grant,granted()));
    auto wrong=grant;wrong.give_info="";CHECK(!tq::valid(wrong));
    auto empty=grant;empty.complete_info="";CHECK(!tq::valid(empty));
    auto contradictory=grant;contradictory.lacks.push_back("world_ready");CHECK(!tq::valid(contradictory));
    auto unrelated=granted();unrelated.book.rows[0].description="changed";CHECK(!tq::transition(grant,before(),unrelated));
    CHECK(tq::transition(grant,before(),granted()));
    auto done=granted();done.book.rows.back().phase=QuestPhase::completed;done.book.rows.back().selected=false;
    CHECK(tq::transition(finish,granted(),done));auto replaced=done;replaced.roots[new_key]=old_root;CHECK(!tq::transition(finish,granted(),replaced));
    auto extra=done;extra.book.rows.front().phase=QuestPhase::active;CHECK(!tq::transition(finish,granted(),extra));
    // A second original mission may remain open throughout grant and turn-in.
    // Its exact, independently dormant completion predicate must be known.
    auto concurrent_before=before(), concurrent_grant=granted(), concurrent_done=done;
    for(auto* v:{&concurrent_before,&concurrent_grant,&concurrent_done})v->book.rows.front().phase=QuestPhase::active;
    CHECK(!tq::compatible(grant,concurrent_before)); // no reviewed sibling proof
    auto g2=grant, f2=finish;
    g2.siblings={{old_key,"unrelated_flag"}};f2.siblings=g2.siblings;
    CHECK(tq::compatible(g2,concurrent_before)&&tq::transition(g2,concurrent_before,concurrent_grant));
    CHECK(tq::compatible(f2,concurrent_grant)&&tq::transition(f2,concurrent_grant,concurrent_done));
    auto ambiguous=f2;ambiguous.siblings.front().complete_info="finish_info";CHECK(!tq::compatible(ambiguous,concurrent_grant));
    auto indirect=g2;indirect.siblings.front().complete_info="canonical_info";CHECK(!tq::compatible(indirect,concurrent_before));
    auto reserved=g2;reserved.siblings.front().complete_info="finish_info";CHECK(!tq::compatible(reserved,concurrent_before));
    auto stale_key=f2;stale_key.siblings.front().key.received++;CHECK(!tq::compatible(stale_key,concurrent_grant));
    auto changed_concurrent=concurrent_done;changed_concurrent.book.rows.front().phase=QuestPhase::completed;
    CHECK(!tq::transition(f2,concurrent_grant,changed_concurrent));
    auto different=f2;different.siblings.front().complete_info="changed_flag";CHECK(!tq::same_definition(f2,different));
    // Same exact owner-frame token, one shot before native action, no partial
    // commit acknowledgement or replay when metadata, scope or journal changed.
    lifetime::Owner lease,guest,scene,owner;int contact=0,actor_object=0,native_owner=0;
    tq::Scope scope{ctx,3,71,42,19,21,99,{23,24},lease.mark(),guest.mark(),scene.mark(),owner.mark(),&contact,&actor_object,&native_owner};
    tq::BagStamp bags{{reinterpret_cast<void*>(11),71,200,7,{}},{reinterpret_cast<void*>(12),0,100,5,{}}};
    auto mapped=bags.guest;CHECK(!tq::verified_supply_bag(mapped)); // unknown, not zero
    mapped.custody=personal::State{};mapped.custody->money=200;CHECK(tq::verified_supply_bag(mapped));
    mapped.custody->items={{3,personal::Kind::bandage,2,1000,0}};CHECK(!tq::verified_supply_bag(mapped));
    mapped.items={{40,&contact,1.f},{41,&owner,1.f}};CHECK(tq::verified_supply_bag(mapped));
    auto previous=mapped;mapped.custody->items.front().kind=personal::Kind::bread;CHECK(!(previous==mapped));
    mapped.custody->money=199;CHECK(!tq::verified_supply_bag(mapped));
    tq::Snapshot s{scope,grant,before(),bags};tq::Gate gate;auto now=tq::Clock::now();auto offer=gate.publish(s,now);CHECK(offer&&offer->kind==tq::Kind::grant);
    auto tampered=s;tampered.definition.source_identity.back()="different priority";CHECK(!gate.take(offer->token,tampered,now));CHECK(!gate.take(offer->token,s,now));
    offer=gate.publish(s,now);CHECK(offer);auto receipt=gate.take(offer->token,s,now);CHECK(receipt&&!gate.take(offer->token,s,now));
    CHECK(gate.finish(*receipt,scope,granted(),bags)&&!gate.poisoned());
    tq::Snapshot turn{scope,finish,granted(),bags};offer=gate.publish(turn,now);CHECK(offer);receipt=gate.take(offer->token,turn,now);CHECK(receipt);auto changed=bags;++changed.guest.money;
    CHECK(!gate.finish(*receipt,scope,done,changed)&&gate.poisoned()&&!gate.publish(turn,now));
    tq::Gate parallel;auto multis=s;multis.definition=g2;multis.journal=concurrent_before;
    offer=parallel.publish(multis,now);CHECK(offer);receipt=parallel.take(offer->token,multis,now);
    CHECK(receipt&&parallel.finish(*receipt,scope,concurrent_grant,bags)&&!parallel.take(offer->token,multis,now));
    auto other_member=scope;other_member.peer=5;other_member.member={25,26};
    auto multiturn=turn;multiturn.scope=other_member;multiturn.definition=f2;multiturn.journal=concurrent_grant;
    offer=parallel.publish(multiturn,now);CHECK(offer);receipt=parallel.take(offer->token,multiturn,now);
    CHECK(receipt&&parallel.finish(*receipt,other_member,concurrent_done,bags)&&!parallel.poisoned());
    auto rewarded=turn;rewarded.scope.managed=tq::ManagedVisit{1,2,3,&actor_object};
    rewarded.bags.guest.custody=personal::State{};rewarded.bags.guest.custody->money=200;
    const auto& known=rewarded.bags.guest;
    CHECK(!tq::verified_money_at_least(bags.guest,200,100)); // unknown personal custody
    CHECK(!tq::verified_money_at_least(known,std::nullopt,100)); // unknown finite native wallet
    CHECK(!tq::verified_money_at_least(known,199,100)); // stale mirror
    const auto at_threshold=tq::verified_money_at_least(known,200,200);
    CHECK(at_threshold&&*at_threshold); // inclusive threshold, not strict greater
    const auto not_enough=tq::verified_money_at_least(known,200,201);
    CHECK(not_enough&&!*not_enough); // known insufficient, not missing evidence
    auto empty_wallet=known;empty_wallet.money=0;empty_wallet.custody->money=0;
    const auto empty_answer=tq::verified_money_at_least(empty_wallet,0,100);CHECK(empty_answer&&!*empty_answer);

    rewarded.definition.reward=tq::MintReward{"original_turn_in.reward",500};
    const auto expected=tq::projected_bags(rewarded.definition,rewarded.scope,rewarded.bags);
    CHECK(expected&&expected->guest.money==700&&expected->guest.custody->money==700&&expected->host==bags.host);
    auto bad_reward=rewarded;bad_reward.scope.managed.reset();CHECK(!tq::valid(bad_reward));
    bad_reward=rewarded;bad_reward.bags.guest.custody.reset();CHECK(!tq::valid(bad_reward));
    bad_reward=rewarded;bad_reward.bags.guest.money=UINT32_MAX-1;bad_reward.bags.guest.custody->money=UINT32_MAX-1;CHECK(!tq::valid(bad_reward));
    bad_reward=rewarded;bad_reward.definition=grant;bad_reward.definition.reward=rewarded.definition.reward;bad_reward.journal=before();CHECK(!tq::valid(bad_reward));
    tq::Gate rejected;auto rejected_offer=rejected.publish(rewarded,now);CHECK(rejected_offer);
    auto rebound_reward=rewarded;rebound_reward.definition.reward->amount++;
    CHECK(!rejected.take(rejected_offer->token,rebound_reward,now));
    rejected_offer=rejected.publish(rewarded,now);CHECK(rejected_offer);auto unclaimed=rejected.take(rejected_offer->token,rewarded,now);CHECK(unclaimed);
    CHECK(!rejected.finish(*unclaimed,rewarded.scope,done,*expected)&&rejected.poisoned()); // no forged successful reward
    tq::Gate reward_gate;auto reward_offer=reward_gate.publish(rewarded,now);CHECK(reward_offer);auto reward_receipt=reward_gate.take(reward_offer->token,rewarded,now);CHECK(reward_receipt);
    CHECK(!reward_gate.claim_reward(*reward_receipt,rewarded.scope,granted(),rewarded.bags)); // cannot mint until actual canonical completion
    auto another=rewarded.scope;another.peer++;
    CHECK(!reward_gate.claim_reward(*reward_receipt,another,done,rewarded.bags));
    const auto credit=reward_gate.claim_reward(*reward_receipt,rewarded.scope,done,rewarded.bags);
    CHECK(credit&&credit->amount==500&&!reward_gate.claim_reward(*reward_receipt,rewarded.scope,done,rewarded.bags));
    CHECK(reward_gate.finish(*reward_receipt,rewarded.scope,done,*expected)&&!reward_gate.poisoned());
    CHECK(!reward_gate.claim_reward(*reward_receipt,rewarded.scope,done,rewarded.bags)&&!reward_gate.take(reward_offer->token,rewarded,now));
    rewarded.journal=done;CHECK(!reward_gate.publish(rewarded,now)); // completed story root irrevocably removes offer
    // Actual source is a conserved NPC-to-member transfer, NOT minted
    // currency. Both native balances and the exact contact birth must agree.
    auto transfer=turn;transfer.scope=rewarded.scope;transfer.bags=rewarded.bags;
    transfer.definition.reward=tq::MintReward{"stock.pay",500,true};
    CHECK(!tq::valid(transfer)); // missing NPC source: zero is not proof
    int entity_cookie=0;transfer.bags.counterparty=tq::NpcBalance{transfer.scope.npc,transfer.scope.story,transfer.scope.agent,transfer.scope.contact,&entity_cookie,600};
    CHECK(tq::valid(transfer));
    const auto paid=tq::projected_bags(transfer.definition,transfer.scope,transfer.bags);
    CHECK(paid&&paid->guest.money==700&&paid->counterparty->money==100&&paid->host==bags.host);
    auto poor=transfer;poor.bags.counterparty->money=499;CHECK(!tq::valid(poor));
    auto wrong_npc=transfer;wrong_npc.bags.counterparty->native_id++;CHECK(!tq::valid(wrong_npc));
    tq::Gate transfer_gate;auto pay_offer=transfer_gate.publish(transfer,now);CHECK(pay_offer);
    auto pay_receipt=transfer_gate.take(pay_offer->token,transfer,now);CHECK(pay_receipt);
    CHECK(!transfer_gate.claim_reward(*pay_receipt,transfer.scope,done,poor.bags));
    const auto pay=transfer_gate.claim_reward(*pay_receipt,transfer.scope,done,transfer.bags);CHECK(pay&&pay->from_contact);
    auto forged=*paid;forged.counterparty->money=600;
    CHECK(!transfer_gate.finish(*pay_receipt,transfer.scope,done,forged)&&transfer_gate.poisoned()); // no fabricated minted fallback
    tq::Gate exact_transfer;pay_offer=exact_transfer.publish(transfer,now);CHECK(pay_offer);
    pay_receipt=exact_transfer.take(pay_offer->token,transfer,now);CHECK(pay_receipt&&exact_transfer.claim_reward(*pay_receipt,transfer.scope,done,transfer.bags));
    CHECK(exact_transfer.finish(*pay_receipt,transfer.scope,done,*paid)&&!exact_transfer.claim_reward(*pay_receipt,transfer.scope,done,transfer.bags));
    // Original member→NPC payment is a different direction, conserved
    // and never substituted for item debit or a minted quest reward.
    auto purchase=transfer;purchase.definition=grant;purchase.journal=before();
    purchase.definition.reward=tq::MintReward{"stock.buy_quest",100,false,true};
    const auto paid_grant=tq::projected_bags(purchase.definition,purchase.scope,purchase.bags);
    CHECK(tq::valid(purchase)&&paid_grant&&paid_grant->guest.money==100&&paid_grant->guest.custody->money==100&&paid_grant->counterparty->money==700);
    auto cannot_pay=purchase;cannot_pay.bags.guest.money=99;cannot_pay.bags.guest.custody->money=99;CHECK(!tq::valid(cannot_pay));
    cannot_pay=purchase;cannot_pay.bags.counterparty->money=UINT32_MAX-99;CHECK(!tq::valid(cannot_pay));
    cannot_pay=purchase;cannot_pay.definition.reward->from_contact=true;CHECK(!tq::valid(cannot_pay));
    cannot_pay=purchase;cannot_pay.bags.counterparty.reset();CHECK(!tq::valid(cannot_pay));
    tq::Gate payment;auto cost_offer=payment.publish(purchase,now);CHECK(cost_offer);
    auto cost_receipt=payment.take(cost_offer->token,purchase,now);CHECK(cost_receipt);
    CHECK(!payment.claim_reward(*cost_receipt,purchase.scope,before(),purchase.bags)); // no canonical task
    auto cost=payment.claim_reward(*cost_receipt,purchase.scope,granted(),purchase.bags);CHECK(cost&&cost->to_contact&&!cost->from_contact);
    CHECK(payment.finish(*cost_receipt,purchase.scope,granted(),*paid_grant)&&!payment.claim_reward(*cost_receipt,purchase.scope,granted(),purchase.bags));
    auto purchase_finish=transfer;purchase_finish.definition.reward=purchase.definition.reward;
    const auto paid_finish=tq::projected_bags(purchase_finish.definition,purchase_finish.scope,purchase_finish.bags);CHECK(paid_finish&&paid_finish->guest.money==100);
    tq::Gate turn_in_cost;cost_offer=turn_in_cost.publish(purchase_finish,now);CHECK(cost_offer);
    auto swapped=purchase_finish;swapped.definition.reward->to_contact=false;swapped.definition.reward->from_contact=true;
    CHECK(!turn_in_cost.take(cost_offer->token,swapped,now)); // rebound callback direction never reuses prior offer
    tq::Gate stale;offer=stale.publish(s,now);CHECK(offer);CHECK(!stale.take(offer->token,s,now+std::chrono::seconds(9)));
    offer=stale.publish(s,now);CHECK(offer);lease.retire();CHECK(!stale.take(offer->token,s,now));
    std::cout<<"TYPED_STOCK_QUEST_CONTRACT_OK native-derived one transition, exact one-time private mint or conserved NPC transfer\n";
}
