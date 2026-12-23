#include "oxrmp/party_quest.hpp"
#include <iostream>
using namespace oxrmp;
namespace q=party_quest;
#define CHECK(b) do{if(!(b)){std::cerr<<"quest line "<<__LINE__<<": " #b "\n";return 1;}}while(false)
// Controlled owner-thread substitutes for member, native actor, proximity, NPC and rucksack.
// The separate native bridge re-observes these values; none is a client claim.
struct Scene {
    q::Scope scope;personal::Guid member;std::uint64_t peer,token;std::uint16_t actor,npc;bool valid=true;unsigned eligible_medkits=0;
    q::Contact current()const{return {scope,member,peer,token,actor,npc,88,54,eligible_medkits};}
};
int main(){
    const party_profile::World world{{11,12},{31,32}};
    Profile profile{Game::call_of_pripyat,"openxray16:zaton",party_profile::manifest(world,"q"),wire_version};
    const q::Scope scope{{99,100},55,campaign_level_id(profile.adapter),3};
    auto A=personal::bind_guest(profile,scope.campaign,{9,1}),B=personal::bind_guest(profile,scope.campaign,{9,2});
    const q::Rule rule{{721,91,0},88,54,"Field supplies","Bring one field medkit"};
    q::Host host(profile,scope,rule);
    auto supplies=personal::starter(),nothing=supplies;nothing.items.erase(nothing.items.begin()+2);
    CHECK(host.enroll(*A,{4,supplies})&&host.enroll(*B,{7,nothing}));
    Scene fox{scope,A->player(),2,99,21,81},raven{scope,B->player(),3,99,24,81};
    auto verify=[](const Scene& scene,const q::Request&,const q::Rule&){return scene.valid?std::optional<q::Contact>{scene.current()}:std::nullopt;};
    const auto observe=[&](const Scene& s){return [&,s](const q::Request& r,const q::Rule& v){return verify(s,r,v);};};
    auto request=[&](const Scene& s,std::uint64_t seq,q::Action act){return q::Request{host.scope(),host.revision(),s.token,seq,act};};
    static_assert(!q::native_executor_available());
    std::uint64_t fox_peer=2,raven_peer=3;
    auto id=[&](const personal::Binding& b,std::uint64_t peer,const q::Scope& s){
        return s==host.scope()&&((b.player()==A->player()&&peer==fox_peer)||(b.player()==B->player()&&peer==raven_peer));};
    const auto save=host.checkpoint();
    { // A nested action during native inspection can neither commit nor edit another member.
        auto first=request(fox,1,q::Action::take);bool reentered=false;
        auto collision=[&](const auto&,const auto&)->std::optional<q::Contact>{
            reentered=host.apply(*A,2,first,id,observe(fox))==q::Result::busy&&!host.restore(save,5)&&!host.replace_inventory(*B,7,supplies);
            auto proof=fox.current();proof.section++;return proof;
        };
        CHECK(host.apply(*A,2,first,id,collision)==q::Result::denied&&reentered&&!host.accepted_by()&&host.next_sequence(*A)==2);
    }
    auto take=request(fox,2,q::Action::take);CHECK(host.apply(*A,2,take,id,observe(fox))==q::Result::committed);
    CHECK(host.apply(*A,2,take,id,observe(fox))!=q::Result::committed);
    auto turn=request(raven,1,q::Action::turn_in);CHECK(host.apply(*B,3,turn,id,observe(raven))==q::Result::missing_item);
    CHECK(host.journal()->rows[0].phase==QuestPhase::active&&!host.reward_owner());
    auto wrong=request(raven,2,q::Action::turn_in);
    const auto fox_nonce=host.next_sequence(*A);CHECK(host.apply(*A,3,wrong,id,observe(raven))==q::Result::denied&&host.next_sequence(*A)==fox_nonce);
    auto distant=raven;distant.valid=false;CHECK(host.apply(*B,3,wrong,id,observe(distant))==q::Result::denied);
    CHECK(host.apply(*B,3,wrong,id,observe(raven))==q::Result::denied); // moving closer doesn't revive a rejected request
    auto replaced=raven;replaced.token++;
    CHECK(host.apply(*B,3,request(raven,3,q::Action::turn_in),id,observe(replaced))==q::Result::denied);
    // Legitimate external inventory change is bound to the exact previously observed record.
    CHECK(!host.replace_inventory(*B,6,supplies)&&host.replace_inventory(*B,7,supplies));
    CHECK(host.apply(*B,3,wrong,id,observe(raven))!=q::Result::committed);
    const auto no_native=request(raven,4,q::Action::turn_in);
    CHECK(host.apply(*B,3,no_native,id,observe(raven))==q::Result::missing_item); // a former sidecar is NOT sufficient
    raven.eligible_medkits=2;
    CHECK(host.apply(*B,3,request(raven,5,q::Action::turn_in),id,observe(raven))==q::Result::denied);
    raven.eligible_medkits=1;
    CHECK(host.apply(*B,3,no_native,id,observe(raven))==q::Result::denied&&!host.reward_owner());
    raven.peer=raven_peer=5; // a replacement connection cannot reset the original replay floor
    CHECK(host.apply(*B,5,no_native,id,observe(raven))==q::Result::denied&&host.next_sequence(*B)==6);
    const auto pay=request(raven,host.next_sequence(*B),q::Action::turn_in);
    CHECK(host.apply(*B,3,pay,id,observe(raven))==q::Result::denied&&host.next_sequence(*B)==6);
    CHECK(host.apply(*B,5,pay,id,observe(raven))==q::Result::committed);
    CHECK(host.state_for(*A)->state==supplies&&host.state_for(*B)->revision==9);
    CHECK(!q::count(host.state_for(*B)->state,personal::Kind::medkit)&&q::count(host.state_for(*B)->state,personal::Kind::antirad)==1);
    CHECK(host.reward_owner()==B->player()&&host.journal()->rows[0].phase==QuestPhase::completed);
    CHECK(host.accepted_by()==A->player());
    auto stock=std::make_shared<JournalBook>();stock->epoch=scope.epoch;stock->revision=3;
    stock->rows={{{184,88,0},0,QuestPhase::failed,false,"Another job","Failed"}};
    auto combined=host.project(stock,scope.level);CHECK(combined&&combined->rows.size()==2&&combined->rows.front()==stock->rows.front());
    stock->omitted=1;CHECK(!host.project(stock,scope.level));stock->omitted=0;stock->rows[0].key=rule.key;
    CHECK(!host.project(stock,scope.level));
    const auto final=host.revision();CHECK(host.apply(*B,5,pay,id,observe(raven))!=q::Result::committed&&host.revision()==final);
    auto twice=request(fox,8,q::Action::turn_in);CHECK(host.apply(*A,2,twice,id,observe(fox))!=q::Result::committed);
    // Late guest's standard full-book receiver observes completed; no rewarded side effect.
    const auto book=host.journal();auto plan=journal_plan(scope.level,{},book);JournalReceiver late;
    CHECK(late.begin(scope.level,plan,scope.epoch));
    for(std::size_t n=0;n<book->rows.size();n++)CHECK(late.append(scope.level,{scope.level,plan.revision,static_cast<std::uint16_t>(n),book->rows[n],scope.epoch},scope.epoch));
    CHECK(late.complete_book()&&late.complete_book()->rows[0].phase==QuestPhase::completed&&host.revision()==final);
    CHECK(!host.restore(save,3)&&host.restore(save,5));
    CHECK(host.apply(*B,5,pay,id,observe(raven))==q::Result::stale&&!host.reward_owner()&&host.journal()->rows.empty());
    CHECK(host.state_for(*B)->state==nothing&&host.state_for(*A)->state==supplies);
    // Full inventory rejects reward without spending or advancing the quest.
    auto full=supplies;full.hand=0;full.items.clear();
    for(unsigned n=1;n<=personal::capacity;++n)full.items.push_back({static_cast<std::uint16_t>(n),
        n==1?personal::Kind::medkit:personal::Kind::bread,static_cast<std::uint16_t>(n==1?2:1),1000,0});
    CHECK(host.replace_inventory(*B,7,full));fox.scope=raven.scope=host.scope();
    CHECK(host.apply(*A,2,request(fox,host.next_sequence(*A),q::Action::take),id,observe(fox))==q::Result::committed);
    raven.eligible_medkits=2;const auto before=host.revision();
    CHECK(host.apply(*B,5,request(raven,host.next_sequence(*B),q::Action::turn_in),id,observe(raven))==q::Result::full);
    CHECK(host.revision()==before&&host.state_for(*B)->state==full&&!host.reward_owner());
    std::cout<<"GUEST_A_TAKES_GUEST_B_PAYS_OWN_ITEM_SHARED_TERMINAL_ONCE_ROLLBACK_FENCES_STALE_OK\n";
}
