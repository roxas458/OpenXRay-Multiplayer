#include "stock_dialogue_graph.hpp"
#include <iostream>
using namespace oxrmp;namespace sd=stock_dialogue;namespace tq=typed_stock_quest;
#define CHECK(x) do{if(!(x)){std::cerr<<"stock dialogue graph "<<__LINE__<<": " #x "\n";return 1;}}while(false)
int main(){
    const stock_quest::Context ctx{{{1,2},{3,4}},12,13,1,reinterpret_cast<void*>(1),reinterpret_cast<void*>(2)};
    lifetime::Owner lease,actor,scene,owner;int npc=1,body=2,client=3,bag=4,story=5;
    tq::Scope scope{ctx,3,7,9,10,11,12,{4,5},lease.mark(),actor.mark(),scene.mark(),owner.mark(),&npc,&body,&client};
    const tq::BagStamp bags{{&bag,7,100,1,{}},{&story,0,500,2,{}}};
    const stock_quest::View journal{ctx,{},{}};
    sd::Graph graph{"guide_topic","Talk",0,{}, {}, "",{
        {"0","Ask","Ask",{}, {}, "", "",{"1"},false},
        {"1","Can you help?","Can you help?",{}, {}, "", "",{"2","3"},false},
        {"2","Yes","Yes",{}, {}, "", "",{"4"},false},
        {"3","No","No",{}, {}, "", "",{},true},
        {"4","Thank you","Thank you",{}, {}, "", "accept_info",{},false}
    }};
    tq::Definition grant{tq::Kind::grant,"guide_topic","4","accept_info","stock_task","done_info","Thank you",{}, {},{},{"source", "caption","task","objective","1"}};
    sd::Frame f{scope,graph,journal,bags,{"0","1","2","3","4"},{{"4",grant}}, {},"Guide"};
    CHECK(sd::valid(f));sd::Session s;auto now=tq::Clock::now();
    auto offer=s.begin(f,now);CHECK(offer&&offer->options.size()==1&&offer->options.front().id=="0");
    auto first=s.choose(f,offer->token,"0",now);
    CHECK(first&&first->selected=="Ask"&&first->npc_reply=="Can you help?"&&first->next&&first->next->options.size()==2&&!first->quest);
    CHECK(!s.choose(f,offer->token,"2",now)); // old click cannot advance new choice.
    auto other=f;other.scope.peer=4;CHECK(!s.current(other,now));
    auto ready=first->next;auto done=s.choose(f,ready->token,"2",now);
    CHECK(done&&done->selected=="Yes"&&done->npc_reply=="Thank you"&&!done->next&&done->quest&&done->quest->phrase=="4"&&!s.active());
    CHECK(!s.choose(f,ready->token,"2",now));
    offer=s.begin(f,now);CHECK(offer);first=s.choose(f,offer->token,"0",now);CHECK(first&&first->next);
    done=s.choose(f,first->next->token,"3",now);CHECK(done&&!done->quest&&!done->next&&done->selected=="No");
    auto with_condition=f;with_condition.graph.nodes[2].condition="check_supply";with_condition.reviewed={{"2","medkit"}};
    offer=s.begin(with_condition,now);CHECK(offer);auto rebound=with_condition;rebound.reviewed["2"]="bread";
    CHECK(!s.choose(rebound,offer->token,"0",now)&&!s.active()); // same predicate name and boolean, different exact loaded body
    offer=s.begin(f,now);CHECK(offer);auto changed=f;changed.graph.nodes[1].text="Changed";
    CHECK(!s.choose(changed,offer->token,"0",now)&&!s.active());
    offer=s.begin(f,now);CHECK(offer);CHECK(!s.choose(f,offer->token,"0",now+std::chrono::seconds(30)));
    auto ambiguous=f;ambiguous.graph.nodes[0].next.push_back("5");ambiguous.graph.nodes.push_back({"5","Other","Other",{}, {}, "", "",{},false});ambiguous.eligible.insert("5");
    CHECK(sd::valid(ambiguous)&&!s.begin(ambiguous,now)); // NPC random tie cannot be guessed
    auto loop=f;loop.graph.nodes[4].next={"0"};CHECK(!sd::valid(loop));
    auto nonterminal=f;nonterminal.graph.nodes[2].info="would_mutate";CHECK(!sd::valid(nonterminal));
    auto final_speech=f;final_speech.graph.nodes[2].info="accept_info";final_speech.graph.nodes[4].info.clear();
    auto spoken_grant=grant;spoken_grant.phrase="2";final_speech.effects={{"2",spoken_grant}};
    CHECK(sd::valid(final_speech));offer=s.begin(final_speech,now);CHECK(offer);first=s.choose(final_speech,offer->token,"0",now);
    CHECK(first&&first->next);done=s.choose(final_speech,first->next->token,"2",now);
    CHECK(done&&done->quest&&done->quest->phrase=="2"&&done->npc_reply=="Thank you");
    auto depends=final_speech;depends.graph.nodes[4].have={"accept_info"};CHECK(!sd::valid(depends));
    auto unavailable=f;unavailable.effects.clear();offer=s.begin(unavailable,now);CHECK(offer);
    first=s.choose(unavailable,offer->token,"0",now);CHECK(first&&first->next&&first->next->options.size()==1&&first->next->options.front().id=="3");
    lease.retire();CHECK(!s.current(unavailable,now));
    std::cout<<"STOCK_DIALOGUE_GRAPH_OK exact alternating source graph, one terminal effect, replay/ambiguity/expiry rejected\n";
}
