#pragma once
#include "stock_registry_xml_pins.hpp"
#include "stock_registry_world_reads.hpp"
#include "stock_universal_dialogue.hpp"
#include "stock_quest_inquiry.hpp"
#include "typed_stock_quest.hpp"
#include "stock_alife_condition_rules.hpp"
#include "stock_story_life_rules.hpp"
#include "stock_actor_wallet_condition_rules.hpp"
#include "stock_faction_dialogue_rules.hpp"
#include "stock_party_recruitment_rules.hpp"
#include "stock_zulus_counter_rules.hpp"
#include "stock_kovalsky_dialogue_rules.hpp"
#include "stock_campaign_custody_rules.hpp"
#include "stock_shared_turnin_rules.hpp"
#include "stock_pripyat_start_rules.hpp"
#include "stock_route_autosave.hpp"
#include <functional>
namespace oxrmp::stock_dialogue {
namespace tq=typed_stock_quest;
inline constexpr std::size_t condition_limit=8;
inline constexpr std::size_t topic_source_limit=256; // existing host-side unique installed topic bound
inline constexpr std::size_t topic_offer_limit=8;    // authenticated native CHOOSE row budget
inline bool condition_names(const std::vector<std::string>& callbacks){
    if(callbacks.size()>condition_limit)return false;
    std::set<std::string> seen;
    for(const auto& callback:callbacks)if(!tq::id(callback)||!seen.insert(callback).second)return false;
    return true;
}
// These exact CoP world predicates ignore both speaker arguments. They
// are eligible for independent native level review on either speaker's
// original phrase; every other NPC-side callback remains unsupported.
inline bool world_condition_name(std::string_view callback)noexcept{
    return callback=="dialogs.level_zaton"||callback=="dialogs.not_level_zaton"||
           callback=="dialogs.level_jupiter"||callback=="dialogs.not_level_jupiter"||
           callback=="dialogs.level_pripyat"||callback=="dialogs.not_level_pripyat";
}
// The exact original surge-manager predicates are likewise independent
// of the two speaker arguments. Every other NPC callback remains excluded.
inline bool surge_condition_name(std::string_view callback)noexcept{
    return callback=="dialogs.is_surge_running"||callback=="dialogs.is_surge_not_running";
}
inline bool alife_condition_name(std::string_view callback)noexcept{
    return stock_alife_condition::find(callback)!=nullptr;
}
inline bool story_life_condition_name(std::string_view callback)noexcept{return stock_story_life_condition::find(callback)!=nullptr;}
inline bool shared_world_condition_name(std::string_view callback)noexcept{
    return world_condition_name(callback)||surge_condition_name(callback)||alife_condition_name(callback)||story_life_condition_name(callback)||stock_raid::find(callback);
}
// Exact original db.actor predicates do not inspect either speaker;
// their actor alias is reviewed and substituted by the requesting member's
// private finite wallet, not the NPC's purse or the host actor's balance.
inline bool actor_wallet_condition_name(std::string_view callback)noexcept{
    return stock_actor_wallet_condition::find(callback)!=nullptr;
}
inline bool speaker_independent_condition_name(std::string_view callback)noexcept{
    return shared_world_condition_name(callback)||actor_wallet_condition_name(callback);
}
struct PredicateRead{
    std::string shape;bool passed{};
    bool operator==(const PredicateRead& x)const{return shape==x.shape&&passed==x.passed;}
};
using PredicateReads=std::vector<PredicateRead>;
using ReviewedConditions=std::map<std::string,PredicateReads>;
// Stock Precondition is an ordered conjunction. We inspect EVERY original
// predicate (not execute it), even when XML or an earlier predicate is false.
// This records masked reads and refuses unknown callbacks rather than treating
// a short-circuited unsupported original effect as safe. No partial proof.
template<class Review> std::optional<bool> callback_conjunction(const std::vector<std::string>& callbacks,bool allowed,
    PredicateReads& identities,Review&& review){
    if(!condition_names(callbacks)||!identities.empty())return {};
    PredicateReads captured;captured.reserve(callbacks.size());
    for(const auto& callback:callbacks){
        std::string shape;
        const auto pass=review(callback,shape);
        if(!pass||shape.empty()||shape.size()>128)return {};
        captured.push_back({std::move(shape),*pass});
        if(!*pass)allowed=false;
    }
    identities=std::move(captured);return allowed;
}
// Actual local CPhrase graph metadata only. No raw wire IDs, task construction,
// callback dispatch or personal payment. Node parity is derived from root 0.
struct Node{
    std::string id,text,label;
    std::vector<std::string> have,lacks;
    std::vector<std::string> conditions;std::string info;
    std::vector<std::string> next;
    bool finalizer{};std::string action{}; // actual stock action: this path is never executed
    std::string disable{}; // exactly one original XML disable_info; distinct pure give/disable pair or one removal
    std::vector<std::string> more_info{}; // remaining original ordered pure give_info list
    std::vector<std::string> more_actions{}; // only the exact reviewed Azot original root package
    bool operator==(const Node& n)const{return std::tie(id,text,label,have,lacks,conditions,info,next,finalizer,action,disable,more_info,more_actions)==std::tie(n.id,n.text,n.label,n.have,n.lacks,n.conditions,n.info,n.next,n.finalizer,n.action,n.disable,n.more_info,n.more_actions);}
};
struct Graph{
    std::string id,caption;int priority{};
    std::vector<std::string> have,lacks,conditions;
    std::vector<Node> nodes;
    std::string topic_action{}; // actual stock inert topic-level action (not a spoken phrase action)
    bool generic_npc_opening{}; // actual live start source, never a selectable member topic
    bool operator==(const Graph& x)const{return std::tie(id,caption,priority,have,lacks,conditions,nodes,topic_action,generic_npc_opening)==std::tie(x.id,x.caption,x.priority,x.have,x.lacks,x.conditions,x.nodes,x.topic_action,x.generic_npc_opening);}
    const Node* get(const std::string& id)const{for(const auto& n:nodes)if(n.id==id)return &n;return nullptr;}
};
inline bool flags(const std::vector<std::string>& have,const std::vector<std::string>& lacks){
    if(have.size()+lacks.size()>32)return false;
    std::set<std::string> seen;for(const auto* list:{&have,&lacks})for(const auto& id:*list)if(!tq::id(id)||!seen.insert(id).second)return false;
    return true;
}
// Only original side-effect-free NPC alternatives with precisely the SAME
// ordered actor successors and finalizer can be treated as flavor text.
// Different eligibility flags are evaluated against the current host state;
// no callback or information transfer may be hidden by choosing one branch.
inline bool info_effect(const Node& n){return !n.info.empty()||!n.disable.empty()||!n.more_info.empty();}
inline bool equivalent_npc_reply(const Node& a,const Node& b){
    return a.action.empty()&&b.action.empty()&&!info_effect(a)&&!info_effect(b)&&
        a.conditions.empty()&&b.conditions.empty()&&a.next==b.next&&a.finalizer==b.finalizer;
}
// Original info effects may have no continuation or only unconditional,
// purely decorative terminal NPC replies. A new task/info condition may not
// be hidden behind a not-yet-executed original transition.
// The exact original Zulus party-report dialogue gives its told flag
// before evaluating two complementary, entirely passive NPC replies.
inline bool count_closing_replies(const Graph& g,const Node& n){
    namespace z=stock_zulus_counter;
    if(g.id!=z::topic||g.nodes.size()!=3||!g.conditions.empty()||!g.topic_action.empty()||
       g.have!=std::vector<std::string>{"jup_b218_pripyat_group_gathering"}||
       g.lacks!=std::vector<std::string>{std::string(z::told),"jup_b218_gather_squad_complete"}||
       n.id!="0"||n.info!=z::told||!n.more_info.empty()||!n.disable.empty()||!n.action.empty()||
       !n.conditions.empty()||!n.have.empty()||!n.lacks.empty()||n.next!=std::vector<std::string>{"1","2"})return false;
    for(const auto& id:n.next){const auto* reply=g.get(id);
        if(!reply||reply->text.empty()||!reply->next.empty()||reply->finalizer||info_effect(*reply)||!reply->action.empty()||
           !reply->have.empty()||!reply->lacks.empty()||reply->conditions.size()!=1)return false;
        const auto* rule=z::find(reply->conditions.front());if(!rule||!z::allowed(*rule,g.id,id))return false;
    }return true;
}
// Closed original Jupiter and Zaton topic rows with one member flag followed
// by two complementary, unrelated canonical-info NPC terminal answers.
// Identifiers/topology are compatibility metadata; localized lines and
// native info owners always come from the mounted game.
struct FlagClosingRule{
    std::string_view level,topic,profile,alternate_profile,give,required,additional_required,
        other_lack,branch;
    bool positive_first{},reverse_lacks{};
};
inline constexpr std::array<FlagClosingRule,9> flag_closing_rules{{
    {"jupiter","jup_a6_stalker_barmen_pripyat_group","jup_a6_stalker_barmen","","jup_a6_stalker_barmen_pripyat_group_told",
     "jup_b218_pripyat_group_gathering","","jup_b218_gather_squad_complete","jup_a6_freedom_leader_pripyat_group_known",true,false},
    {"jupiter","jup_a6_stalker_medik_pripyat_group","jup_a6_stalker_medik","","jup_a6_stalker_medik_pripyat_group_told",
     "jup_b218_pripyat_group_gathering","","jup_b218_gather_squad_complete","jup_b218_stalker_agreed",false,false},
    {"jupiter","jup_b217_stalker_tech_about_sci_guards","jup_b217_stalker_tech","","jup_b217_stalker_tech_about_sci_guards",
     "jup_b47_bunker_guards_started","","jup_b47_bunker_guards_done","jup_a6_duty_work_with_sci",false,false},
    {"jupiter","jup_b217_stalker_tech_about_sci_helpers","jup_b217_stalker_tech","","jup_b217_stalker_tech_about_sci_helpers",
     "jup_b6_employ_stalker","","jup_b6_employed_stalker","jup_a6_duty_work_with_sci",false,false},
    {"jupiter","jup_a10_stalker_vano_about_stolen_items","jup_a10_stalker_vano","","jup_a10_stalker_vano_about_stolen_items",
     "jup_b202_actor_items_stolen","","jup_b202_actor_find_snag","jup_a10_vano_give_task_end",false,false},
    {"jupiter","jup_a12_stalker_prisoner_come_with_me","jup_a12_stalker_prisoner","jup_b6_stalker_prisoner","jup_a12_stalker_prisoner_come_with_me",
     "jup_a12_stalkers_on_base","jup_b218_pripyat_group_gathering","jup_b218_gather_squad_complete","jup_b6_prisoner_employed",false,true},
    // The raid warning changes the canonical story flag. The installed victim
    // and raid logic remain the sole owners of their subsequent state changes.
    {"zaton","zat_b7_stalkers_victims_actor_start_dialog","zat_b7_stalker_victim_1","","zat_b7_stalkers_victims_know_about_raid",
     "zat_b7_raider_plan","","zat_b7_stalkers_raiders_attack_started","zat_b7_actor_with_bandits",false,false},
    {"zaton","zat_b7_stalker_squad_leader_come_with_me","zat_b7_stalker_victim_1","","zat_b7_stalker_squad_leader_come_with_me",
     "jup_b218_pripyat_group_gathering","","jup_b218_gather_squad_complete","jup_b218_soldier_agreed",false,true},
    {"zaton","zat_a2_stalker_barmen_about_sci_guards","zat_a2_stalker_barmen","","zat_a2_stalker_barmen_about_sci_guards",
     "jup_b47_bunker_guards_started","","jup_b47_bunker_guards_done","zat_b5_stalker_leader_dead",false,false}
}};
inline const FlagClosingRule* flag_closing_rule(std::string_view topic)noexcept{
    for(const auto& r:flag_closing_rules)if(r.topic==topic)return &r;
    return nullptr;
}
inline bool flag_closing_profile(const FlagClosingRule& r,std::string_view profile)noexcept{
    return profile==r.profile||(!r.alternate_profile.empty()&&profile==r.alternate_profile);
}
inline bool flag_closing_contact(const FlagClosingRule& r,std::string_view level,std::string_view profile,std::string_view community)noexcept{
    return r.level==level&&community=="stalker"&&flag_closing_profile(r,profile);
}
inline bool flag_closing_replies(const Graph& g,const Node& n){
    const auto* r=flag_closing_rule(g.id);if(!r)return false;
    std::vector<std::string> have{std::string(r->required)},lacks{std::string(r->give),std::string(r->other_lack)};
    if(!r->additional_required.empty())have.emplace_back(r->additional_required);
    if(r->reverse_lacks)std::reverse(lacks.begin(),lacks.end());
    if(g.nodes.size()!=3||!g.caption.empty()||g.priority||!g.conditions.empty()||!g.topic_action.empty()||
       g.have!=have||g.lacks!=lacks||n.id!="0"||n.text!=g.id+"_0"||n.finalizer||n.info!=r->give||
       !n.more_info.empty()||!n.disable.empty()||!n.action.empty()||!n.conditions.empty()||
       !n.have.empty()||!n.lacks.empty()||n.next!=std::vector<std::string>{"1","2"})return false;
    const auto flag=std::vector<std::string>{std::string(r->branch)},empty=std::vector<std::string>{};
    for(const auto& id:n.next){
        const auto* reply=g.get(id);const bool positive=(id=="1")==r->positive_first;
        if(!reply||reply->text!=g.id+"_"+id||info_effect(*reply)||!reply->action.empty()||
           !reply->next.empty()||!reply->conditions.empty()||reply->finalizer||
           reply->have!=(positive?flag:empty)||reply->lacks!=(positive?empty:flag))return false;
    }
    return true;
}
inline bool verified_closing_replies(const Graph& g,const Node& n){
    return count_closing_replies(g,n)||flag_closing_replies(g,n);
}
inline bool pure_closing_replies(const Graph& g,const Node& n){
    const Node* first=nullptr;
    for(const auto& id:n.next){
        const auto* reply=g.get(id);
        if(!reply||!reply->next.empty()||!reply->have.empty()||!reply->lacks.empty()||!reply->conditions.empty()||
           info_effect(*reply)||!reply->action.empty()||(first&&!equivalent_npc_reply(*first,*reply)))return false;
        if(!first)first=reply;
    }
    return true;
}
// Only an actual pure member give (no arbitrary action/removal) followed
// by unconditional side-effect-free original NPC text and real successors.
// This is an intermediate original story choice, not a terminal/reward hack.
inline bool stageable_topic(const Graph& g){return std::all_of(g.conditions.begin(),g.conditions.end(),shared_world_condition_name);}
inline bool pure_staged_replies(const Graph& g,const Node& n){
    if(!stageable_topic(g)||n.info.empty()||!n.disable.empty()||!n.action.empty()||n.next.empty())return false;
    const Node* first=nullptr;
    for(const auto& id:n.next){
        const auto* reply=g.get(id);
        if(!reply||reply->next.empty()||!reply->have.empty()||!reply->lacks.empty()||!reply->conditions.empty()||
           reply->text.empty()||info_effect(*reply)||!reply->action.empty()||(first&&!equivalent_npc_reply(*first,*reply)))return false;
        if(!first)first=reply;
    }
    return first!=nullptr;
}
// A real stock member give can change which NPC answer is eligible.
// Admit only the exact mutually exclusive single-flag pair: cold answer
// requires absence (may repeat that same flag), warm answer requires the
// just-given flag and has no effect; the authored onward choices coincide.
// Never choose or display the cold answer before the real stock commit.
inline const Node* reactive_member_reply(const Graph& g,const Node& n){
    if(!stageable_topic(g)||n.info.empty()||!n.more_info.empty()||!n.disable.empty()||!n.action.empty()||n.next.size()!=2)return nullptr;
    const Node* cold=nullptr;const Node* warm=nullptr;
    for(const auto& id:n.next){const auto* reply=g.get(id);
        if(!reply||reply->text.empty()||reply->next.empty()||!reply->conditions.empty()||!reply->action.empty()||!reply->disable.empty()||!reply->more_info.empty())return nullptr;
        if((reply->have.size()==1&&reply->have.front()==n.info)&&reply->lacks.empty()&&reply->info.empty()&&!warm)warm=reply;
        else if((reply->lacks.size()==1&&reply->lacks.front()==n.info)&&reply->have.empty()&&(reply->info.empty()||reply->info==n.info)&&!cold)cold=reply;
        else return nullptr;
    }
    return cold&&warm&&cold->next==warm->next?warm:nullptr;
}
// The stock NPC can itself give an original pure story flag while
// answering. Its parent's selected member utterance must be side-effect
// free, and npc_after() must find that exact unique actual eligible reply.
inline bool staged_faction_npc(const Graph& g,const Node& n){
    if(n.conditions.size()!=1||n.info.empty()||!n.more_info.empty()||n.lacks.size()!=1||n.lacks.front()!=n.info||!n.have.empty()||n.next.size()!=1)return false;
    const auto* r=stock_faction_dialogue::find(n.conditions.front());
    return r&&r->test==stock_faction_dialogue::Test::not_enemy&&stock_faction_dialogue::allows(*r,g.id,n.id,true)&&
        n.info==stock_faction_dialogue::told(r->duty)&&n.next.front()=="11";
}
inline bool pure_staged_npc(const Graph& g,const Node& n){
    return stageable_topic(g)&&!n.info.empty()&&n.disable.empty()&&n.action.empty()&&
        (n.conditions.empty()||staged_faction_npc(g,n))&&!n.text.empty()&&!n.next.empty();
}
// Original NPC XML flag + reviewed positive native wallet credit, then
// exactly one actual final member break_dialog line. This is not a debit,
// arbitrary action, auto-close or new payout on the subsequent member line.
inline bool money_staged_npc_close(const Graph& g,const Node& n){
    const auto* money=stock_dialogue_money::find(n.action);
    if(!stageable_topic(g)||!money||money->payment||n.info.empty()||!n.more_info.empty()||!n.disable.empty()||!n.conditions.empty()||n.next.size()!=1)return false;
    const auto* close=g.get(n.next.front());
    return close&&close->finalizer&&close->next.empty()&&!close->text.empty()&&close->action=="dialogs.break_dialog"&&
        !info_effect(*close)&&close->have.empty()&&close->lacks.empty()&&close->conditions.empty();
}
inline bool stageable(const tq::Definition& d){
    return (d.kind==tq::Kind::story||d.kind==tq::Kind::story_sequence||d.kind==tq::Kind::grant)&&
        !d.reward&&!d.item_payment&&!d.info_action&&!d.close_member_first&&!d.replacement;
}
inline bool money_close_effect(const Graph& g,const Node& n,const tq::Definition& d){
    return money_staged_npc_close(g,n)&&d.kind==tq::Kind::story&&tq::story_money_helper(d)&&d.reward&&
        d.reward->stock_member_first&&!*d.reward->stock_member_first&&!d.reward->from_contact&&!d.reward->to_contact&&d.reward->action==n.action;
}
inline bool stageable_effect(const Graph& g,const Node& n,const tq::Definition& d){return stageable(d)||money_close_effect(g,n,d);}
// A stock "ask another question" hub consists of an invisible member line
// followed by an invisible NPC line. The originals automatically say BOTH and
// present the latter's outgoing REAL member choices. Keep all source vertices
// and edges in the visit identity. No synthetic phrase or stateful loop.
// CPhraseDialog::Load/AddPhrase starts at XML root 0. Vanilla also has
// completely disconnected empty dummy lines (e.g. Vano debt row 12), which
// stock never loads. Normalize ONLY those proven inert rows; an unreachable
// action, text, condition, edge, or attached dummy remains an error.
inline bool dormant_leaf(const Graph& g,const Node& n){
    if(n.id=="0"||!n.text.empty()||!n.label.empty()||!n.next.empty()||n.finalizer||info_effect(n)||!n.action.empty()||
       !n.have.empty()||!n.lacks.empty()||!n.conditions.empty())return false;
    return std::none_of(g.nodes.begin(),g.nodes.end(),[&](const Node& parent){return std::find(parent.next.begin(),parent.next.end(),n.id)!=parent.next.end();});
}
inline void strip_dormant_leaves(Graph& g){
    // Never let normalization hide a malformed/duplicate XML ID.
    std::set<std::string> ids,dormant;
    for(const auto& n:g.nodes)if(!tq::id(n.id)||!ids.insert(n.id).second)return;
    for(const auto& n:g.nodes)if(dormant_leaf(g,n))dormant.insert(n.id);
    g.nodes.erase(std::remove_if(g.nodes.begin(),g.nodes.end(),[&](const Node& n){return dormant.count(n.id)!=0;}),g.nodes.end());
}
inline bool has_silent_nodes(const Graph& g){
    return std::any_of(g.nodes.begin(),g.nodes.end(),[](const Node& n){return n.text.empty();});
}
inline std::optional<std::map<std::string,bool>> pure_hub_roles(const Graph& g){
    const Node* root=g.get("0");if(!root||root->text.empty()||!g.conditions.empty())return {};
    std::map<std::string,bool> side{{root->id,true}};
    std::vector<const Node*> todo{root};
    const Node* auto_member=nullptr;const Node* auto_npc=nullptr;
    while(!todo.empty()){
        const auto* n=todo.back();todo.pop_back();const bool member=side.at(n->id);
        if(!n->have.empty()||!n->lacks.empty()||!n->conditions.empty()||info_effect(*n)||!n->action.empty()||
           (member&&n->next.size()>1))return {};
        if(n->text.empty()){
            auto& target=member?auto_member:auto_npc;
            if(target||n->finalizer||n->next.empty())return {};
            target=n;
        }
        for(const auto& id:n->next){
            const auto* child=g.get(id);if(!child)return {};
            const auto found=side.emplace(id,!member);
            if(found.second)todo.push_back(child);else if(found.first->second==member)return {};
        }
    }
    if(side.size()!=g.nodes.size()||!auto_member||!auto_npc||
       auto_member->next.front()!=auto_npc->id)return {};
    // Never auto-select between a real option and a dummy, or suppress a
    // spoken line when the automatic NPC is entered from some other line.
    for(const auto& n:g.nodes)for(const auto& id:n.next){
        if(id==auto_member->id&&(n.next.size()!=1||n.text.empty()))return {};
        if(id==auto_npc->id&&n.id!=auto_member->id)return {};
    }
    // Every directed cycle must pass the player's real choices; no unrelated
    // cycles and no closed pocket without an authored way out.
    std::set<std::string> active,done;
    std::function<bool(const Node&)> acyclic=[&](const Node& n){
        if(done.count(n.id))return true;
        if(!active.insert(n.id).second)return false;
        for(const auto& id:n.next)if(id!=auto_member->id&&!acyclic(*g.get(id)))return false;
        active.erase(n.id);done.insert(n.id);return true;
    };
    for(const auto& n:g.nodes)if(!acyclic(n))return {};
    std::set<std::string> can_exit;
    for(std::size_t round=0;round<g.nodes.size();++round){
        const auto was=can_exit.size();
        for(const auto& n:g.nodes)if(n.next.empty()||std::any_of(n.next.begin(),n.next.end(),
            [&](const std::string& id){return can_exit.count(id)!=0;}))can_exit.insert(n.id);
        if(can_exit.size()==was)break;
    }
    if(can_exit.size()!=g.nodes.size())return {};
    return side;
}
// Only these two genuine authored main-party recruitment topic shapes
// use the reviewed original temporary dialog-manager state. Topic-level
// action is not executed by the pinned CPhraseDialog; keep its actual source
// identity, and reject any actual phrase action or other effects here.
inline bool recruitment_topic_shape(const Graph& g){
    namespace rp=stock_party_recruitment;
    const bool guard=std::find(g.conditions.begin(),g.conditions.end(),rp::predicate)!=g.conditions.end();
    if(!guard&&g.topic_action.empty()&&!rp::topic(g.id))return true;
    if(!rp::topic(g.id)||g.conditions.size()!=1||g.conditions.front()!=rp::predicate||g.topic_action!=(g.id==rp::monolith?rp::inert_action:std::string_view{}))return false;
    const auto* root=g.get("0");if(!root||root->finalizer||info_effect(*root)||!root->action.empty()||
        !root->have.empty()||!root->lacks.empty()||!root->conditions.empty())return false;
    const auto common_have=std::vector<std::string>{"jup_b218_pripyat_group_gathering"};
    if(g.have!=common_have)return false;
    const auto leaf=[&](const char* id,const char* flag,const std::vector<std::string>& have,const std::vector<std::string>& lacks){
        const auto* n=g.get(id);return n&&!n->finalizer&&n->next.empty()&&n->action.empty()&&n->disable.empty()&&n->more_info.empty()&&
            n->conditions.empty()&&n->info==flag&&n->have==have&&n->lacks==lacks;
    };
    if(g.id==rp::vano)return g.nodes.size()==3&&root->next==std::vector<std::string>{"1","2"}&&
        g.lacks==std::vector<std::string>{"jup_b218_stalker_agreed","jup_b218_gather_squad_complete"}&&
        leaf("1","jup_b218_stalker_agreed",{"jup_a10_vano_give_task_end"},{})&&leaf("2","",{},{"jup_a10_vano_give_task_end"});
    return g.nodes.size()==4&&root->next==std::vector<std::string>{"1","2","3"}&&
        g.lacks==std::vector<std::string>{"jup_b218_monolith_agreed","jup_b218_gather_squad_complete"}&&
        leaf("1","",{},{"jup_b4_monolith_squad_on_base"})&&
        leaf("2","jup_b218_monolith_agreed",{"jup_b4_monolith_squad_in_freedom","jup_b4_monolith_squad_on_base"},{})&&
        leaf("3","jup_b218_monolith_agreed",{"jup_b4_monolith_squad_in_duty","jup_b4_monolith_squad_on_base"},{});
}
// Exact stock no-note question: the actor's single original story flag,
// followed by Sokolov's passive answer; never admit the item-gift topic.
inline bool sokolov_evacuation_shape(const Graph& g){
    constexpr std::string_view callback="dialogs_jupiter.pri_a15_sokolov_actor_has_not_note";
    if(g.id!="pri_a15_sokolov_evacuation_point")return std::find(g.conditions.begin(),g.conditions.end(),callback)==g.conditions.end();
    if(g.nodes.size()!=2||!g.topic_action.empty()||g.conditions!=std::vector<std::string>{std::string(callback)}||
       g.have!=std::vector<std::string>{"pri_a15_sokolov_jupiter_told"}||
       g.lacks!=std::vector<std::string>{"pri_a15_sokolov_evacuation_point_told","pri_a15_sokolov_evacuation_note_told"})return false;
    const auto* a=g.get("0");const auto* b=g.get("1");if(!a||!b)return false;
    for(const auto* n:{a,b})if(n->text.empty()||n->finalizer||!n->have.empty()||!n->lacks.empty()||!n->conditions.empty()||
        !n->disable.empty()||!n->more_info.empty()||!n->action.empty())return false;
    return a->next==std::vector<std::string>{"1"}&&a->info=="pri_a15_sokolov_evacuation_point_told"&&b->next.empty()&&b->info.empty();
}
// Only the real colonel's spoken return-menu is cyclic. Keep its exact stock
// topology, one pure give and complete branch predicates; never whitelist a
// generic cyclic conversation or weld a synthetic ending onto stock content.
inline bool kovalsky_shape(const Graph& g){
    namespace k=stock_kovalsky;
    if(g.id!=k::topic)return true;
    if(g.nodes.size()!=k::vertices.size()||!g.caption.empty()||g.priority||!g.have.empty()||
       g.lacks!=std::vector<std::string>{"pri_a17_colonel_question_unavailable","pri_b305_fifth_cam_end"}||
       !g.conditions.empty()||!g.topic_action.empty())return false;
    for(const auto& v:k::vertices){
        const auto* n=g.get(v.id);
        if(!n||n->text!=g.id+"_"+v.id||n->next.size()!=v.next.size()||
           !std::equal(n->next.begin(),n->next.end(),v.next.begin())||n->finalizer||
           !n->disable.empty()||!n->more_info.empty()||!n->action.empty()||
           n->info!=(n->id=="1411"?k::heli:""))return false;
        const char* have=n->id=="12112"?"jup_b43_stalker_assistant_met":n->id=="11123"?"pri_a15_sokolov_out":nullptr;
        const char* lacks=n->id=="12111"?"jup_b43_stalker_assistant_met":n->id=="11123"?"pas_b400_sokolov_dead":
            n->id=="11122"?"pri_a15_sokolov_out":n->id=="14"?k::heli:nullptr;
        const auto one=[](const auto& terms,const char* expected){return expected?terms.size()==1&&terms.front()==expected:terms.empty();};
        if(!one(n->have,have)||!one(n->lacks,lacks)||!one(n->conditions,n->id=="11121"?k::source_callback:nullptr))return false;
    }return true;
}
// Two original shared PDA turn-ins: the member action is physically
// settled before the actual terminal stock give-list is ever committed.
inline bool shared_turnin_shape(const Graph& g){
    const auto* r=stock_shared_turnin::find(g.id);if(!r)return false;
    const auto list=[](const auto& a){std::vector<std::string> out;for(const auto* raw:a)if(raw)out.emplace_back(raw);return out;};
    const auto gives=list(r->gives);const auto* root=g.get("0");const auto* reply=g.get(r->member_receipt()?"1":r->terminal());
    const auto plain=[&](const Node& n){return n.have.empty()&&n.lacks.empty()&&n.conditions.empty()&&!n.finalizer&&n.disable.empty()&&n.text==g.id+"_"+n.id;};
    if(r->blackbox()){
        // The original XML's isolated empty dummy 1121 is omitted by the
        // native root-recursive loader. Keep both mutually exclusive
        // actual terminal NPC replies and their original action.
        const auto* other=g.get("2");
        if(!root||!reply||!other||g.nodes.size()!=3||!g.caption.empty()||g.priority||!g.topic_action.empty()||
           g.conditions!=std::vector<std::string>{r->condition}||g.have!=list(r->have)||g.lacks!=list(r->lacks)||
           !plain(*root)||root->next!=std::vector<std::string>{"1","2"}||!root->action.empty()||!root->more_actions.empty()||info_effect(*root))return false;
        const auto terminal=[&](const Node& n,bool materials){
            return n.text==g.id+"_"+n.id&&!n.finalizer&&n.disable.empty()&&n.conditions.empty()&&n.next.empty()&&
                n.action==r->action&&n.more_actions.empty()&&n.info==r->gives[0]&&n.more_info.empty()&&
                n.have==(materials?std::vector<std::string>{"jup_b200_tech_materials_started"}:std::vector<std::string>{})&&
                n.lacks==(materials?std::vector<std::string>{}:std::vector<std::string>{"jup_b200_tech_materials_started"});
        };
        return terminal(*reply,true)&&terminal(*other,false);
    }

    if(!root||!reply||g.nodes.size()!=(r->bundle()?4u:2u)||!g.caption.empty()||g.priority||!g.topic_action.empty()||
       g.conditions!=std::vector<std::string>{r->condition}||g.have!=list(r->have)||g.lacks!=list(r->lacks)||
       !plain(*root)||root->next!=std::vector<std::string>{"1"}||root->action!=r->action||root->more_actions!=list(r->extra_actions)||
       !plain(*reply)||!reply->next.empty()||!reply->action.empty()||!reply->more_actions.empty()||gives.empty())return false;
    if(r->split_flags())return !r->bundle()&&gives.size()==2&&root->info==gives[0]&&root->more_info.empty()&&
        reply->info==gives[1]&&reply->more_info.empty();
    if(r->member_receipt())return !r->bundle()&&gives.size()==1&&root->info==gives.front()&&
        root->more_info.empty()&&!info_effect(*reply);
    if(info_effect(*root)||reply->info!=gives.front()||
       reply->more_info!=std::vector<std::string>(gives.begin()+1,gives.end()))return false;
    if(r->bundle()){
        const auto* one=g.get("1");const auto* two=g.get("2");
        if(!one||!two||!plain(*one)||!plain(*two)||info_effect(*one)||info_effect(*two)||!one->action.empty()||!two->action.empty()||
           !one->more_actions.empty()||!two->more_actions.empty()||one->next!=std::vector<std::string>{"2"}||two->next!=std::vector<std::string>{"3"})return false;
    }
    return true;
}
// Exact original actor0 inventory-dependent reads. The selected effects
// remain original XML gives, with a separately verified literal credit
// for the physicist's real document report.
inline bool campaign_custody_shape(const Graph& g){
    namespace c=stock_campaign_custody;
    if(!c::topic(g.id))return true;
    if(!g.caption.empty()||g.priority||!g.topic_action.empty())return false;
    const auto line=[&](std::string id,std::vector<std::string> next,std::string give={},std::vector<std::string> more={},std::vector<std::string> pre={}){
        const auto* n=g.get(id);return n&&n->text==g.id+"_"+id&&n->next==next&&n->info==give&&n->more_info==more&&
            n->conditions==pre&&!n->finalizer&&n->action.empty()&&n->disable.empty()&&n->have.empty()&&n->lacks.empty();
    };
    if(g.id==c::lair)return g.nodes.size()==6&&g.have==std::vector<std::string>{"zat_b38_den_of_the_bloodsucker_inform_stalkers_give_task"}&&
        g.lacks==std::vector<std::string>{c::lair_done,"zat_b57_den_of_the_bloodsucker_tell_stalkers_about_destroy_lair_give"}&&g.conditions.empty()&&
        line("0",{"1"})&&line("1",{"13","11","12"})&&line("12",{})&&
        line("11",{},c::lair_done,{c::gas_task},{"dialogs_zaton.actor_has_not_gas"})&&
        line("13",{"131"},{},{},{"dialogs_zaton.actor_has_gas"})&&line("131",{},c::gas_task,{c::lair_done});
    if(const auto* lead=c::lead(g.id)){
        std::vector<std::string> have,lacks;
        if(!lead->required.empty())have.emplace_back(lead->required);
        if(!lead->excluded.empty())lacks.emplace_back(lead->excluded);
        if(!lead->extra_excluded.empty())lacks.emplace_back(lead->extra_excluded);
        lacks.emplace_back(lead->grant);
        if(g.conditions!=std::vector<std::string>{std::string(lead->callback)}||g.have!=have||g.lacks!=lacks)return false;
        if(lead->terminal_close){
            // Actual Cardan exchange of information, NOT the later stock
            // physical Product 62/access-card transaction. Preserve the
            // member's last spoken line and the original dialog close.
            const auto* n=g.get("2");
            return g.nodes.size()==3&&line("0",{"1"})&&line("1",{"2"})&&n&&n->text==g.id+"_2"&&
                n->next.empty()&&n->info==lead->grant&&n->more_info.empty()&&n->conditions.empty()&&
                n->have.empty()&&n->lacks.empty()&&n->disable.empty()&&n->more_actions.empty()&&n->action=="dialogs.break_dialog"&&n->finalizer;
        }
        return g.nodes.size()==2&&line("0",{"1"},lead->member_gives?std::string(lead->grant):std::string{})&&
            line("1",{},lead->member_gives?std::string{}:std::string(lead->grant));
    }
    if(g.nodes.size()!=2||!line("0",{"1"}))return false;
    if(g.id==c::gauss_docs){
        const auto* reply=g.get("1");
        return g.conditions==std::vector<std::string>{"dialogs_jupiter.jup_b47_actor_has_hauss_rifle_docs"}&&
            g.have.empty()&&g.lacks==std::vector<std::string>{c::gauss_read}&&
            reply&&reply->text==g.id+"_1"&&reply->next.empty()&&reply->info==c::gauss_read&&
            reply->action=="dialogs_jupiter.jup_b47_gauss_rifle_revard"&&!reply->finalizer&&
            reply->conditions.empty()&&reply->have.empty()&&reply->lacks.empty()&&reply->more_info.empty()&&reply->disable.empty();
    }
    if(g.id==c::friends)return g.conditions==std::vector<std::string>{"dialogs_zaton.zat_b44_actor_has_not_pda_global"}&&
        g.have==std::vector<std::string>{"zat_b3_tech_have_couple_dose","zat_b3_tech_discount_1","zat_b44_tech_buddies_told"}&&
        g.lacks==std::vector<std::string>{"zat_b44_tech_buddies_started","zat_b44_tech_buddies_barge_told","zat_b44_tech_buddies_joker_told"}&&line("1",{},"zat_b44_tech_buddies_started");
    if(g.id==c::memory)return g.conditions==std::vector<std::string>{"dialogs_jupiter.jup_b10_actor_has_ufo_memory"}&&g.have.empty()&&
        g.lacks==std::vector<std::string>{c::memory}&&line("1",{},c::memory);
    return g.id==c::blackbox&&g.conditions==std::vector<std::string>{"dialogs_jupiter.if_actor_has_jup_b9_blackbox"}&&g.have.empty()&&
        g.lacks==std::vector<std::string>{"jup_b207_about_dealers_pda_kardan"}&&line("1",{},"jup_b207_about_dealers_pda_kardan");
}
// Do not admit the raiders' similarly named forced-teleport conversation.
// Preserve the full authored outcome or the actual two-way volunteer choice.
using Strings=std::vector<std::string>;
inline bool raid_shape(const Graph& g){
    const auto* r=stock_raid::topic(g.id);if(!r)return true;
    if(g.generic_npc_opening||g.priority||!g.caption.empty()||!g.topic_action.empty()||
       g.conditions!=Strings{std::string(r->callback)})return false;
    const auto line=[&](const char* id,Strings next,std::string give={},Strings more={}){
        const auto* n=g.get(id);
        return n&&n->text==g.id+"_"+id&&n->next==next&&n->info==give&&n->more_info==more&&!n->finalizer&&
            n->disable.empty()&&n->action.empty()&&n->more_actions.empty()&&n->conditions.empty()&&n->have.empty()&&n->lacks.empty();
    };
    if(!line("0",{"1"}))return false;
    if(r->absent)return g.nodes.size()==2&&g.have==Strings{"zat_b7_actor_with_bandits"}&&
        g.lacks==Strings{"zat_b7_stalkers_raiders_attack","zat_b7_actor_teleport",stock_raid::met,"zat_b7_stalkers_raiders_reward_given"}&&
        line("1",{},"zat_b7_actor_killed_victims_self",{"zat_b7_stalkers_raiders_reward_given","zat_b7_actor_help_bandits"});
    return g.nodes.size()==7&&g.have==Strings{"zat_b7_raider_plan"}&&
        g.lacks==Strings{"zat_b7_stalkers_victims_know_about_raid","zat_b7_stalkers_raiders_attack","zat_b7_no_stalkers_task"}&&
        line("1",{"11"})&&line("11",{"111"},"zat_b7_stalkers_victims_know_about_raid")&&line("111",{"1111","1112"})&&
        line("1111",{"11111"},"zat_b7_actor_with_stalkers")&&line("11111",{})&&line("1112",{});
}
// Both original NPC-first main quest starts contain authored spoken
// rows and one real stock dialogue effect per step. Their silent isolated
// dormant XML row (if any) has already been excluded by stock Load.
inline bool pripyat_start_shape(const Graph& g){
    namespace p=stock_pripyat_start;
    if(!p::topic(g.id)&&g.id!=p::evacuation_ready)return true;
    if(!g.caption.empty()||g.priority||!g.conditions.empty()||!g.topic_action.empty())return false;
    if(g.id==p::evacuation_ready){
        if(g.have!=std::vector<std::string>{p::ready}||g.lacks!=std::vector<std::string>{p::cover}||g.nodes.size()!=3)return false;
    }else if(!g.have.empty())return false;
    const auto node=[&](std::string id,std::vector<std::string> next,std::string give={},std::vector<std::string> have={},
        std::vector<std::string> lacks={},std::string action={},std::vector<std::string> more={}){
        const auto* n=g.get(id);return n&&n->text==g.id+"_"+id&&n->next==next&&n->info==give&&n->have==have&&
            n->lacks==lacks&&n->action==action&&n->more_info==more&&!n->finalizer&&n->conditions.empty()&&n->disable.empty();
    };
    if(g.id==p::evacuation_ready){
        const auto* close=g.get("11");return close&&close->text==g.id+"_11"&&close->info==p::cover&&close->next.empty()&&close->finalizer&&
            close->action=="dialogs.break_dialog"&&close->have.empty()&&close->lacks.empty()&&close->conditions.empty()&&close->disable.empty()&&close->more_info.empty()&&
            node("0",{"1"})&&node("1",{"11"});
    }
    if(g.id==p::evacuation){
        const auto dummy=[&](std::string id,std::vector<std::string> next,std::vector<std::string> have={},std::vector<std::string> lacks={},std::string give={}){
            const auto* n=g.get(id);return n&&n->text.empty()&&n->label.empty()&&n->next==next&&n->have==have&&n->lacks==lacks&&n->info==give&&
                n->conditions.empty()&&n->action.empty()&&n->disable.empty()&&n->more_info.empty()&&!n->finalizer;
        };
        const auto* close=g.get("11111");
        return g.nodes.size()==11&&g.lacks.empty()&&dummy("0",{"1","2"})&&dummy("1",{"11","12"},{p::instructions})&&
            dummy("2",{"21"},{},{p::instructions})&&node("21",{})&&node("12",{},{},{p::ready})&&
            node("11",{"111","101"},{},{},{p::ready})&&node("111",{"1111"},{},{},{p::supplies})&&node("1111",{"11111"})&&
            dummy("101",{"1011"},{p::supplies})&&dummy("1011",{},{},{},p::ready)&&close&&close->text==g.id+"_11111"&&
            close->next.empty()&&close->info==p::ready&&close->finalizer&&close->action=="dialogs.break_dialog"&&
            close->conditions.empty()&&close->have.empty()&&close->lacks.empty()&&close->disable.empty()&&close->more_info.empty();
    }
    if(g.id==p::mission)return g.nodes.size()==7&&g.lacks==std::vector<std::string>{p::mission_done}&&
        node("0",{"1"})&&node("1",{"11"})&&node("11",{"111"})&&node("111",{"1111"})&&node("1111",{"11111"})&&
        node("11111",{"111111"})&&node("111111",{},"pri_a17_give_task_get_gauss_rifle",{},{},{},{p::mission_done});
    const char* has="pri_a17_actor_has_gauss_rifle";const char* dead="pri_a17_recon_squad_dead";const char* injured="pri_a17_reacon_squad_casualties";
    return g.nodes.size()==14&&g.lacks.empty()&&node("0",{"1","2","3","4","5"})&&
        node("1",{"11"},p::told,{has},{p::told,dead,injured})&&node("2",{"21"},p::told,{has,injured},{dead,p::told})&&
        node("3",{"31"},p::told,{has,dead},{p::told})&&node("11",{"4","5"})&&node("21",{"4","5"})&&node("31",{"4","5"})&&
        node("4",{"41"},{},{has,p::told})&&node("41",{"411"})&&node("411",{"4111"},p::got_gauss)&&node("4111",{})&&
        node("5",{"51"},{},{},{has})&&node("51",{"511"})&&node("511",{},{},{},{},"dialogs.break_dialog");
}
// Two original installed graphs, not replacement dialogue. The one-line
// NPC greeting is never a clickable option. All conditions on the question
// are canonical, non-mutating story flags; no script action is evaluated.
inline bool colonel_plain_line(const Graph& g,const Node& n){
    return n.text==g.id+"_"+n.id&&!n.finalizer&&n.have.empty()&&n.lacks.empty()&&n.conditions.empty()&&
        n.info.empty()&&n.more_info.empty()&&n.disable.empty()&&n.action.empty();
}
inline bool colonel_plain_greeting(const Graph& g){
    const auto* n=g.get("0");
    return g.id==script_dialogue::greeting&&g.nodes.size()==1&&n&&n->next.empty()&&colonel_plain_line(g,*n)&&
        g.have.empty()&&g.lacks.empty()&&g.conditions.empty()&&g.topic_action.empty();
}
inline bool colonel_read_only_topic(const Graph& g){
    if(g.id!=script_dialogue::sentry||g.nodes.size()!=3||!g.conditions.empty()||!g.topic_action.empty()||
       g.have!=std::vector<std::string>{"pri_a21_colonel_give_sentry_task"}||
       g.lacks!=std::vector<std::string>{"pri_a21_sentry_task_done"})return false;
    const auto* a=g.get("0"),*b=g.get("1"),*c=g.get("11");
    return a&&b&&c&&a->next==std::vector<std::string>{"1"}&&b->next==std::vector<std::string>{"11"}&&
        c->next.empty()&&colonel_plain_line(g,*a)&&colonel_plain_line(g,*b)&&colonel_plain_line(g,*c);
}
// A known installed NPC-first dummy graph may contain one refused original
// effect. We prove all branches, select a single eligible terminal from the
// canonical host flags and verified level predicate, and never invoke them.

inline bool registry_start_node(const Graph& g,const char* id,bool spoken,const Strings& next,
    const Strings& have={},const Strings& lacks={},const Strings& conditions={},const char* give=""){
    const auto* n=g.get(id);
    return n&&n->text==(spoken?g.id+"_"+id:std::string{})&&!n->finalizer&&n->next==next&&n->have==have&&
        n->lacks==lacks&&n->conditions==conditions&&n->info==give&&n->more_info.empty()&&n->action.empty()&&n->disable.empty();
}
inline bool registry_start_graph(const Graph& g){
    namespace r=script_dialogue;
    if(colonel_plain_greeting(g))return true;
    if(!g.have.empty()||!g.lacks.empty()||!g.conditions.empty()||!g.topic_action.empty())return false;
    const auto n=[&](const char* id,bool spoken,const Strings& next,const Strings& have={},const Strings& lacks={},const Strings& cond={},const char* give=""){
        return registry_start_node(g,id,spoken,next,have,lacks,cond,give);
    };
    if(g.id==r::vano_start){
        return g.nodes.size()==7&&n("0",false,{"1"})&&n("1",false,{"11","12","13","14","15"})&&
          n("11",true,{},{},{"jup_a10_vano_give_task","jup_a10_vano_took_actor_smb_else"},{"dialogs.level_jupiter"},"jup_a10_vano_took_actor_smb_else")&&
          n("12",true,{},{"jup_a10_vano_give_task"},{"jup_a10_vano_give_task_end"},{"dialogs.level_jupiter"})&&
          n("13",true,{},{"jup_a10_vano_give_task_end"},{},{"dialogs.level_jupiter"})&&
          n("14",true,{},{"jup_a10_vano_took_actor_smb_else"},{"jup_a10_vano_give_task"},{"dialogs.level_jupiter"})&&
          n("15",true,{},{},{},{"dialogs.not_level_jupiter"});
    }
    if(g.id==r::beard_start){
        return g.nodes.size()==13&&n("0",false,{"1","2","3","4","5"})&&
          n("1",false,{"11"},{},{"zat_a2_stalker_barmen_setup"})&&
          n("2",false,{"21"},{"zat_a2_stalker_barmen_setup"},{"zat_b30_barmen_under_sultan","zat_b29_task_start","zat_b7_actor_barmen_dialog"})&&
          n("3",false,{"31","32","33"},{"zat_a2_stalker_barmen_setup","zat_b29_task_start"},{"zat_b30_barmen_under_sultan","zat_b7_actor_barmen_dialog"})&&
          n("4",false,{"41"},{"zat_b7_actor_barmen_dialog","zat_a2_stalker_barmen_setup","zat_b7_actor_help_stalkers"},{"zat_b30_barmen_under_sultan","zat_b5_actor_with_stalkers"})&&
          n("5",false,{"51"},{"zat_b30_barmen_under_sultan","zat_a2_stalker_barmen_setup"})&&
          n("11",true,{},{},{},{},"zat_a2_stalker_barmen_setup")&&n("21",true,{})&&
          n("31",true,{},{},{"zat_b29_linker_take_af_from_rival","zat_b29_adv_task_given"})&&
          n("32",true,{},{"zat_b29_adv_task_given"},{"zat_b29_linker_take_af_from_rival"})&&
          n("33",true,{},{"zat_b29_adv_task_given","zat_b29_linker_take_af_from_rival"})&&
          n("41",true,{})&&n("51",true,{});
    }
    return false;
}
inline bool registry_start_id(std::string_view id){
    for(const auto& row:script_dialogue::rules)if(id==row.start)return true;
    return false;
}
inline std::optional<std::map<std::string,bool>> registry_start_roles(const Graph& g){
    if(!registry_start_graph(g))return {};
    std::map<std::string,bool> out;
    // The audited graphs are exactly NPC 0, optional silent member
    // branch(es), then the original NPC speech, not a clickable actor menu.
    for(const auto& n:g.nodes)out.emplace(n.id,n.id.size()==1&&n.id!="0");
    return out;
}
inline bool registry_read_only_topic(script_dialogue::Person p,const Graph& g){
    namespace r=script_dialogue;
    if(p==r::Person::kovalsky)return colonel_read_only_topic(g);
    if(!g.conditions.empty()||!g.topic_action.empty())return false;
    if(p==r::Person::vano){
        const auto* a=g.get("0"),*b=g.get("1");
        return g.id==r::vano_topic&&g.nodes.size()==2&&g.have==Strings{"jup_a10_vano_give_task"}&&
          g.lacks==Strings{"jup_a10_vano_give_task_end","jup_a10_bandit_out","jup_a10_bandit_take_money","jup_a10_bandit_take_all_money","jup_a10_bandit_required_appears"}&&
          a&&b&&a->next==Strings{"1"}&&b->next.empty()&&colonel_plain_line(g,*a)&&colonel_plain_line(g,*b);
    }
    if(p==r::Person::beard){
        if(g.id!=r::beard_topic||g.nodes.size()!=14||!g.have.empty()||g.lacks!=Strings{"zat_b30_barmen_under_sultan"}||!pure_hub_roles(g))return false;
        const auto n=[&](const char* id,bool spoken,const Strings& next){return registry_start_node(g,id,spoken,next);};
        if(!n("0",true,{"1"})||!n("1",true,{"11"})||!n("11",false,{"111"})||
           !n("111",false,{"1111","1112","1113","1114","1115"}))return false;
        for(unsigned i=1;i<=5;++i){
            const auto question="111"+std::to_string(i),answer=question+"1";
            if(!n(question.c_str(),true,{answer})||!n(answer.c_str(),true,i==5?Strings{}:Strings{"11"}))return false;
        }
        return true;
    }
    return false;
}
inline bool registry_effect_topic(script_dialogue::Person p,const Graph& g){
    const auto* rule=script_dialogue::commit_rule(p,g.id);
    if(!rule||g.nodes.size()!=2||!g.conditions.empty()||!g.topic_action.empty())return false;
    Strings have{rule->required},lacks;
    if(rule->before_lack)lacks.emplace_back(rule->before_lack);
    if(rule->before_lack2)lacks.emplace_back(rule->before_lack2);
    lacks.emplace_back(rule->flag);
    if(rule->other_have)have.emplace_back(rule->other_have);
    if(rule->other_lack)lacks.emplace_back(rule->other_lack);
    if(g.have!=have||g.lacks!=lacks)return false;
    const bool member_gives=std::string_view(rule->phrase)=="0";
    // Give only on the authored line: the actor's evacuation question or
    // the unique terminal NPC answer for a debt report/investigation lead.
    return registry_start_node(g,"0",true,{"1"},{},{},{},member_gives?rule->flag:"")&&
        registry_start_node(g,"1",true,{},{},{},{},member_gives?"":rule->flag);
}
inline bool registry_topic(script_dialogue::Person p,const Graph& g){
    return registry_read_only_topic(p,g)||registry_effect_topic(p,g);
}
// A static NPC-first greeting can be reviewed without invoking its Lua
// or inventing a response. Every spoken node must be a terminal NPC line;
// silent nodes only direct the actual stock predicate-selected path.
inline bool duty_opening_shape(const Graph& g){
    namespace faction=stock_faction_dialogue;
    if(g.id!=faction::duty_start)return true;
    if(g.nodes.size()!=5||g.priority||!g.caption.empty()||!g.have.empty()||!g.lacks.empty()||!g.conditions.empty()||!g.topic_action.empty())return false;
    const auto plain=[&](const Node& n){return !n.finalizer&&!info_effect(n)&&n.action.empty()&&n.more_actions.empty()&&n.have.empty()&&n.lacks.empty();};
    const auto* root=g.get("0");const auto* member=g.get("1");
    if(!root||!member||!plain(*root)||!plain(*member)||!root->text.empty()||!member->text.empty()||
       !root->conditions.empty()||!member->conditions.empty()||root->next!=Strings{"1"}||member->next!=Strings{"11","12","13"})return false;
    for(const char* key:{"11","12","13"}){
        const auto* n=g.get(key);
        if(!n||!plain(*n)||!n->next.empty()||n->text!=g.id+"_"+key||n->conditions.size()!=1)return false;
        const auto* r=faction::find(n->conditions.front());if(!r||!faction::allows_start(*r,g.id,n->id))return false;
    }
    return true;
}
// Authenticated original first-contact / campaign-lead greetings. Only
// these mounted retail graphs may include a PURE terminal give on an NPC
// automatic path. Their complete installed XML pin and loaded CPhrase graph
// are checked natively; these are identity metadata, not copied Lua/XML.
struct IntroRule{std::string_view topic,profile,level,faction,phrase,flag;std::size_t nodes,source;script_dialogue::Person person;};
inline constexpr IntroRule intro_rules[]={
    {"jup_b217_stalker_tech_start","jup_b217_stalker_tech","jupiter","stalker","11","jup_b200_tech_materials_mentioned",7,2,script_dialogue::Person::registered},
    {"jup_b220_trapper_start","jup_b220_trapper","jupiter","stalker","11","jup_b200_trapoer_first_meet",8,2,script_dialogue::Person::registered},
    {"jup_b220_trapper_start","jup_b220_trapper","jupiter","stalker","13","jup_b212_jupiter_chimera_hunt_told",8,2,script_dialogue::Person::registered},
    {"pri_a25_army_medic_start_dialog","pri_a25_army_medic","pripyat","army","11","pri_a25_army_medic_acquaintance_done",6,3,script_dialogue::Person::registered},
    {"zat_b51_stalker_nimble_start","zat_a2_stalker_nimble","zaton","stalker","11","zat_b51_nimble_intro",7,1,script_dialogue::Person::registered},
    {"zat_a2_stalker_barmen_start_dialog","zat_a2_stalker_barmen","zaton","stalker","11","zat_a2_stalker_barmen_setup",13,1,script_dialogue::Person::beard},
    {"zat_b3_stalker_tech_start","zat_a2_stalker_mechanic","zaton","stalker","15","zat_b3_tech_first_meet",23,1,script_dialogue::Person::registered},
    {"zat_b3_stalker_tech_start","zat_a2_stalker_mechanic","zaton","stalker","16","zat_a23_stalker_tech_told_about_battery",23,1,script_dialogue::Person::registered},
};
inline const IntroRule* intro_rule(std::string_view topic,std::string_view phrase={})noexcept{
    for(const auto& row:intro_rules)if(row.topic==topic&&(phrase.empty()||row.phrase==phrase))return &row;
    return nullptr;
}
inline bool intro_give(const Graph& g,const Node& n){
    const auto* rule=intro_rule(g.id,n.id);
    return rule&&rule->flag==n.info&&n.next.empty()&&!n.text.empty()&&n.more_info.empty()&&n.disable.empty()&&
        n.action.empty()&&n.more_actions.empty()&&!n.finalizer;
}
inline bool intro_shape(const Graph& g){
    const auto* rule=intro_rule(g.id);if(!rule||!g.generic_npc_opening||rule->nodes!=g.nodes.size()||g.priority||!g.caption.empty()||
       !g.have.empty()||!g.lacks.empty()||!g.conditions.empty()||!g.topic_action.empty())return false;
    for(const auto& row:intro_rules)if(row.topic==g.id){const auto* n=g.get(std::string(row.phrase));if(!n||!intro_give(g,*n))return false;}
    for(const auto& n:g.nodes)if(!n.conditions.empty()||!n.action.empty()||!n.more_actions.empty()||n.finalizer||
       (info_effect(n)&&!intro_give(g,n))||(!n.text.empty()&&n.text!=g.id+"_"+n.id))return false;
    return true;
}
// Never choose a different branch from the stock engine. If a silent
// decision has multiple valid paths or a terminal is ambiguous, refuse
// this mutation; passive stock RNG remains in the existing opening lane.
inline const Node* intro_terminal(const Graph& g,const std::set<std::string>& eligible){
    if(!intro_shape(g))return nullptr;
    const auto* node=g.get("0");
    for(std::size_t hops=0;hops<g.nodes.size()&&node&&eligible.count(node->id);++hops){
        if(!node->text.empty())return intro_give(g,*node)?node:nullptr;
        const Node* next=nullptr;
        for(const auto& id:node->next)if(eligible.count(id)){if(next)return nullptr;next=g.get(id);if(!next)return nullptr;}
        node=next;
    }
    return nullptr;
}
inline std::set<std::string> intro_eligible(const Graph& g,const std::set<std::string>& known){
    std::set<std::string> result;if(!intro_shape(g))return result;
    for(const auto& n:g.nodes)if(std::all_of(n.have.begin(),n.have.end(),[&](const auto& id){return known.count(id)!=0;})&&
       std::none_of(n.lacks.begin(),n.lacks.end(),[&](const auto& id){return known.count(id)!=0;}))result.insert(n.id);
    return result;
}
inline std::optional<std::map<std::string,bool>> source_opening_roles(const Graph& g){
    if(!g.generic_npc_opening||g.priority<0||!g.topic_action.empty()||!duty_opening_shape(g)||
       !std::all_of(g.conditions.begin(),g.conditions.end(),world_condition_name)||(intro_rule(g.id)&&!intro_shape(g)))return {};
    const auto* entry=g.get("0");if(!entry)return {};
    std::map<std::string,bool> parity;std::set<std::string> active;
    const auto visit=[&](auto&& self,const Node& n,bool member)->bool{
        if(active.count(n.id))return false;
        const auto known=parity.find(n.id);if(known!=parity.end())return known->second==member;
        // The exact guide starter has a previously earned dummy flag (the
        // stock repeat OnReceiveInfo is a no-op) and dormant original
        // first-contact/reward branches. Native opening selection below
        // still rejects any selected new effect. Only the pinned starter
        // of this actual guide may carry those unselected original nodes.
        const bool repeat_guide=g.id=="jup_b43_stalker_assistant_pripyat_start"&&n.id=="1"&&n.info==stock_route_autosave::remote_known&&n.more_info.empty()&&n.disable.empty();
        const bool dormant_gift=g.id=="jup_b43_stalker_assistant_bunker_start"&&n.id=="11"&&n.info=="jup_b43_stalker_assistant_met"&&n.more_info.empty()&&n.disable.empty();
        const bool dormant_reward=g.id=="jup_b43_stalker_assistant_pripyat_start"&&n.id=="14"&&n.action=="dialogs_pripyat.transfer_artifact_af_baloon";
        const bool pilot=g.id==stock_route_autosave::pilot_start;
        const bool first_pilot=pilot&&(n.id=="11"||n.id=="61")&&n.info==stock_route_autosave::pilot_met&&n.more_info.empty()&&n.disable.empty();
        if((info_effect(n)&&!repeat_guide&&!dormant_gift&&!first_pilot&&!intro_give(g,n))||(!n.action.empty()&&!dormant_reward)||n.finalizer||
           !std::all_of(n.conditions.begin(),n.conditions.end(),[&](const std::string& cb){const auto* faction=stock_faction_dialogue::find(cb);
               return world_condition_name(cb)||(pilot&&surge_condition_name(cb))||
                   (!member&&faction&&stock_faction_dialogue::allows_start(*faction,g.id,n.id));})||
           (n.text.empty()?n.next.empty():(member||!n.next.empty())))return false;
        parity.emplace(n.id,member);active.insert(n.id);
        for(const auto& edge:n.next){const auto* child=g.get(edge);if(!child||!self(self,*child,!member))return false;}
        active.erase(n.id);return true;
    };
    return visit(visit,*entry,false)&&parity.size()==g.nodes.size()?std::optional<std::map<std::string,bool>>(std::move(parity)):std::nullopt;
}
// A stock automatic greeting with several eligible replies can be shown
// only if ALL are pure terminal NPC lines. Ambiguous silent continuations
// or a competing mutation remain unsupported. The native caller preserves
// the actual sorted PhraseVector order and owns the real RNG draw.
inline std::optional<Strings> opening_successors(const Graph& g,const Node& parent,const std::set<std::string>& eligible){
    Strings ids;
    for(const auto& id:parent.next)if(eligible.count(id)){
        if(!g.get(id)||ids.size()>=8)return {};
        ids.push_back(id);
    }
    if(ids.empty())return {};
    if(ids.size()>1)for(const auto& id:ids){
        const auto* child=g.get(id);
        if(child->text.empty()||!child->next.empty()||info_effect(*child)||!child->action.empty()||!child->more_actions.empty()||child->finalizer)return {};
    }
    return ids;
}
struct StaticOpening{
    std::vector<std::pair<std::string,std::string>> lines;unsigned dummy_draws{};
    bool operator==(const StaticOpening& r)const{return lines==r.lines&&dummy_draws==r.dummy_draws;}
    bool operator!=(const StaticOpening& r)const{return !(*this==r);}
};
// Admit the complete actual stock source topology for independent native
// inspection only. It is not a generic dialogue or arbitrary script lane.
inline std::optional<std::map<std::string,bool>> inquiry_roles(const Graph& g){
    namespace qi=stock_quest_inquiry;
    const auto* topic=qi::find(g.id);if(!topic||g.nodes.size()!=topic->nodes||g.generic_npc_opening||g.priority||!g.caption.empty()||
        !g.topic_action.empty()||!g.have.empty()||!g.lacks.empty()||g.conditions!=std::vector<std::string>{std::string(topic->predicate)})return {};
    std::map<std::string,bool> rows;std::set<std::string> ids;
    for(const auto& n:g.nodes){
        if(!tq::id(n.id)||!ids.insert(n.id).second||n.text!=g.id+"_"+n.id||!valid_dialogue_label(n.label)||
           !flags(n.have,n.lacks)||!condition_names(n.conditions)||n.finalizer||!n.disable.empty()||n.more_info.size()>=tq::story_give_limit||
           (!n.info.empty()&&!tq::id(n.info))||(!n.more_info.empty()&&n.info.empty()))return {};
        std::set<std::string> gives{n.info};for(const auto& x:n.more_info)if(!tq::id(x)||!gives.insert(x).second)return {};
    }
    const auto clean=[](const Node& n){return n.have.empty()&&n.lacks.empty()&&n.conditions.empty()&&!info_effect(n)&&n.action.empty();};
    const auto* root=g.get("0");const auto* hub=g.get("1");const auto* exit=g.get("98");
    if(!root||!hub||!exit||!clean(*root)||!clean(*hub)||!clean(*exit)||root->next!=std::vector<std::string>{"1"}||
       hub->next!=qi::original_choices()||!exit->next.empty())return {};
    rows.emplace("0",true);rows.emplace("1",false);rows.emplace("98",true);
    for(const auto& id:hub->next){
        if(id=="98")continue;
        const auto* q=g.get(id);if(!q||!rows.emplace(id,true).second||std::string_view(q->action)!=qi::disable||info_effect(*q)||
           std::count(q->conditions.begin(),q->conditions.end(),std::string(qi::disabled))!=1||q->next.empty()||q->next.size()>9)return {};
        for(const auto& child:q->next){
            const auto* r=g.get(child);if(!r||!rows.emplace(child,false).second||!r->next.empty()||!r->action.empty())return {};
        }
    }
    return rows.size()==g.nodes.size()?std::optional<std::map<std::string,bool>>(std::move(rows)):std::nullopt;
}
inline std::optional<std::map<std::string,bool>> roles(const Graph& g){
    for(const auto& n:g.nodes)if(!n.more_actions.empty()&&(!stock_shared_turnin::find(g.id)||n.id!="0"||!shared_turnin_shape(g)))return {};
    if(stock_quest_inquiry::find(g.id))return inquiry_roles(g);
    if(!tq::id(g.id)||g.caption.size()>journal_description_max||g.nodes.empty()||g.nodes.size()>stock_kovalsky::node_limit(g.id)||!kovalsky_shape(g)||!campaign_custody_shape(g)||!pripyat_start_shape(g)||!raid_shape(g)||!flags(g.have,g.lacks)||
       !condition_names(g.conditions)||!recruitment_topic_shape(g)||!sokolov_evacuation_shape(g))return {};
    std::set<std::string> ids;
    for(const auto& n:g.nodes){
        if(!tq::id(n.id)||!ids.insert(n.id).second||n.text.size()>journal_description_max||
           (n.text.empty()?!n.label.empty():!valid_dialogue_label(n.label))||!flags(n.have,n.lacks)||!condition_names(n.conditions)||
           (!n.action.empty()&&!tq::id(n.action))||(!n.info.empty()&&!tq::id(n.info))||
           (!n.disable.empty()&&(!tq::id(n.disable)||n.disable==n.info||
             (!n.action.empty()&&(n.action!="dialogs.break_dialog"||!n.next.empty()))))||
           n.next.size()>8||(n.finalizer&&!n.next.empty()))return {};
        if(n.more_info.size()>=tq::story_give_limit||(!n.more_info.empty()&&(n.info.empty()||(!n.action.empty()&&!n.next.empty()))))return {};
        std::set<std::string> gifts{n.info};for(const auto& flag:n.more_info)if(!tq::id(flag)||!gifts.insert(flag).second)return {};
        if(!n.disable.empty()&&gifts.count(n.disable))return {};
        std::set<std::string> edges;for(const auto& k:n.next)if(!tq::id(k)||!edges.insert(k).second)return {};
    }
    if(g.id==stock_zulus_counter::topic&&(!g.get("0")||!count_closing_replies(g,*g.get("0"))))return {};
    if(flag_closing_rule(g.id)&&(!g.get("0")||!flag_closing_replies(g,*g.get("0"))))return {};
    // These exact NPC-first greetings begin with a silent root; the generic
    // actor-choice hub deliberately refuses that form. Both the installed
    // XML parser and loaded native CPhrase verification must reach this
    // specialized branch before the ordinary silent-node route.
    if(g.generic_npc_opening)return source_opening_roles(g);
    if(registry_start_id(g.id))return registry_start_roles(g); // NPC-only, read/verify outside the topic catalogue
    if(has_silent_nodes(g)&&g.id!=stock_pripyat_start::evacuation)return pure_hub_roles(g);
    const auto* root=g.get("0");if(!root||!root->conditions.empty()||(root->next.empty()&&(g.nodes.size()!=1||(!info_effect(*root)&&root->action.empty()))))return {};
    std::map<std::string,bool> parity;std::set<std::string> stack;
    std::function<bool(const Node&,bool)> visit=[&](const Node& n,bool guest){
        if(stack.count(n.id))return g.id==stock_kovalsky::topic&&parity.at(n.id)==guest;
        auto found=parity.find(n.id);if(found!=parity.end())return found->second==guest;
        if(!guest&&!std::all_of(n.conditions.begin(),n.conditions.end(),[&](const std::string& callback){
            if(const auto* rule=stock_faction_dialogue::find(callback))return stock_faction_dialogue::allows(*rule,g.id,n.id,true);
            if(const auto* rule=stock_zulus_counter::find(callback))return stock_zulus_counter::allowed(*rule,g.id,n.id);
            return speaker_independent_condition_name(callback);
        }))return false; // other NPC-side predicates cannot use member custody
        if(!guest&&!n.more_info.empty()&&!n.action.empty()&&((n.action!="dialogs.break_dialog"&&!stock_dialogue_money::find(n.action))||!n.next.empty()))return false; // only the proven stock two-speaker close may also follow NPC gives
        parity.emplace(n.id,guest);stack.insert(n.id);
        for(const auto& id:n.next){const auto* child=g.get(id);if(!child||!visit(*child,!guest))return false;}
        stack.erase(n.id);return true;
    };
    if(!visit(*root,!stock_pripyat_start::topic(g.id))||parity.size()!=g.nodes.size())return {};
    // A final member answer may also contain the sole original info effect
    // followed by an unconditional pure NPC closing line, or equivalent
    // alternatives. No predicate may depend on the uncommitted info change.
    for(const auto& n:g.nodes)if(n.action.empty()&&info_effect(n)&&!n.next.empty()){
        if(parity.at(n.id)?(!pure_closing_replies(g,n)&&!pure_staged_replies(g,n)&&!reactive_member_reply(g,n)&&!verified_closing_replies(g,n)):!pure_staged_npc(g,n))return {};
    }
    return parity;
}
// Allow only predicates for which graph_predicate() has already captured
// an original host-owner read. Item/recruitment exceptions are bound to
// their exact closed stock topic, phrase and topology, never a generic
// callback or a peer-supplied story decision.
inline bool registry_condition_name(const Graph& g,std::string_view phrase,std::string_view callback){
    if(const auto* raid=stock_raid::find(callback))return phrase.empty()&&raid->topic==g.id&&raid_shape(g);
    if(shared_world_condition_name(callback)||actor_wallet_condition_name(callback))return true;
    // The existing native providers prove original canonical contact-side
    // values. Restrict the count to the exact authored group-report
    // closing graph; its autosave/cutscene travel action is not this lane.
    if(const auto* rule=stock_zulus_counter::find(callback)){
        const auto* entry=g.get("0");
        return entry&&g.id==stock_zulus_counter::topic&&count_closing_replies(g,*entry)&&
            stock_zulus_counter::allowed(*rule,g.id,phrase);
    }
    if(const auto* rule=stock_faction_dialogue::find(callback))
        return stock_faction_dialogue::allows(*rule,g.id,phrase,true);
    if(const auto* handin=stock_shared_turnin::find(g.id))return phrase.empty()&&callback==handin->condition&&shared_turnin_shape(g);
    if(stock_campaign_custody::find(callback,g.id,phrase))
        return campaign_custody_shape(g);
    if(stock_party_recruitment::allowed(callback,g.id,phrase))return recruitment_topic_shape(g);
    return callback=="dialogs_jupiter.pri_a15_sokolov_actor_has_not_note"&&
        g.id=="pri_a15_sokolov_evacuation_point"&&phrase.empty()&&sokolov_evacuation_shape(g);
}
// Generic registry lane: use the loaded, vanilla, actor-first source graph
// itself. No topic name is a whitelist. A complete terminal original
// XML give-list and its possible original removal are shape-checked.
inline bool simulation_skadovsk_topic(const Graph& g){
    const char* callback=g.id=="about_skadovsk_dialog_stalkers"?"dialogs.npc_stalker":
        (g.id=="about_skadovsk_dialog_bandit"?"dialogs.npc_bandit":nullptr);
    if(!callback||g.generic_npc_opening||g.priority||!g.caption.empty()||!g.topic_action.empty()||
       !g.have.empty()||g.lacks!=Strings{"about_skadovsk_dialog_done"}||g.conditions!=Strings{callback}||g.nodes.size()!=2)return false;
    const auto* root=g.get("0");const auto* reply=g.get("1");
    return root&&reply&&root->text==g.id+"_0"&&reply->text==g.id+"_1"&&root->next==Strings{"1"}&&reply->next.empty()&&
        root->have.empty()&&root->lacks.empty()&&root->conditions.empty()&&!root->finalizer&&root->action.empty()&&!info_effect(*root)&&
        reply->have.empty()&&reply->lacks.empty()&&reply->conditions.empty()&&!reply->finalizer&&reply->action.empty()&&
        reply->info=="about_skadovsk_dialog_done"&&reply->disable.empty()&&reply->more_info.empty()&&bool(roles(g));
}
// A registered NPC can use the existing exact native continuation
// transaction. Restrict its intermediate effects to original forward
// pure give-lists, Vano's sole exact reactive outfit-memory reply, or
// one original positive credit before the authored member close. Other
// reactive branches, removals and arbitrary post-write scripts stay fenced.
inline const Node* registry_reactive_member(const Graph& g,const Node& n){
    // The sole reviewed stock member-write/cold-warm shape is Vano's
    // outfit discussion; the real new info decides the original NPC reply.
    return g.id=="jup_a10_stalker_vano_outfit_money_yes"&&n.id=="0"?reactive_member_reply(g,n):nullptr;
}
inline bool registry_stageable_node(const Graph& g,const Node& n,bool member){
    return (member?pure_staged_replies(g,n):pure_staged_npc(g,n))||
        (!member&&money_staged_npc_close(g,n))||
        (member&&(registry_reactive_member(g,n)||verified_closing_replies(g,n)));
}
// A real literal wallet action must come attached to a complete XML
// give-list, at the selected original speech or NPC reply. Debit is only
// the exact named Vano outfit line, and only the existing exact staged
// NPC credit/close shape can continue after a nonterminal reward.
inline bool registry_cash_node(const Graph& g,const Node& n,bool member){
    const auto* money=stock_dialogue_money::find(n.action);
    if(!money||n.info.empty()||!n.disable.empty())return false;
    if(money->payment)return member&&g.id=="jup_a10_stalker_vano_outfit_money_yes"&&n.id=="11"&&
        n.action=="dialogs_jupiter.jup_a10_actor_give_outfit_money"&&n.info=="jup_a10_stalker_vano_get_money"&&
        n.have.empty()&&n.lacks.empty()&&n.more_info.empty()&&n.next==Strings{"111"}&&
        n.conditions==Strings{"dialogs_jupiter.jup_a10_actor_has_outfit_money"}&&pure_closing_replies(g,n);
    return n.next.empty()||(member?n.more_info.empty()&&pure_closing_replies(g,n):money_staged_npc_close(g,n));
}
// The one original recruitment TOPIC action is inert in CPhraseDialog;
// its exact shape/native guard are reviewed. Original terminal close and
// original literal credit / exact named payment have independent helper, owner,
// original speaker order and exact native receipt requirements.
inline bool registry_source_topic(const Graph& g){
    // Unlike ordinary original terminal closes, actor_break_dialog
    // ALWAYS has dynamic script_text. A generic XML/frame must never
    // bypass its real stock rnd/translation proof.
    if(g.id=="actor_break_dialog"||g.id=="dm_universal_dialog")return false;
    if(stock_quest_inquiry::find(g.id))return false; // only the native inquiry/cache witness can admit these original graphs
    if(simulation_skadovsk_topic(g))return true; // exact NPC-community callback only in these two stock graphs
    const auto allowed=[&](std::string_view phrase,const Strings& callbacks){
        return std::all_of(callbacks.begin(),callbacks.end(),[&](const auto& callback){return registry_condition_name(g,phrase,callback);});
    };
    // The three EXACT native Kovalsky introductions are NPC-first, not
    // actor menu topics. Evacuation also contains authored dummy lines.
    // The ordinary source policy still refuses every other silent/first-NPC
    // effect; roles() checks the full original special graph before entry.
    if(g.generic_npc_opening&&intro_rule(g.id))return intro_shape(g)&&bool(roles(g));
    const bool pripyat_first=stock_pripyat_start::topic(g.id);
    if(g.generic_npc_opening||registry_start_id(g.id)||
       (!g.topic_action.empty()&&(!stock_party_recruitment::topic(g.id)||!recruitment_topic_shape(g)))||
       !allowed("",g.conditions)||(!pripyat_first&&has_silent_nodes(g)))return false;
    const auto parity=roles(g);if(!parity)return false;
    std::set<std::string> active,done;
    const auto visit=[&](auto&& self,const Node& n)->bool{
        if(active.count(n.id))return false;
        if(done.count(n.id))return true;
        active.insert(n.id);
        const bool original_close=n.next.empty()&&n.action=="dialogs.break_dialog";
        const bool original_credit=registry_cash_node(g,n,parity->at(n.id));
        const auto* handin=stock_shared_turnin::find(g.id);
        const bool shared_handoff=handin&&shared_turnin_shape(g)&&
            (handin->blackbox()?handin->accepts_terminal(n.id):n.id=="0");
        if((n.finalizer&&!original_close&&!original_credit)||(!n.action.empty()&&!original_close&&!original_credit&&!shared_handoff)||!allowed(n.id,n.conditions)||
           (info_effect(n)&&!n.next.empty()&&
            !(registry_stageable_node(g,n,parity->at(n.id))||(parity->at(n.id)&&pure_closing_replies(g,n))||
               (shared_handoff&&handin->split_flags()&&n.id=="0"&&parity->at(n.id)))))return false;
        for(const auto& edge:n.next){const auto* child=g.get(edge);if(!child||!self(self,*child))return false;}
        active.erase(n.id);done.insert(n.id);return true;
    };
    const auto* root=g.get("0");
    return root&&(parity->at("0")!=pripyat_first)&&visit(visit,*root)&&done.size()==g.nodes.size();
}
using InfoFlags=std::set<std::string>;
using InfoReads=std::map<std::string,bool>;
// Deliberately separate immutable canonical info from personal supplies. The
// native caller must prove canonical ownership before copying its rows.
inline std::optional<bool> info_predicate(const InfoFlags& known,InfoReads& witness,const std::string& flag,bool expected){
    if(!tq::id(flag))return {};
    const bool present=known.count(flag)!=0;
    const auto r=witness.emplace(flag,present);
    if(!r.second&&r.first->second!=present)return {}; // cannot mix different source snapshots
    return present==expected;
}
inline constexpr std::string_view farewell_key(unsigned seed)noexcept{
    return seed>=66&&seed<=99?"actor_break_dialog_1":
           (seed>=33&&seed<66?"actor_break_dialog_2":(seed<33?"actor_break_dialog_3":""));
}
struct FarewellRead{
    const void* closure{};unsigned seed{};
    bool operator==(const FarewellRead& a)const noexcept{return closure==a.closure&&seed==a.seed;}
};
struct Frame{
    tq::Scope scope;Graph graph;stock_quest::View journal;tq::BagStamp bags;
    // Exact evaluated original canonical-info and personal item/money
    // predicates, NOT a peer's opinion of eligibility. An eligible terminal
    // whose original effect is unsupported is not a successful choice.
    std::set<std::string> eligible;std::map<std::string,tq::Definition> effects;
    ReviewedConditions reviewed; // source order and each exact local callback read, empty key = topic
    std::string npc_label;
    InfoReads info_reads{}; // exact per-flag results, even for an ineligible combined branch
    std::map<std::string,bool> passive_closes{}; // exact original terminal native close, without any story effect
    // Only the original already-committed intermediate choices of this
    // local active visit can keep a no-longer-initially-offered topic open.
    std::set<std::string> resumed_gives{};
    // Empty for the previous exact legacy registry policy. Populated only by
    // the native provider's mounted-source hash check; never a wire field.
    std::string registry_source{};
    std::optional<stock_universal::Read> universal{}; // actual full stock resource and projected terminal questions
    std::optional<FarewellRead> farewell{}; // actual stock dynamic label seed; zero is internal preflight only
    std::optional<stock_quest_inquiry::Read> inquiry{};
    bool stock_remote_route{}; // actual native route, never generic synthetic flag
    bool zulus_after_save{}; // exact newly admitted member's original NPC answer already saved
    bool zulus_full_crew{}; // exact full three NPCs; stock one-shot finalizer, no resumed choices
};
// Exact scoped evidence produced by native graph_predicate(). Owner ID,
// inventory child identity and correlated complementary reads must match
// the same immutable host Frame. A malformed/missing row never means
// "missing quest item" or "not enough money".
struct RegistryContactReads {
    std::map<std::string,std::optional<std::uint16_t>> custody;
    std::optional<unsigned> zulus_count;
    std::map<bool,stock_faction_dialogue::Relation> faction;
    bool matches(const Frame& f,const std::string& phrase,const std::string& callback,const PredicateRead& read){
        if(!registry_condition_name(f.graph,phrase,callback)||read.shape.empty()||read.shape.size()>128)return false;
        if(const auto* rule=stock_actor_wallet_condition::find(callback)){
            if(read.shape!="stock_actor_wallet:"+callback||!f.bags.guest.read_only_custody||
               !f.bags.guest.wallet_settlement||!tq::verified_supply_bag(f.bags.guest))return false;
            const auto checked=stock_actor_wallet_condition::evaluate(*rule,[&](std::uint32_t threshold){
                return tq::verified_money_at_least(f.bags.guest,f.bags.guest.money,threshold);
            });
            return checked&&*checked==read.passed;
        }
        const auto expected_npc=std::to_string(f.scope.npc);
        if(const auto* rule=stock_zulus_counter::find(callback)){
            const auto prefix="stock_zulus_count:"+expected_npc+":";
            if(read.shape.compare(0,prefix.size(),prefix)!=0||read.shape.size()!=prefix.size()+1||
               read.shape.back()<'0'||read.shape.back()>'3')return false;
            const unsigned count=unsigned(read.shape.back()-'0');
            if(zulus_count&&*zulus_count!=count)return false;
            zulus_count=count;
            const auto result=stock_zulus_counter::evaluate(*rule,count);
            return result&&*result==read.passed;
        }
        if(const auto* rule=stock_faction_dialogue::find(callback)){
            const auto prefix="stock_relation:"+callback+":npc="+expected_npc+":canonical=";
            if(read.shape.compare(0,prefix.size(),prefix)!=0||read.shape.size()!=prefix.size()+1||
               read.shape.back()<'0'||read.shape.back()>'2')return false;
            const auto value=static_cast<stock_faction_dialogue::Relation>(read.shape.back()-'0');
            const auto held=faction.emplace(rule->duty,value);
            if(!held.second&&held.first->second!=value)return false;
            return stock_faction_dialogue::evaluate(*rule,value)==read.passed;
        }
        if(const auto* handin=stock_shared_turnin::find(f.graph.id)){
            if(!phrase.empty()||callback!=handin->condition||!shared_turnin_shape(f.graph)||!read.passed)return false;
            const auto prefix="stock_shared_turnin:"+expected_npc+":";if(read.shape.compare(0,prefix.size(),prefix)!=0)return false;
            std::string_view raw(read.shape);raw.remove_prefix(prefix.size());std::set<unsigned> ids;
            for(unsigned index=0;index<handin->item_count();++index){
                const auto sep=raw.find(':');if((index+1<handin->item_count())!=(sep!=std::string_view::npos))return false;
                const auto id=raw.substr(0,sep);if(!stock_registry_world::object_id(id))return false;
                unsigned native=0;for(char c:id)native=native*10+unsigned(c-'0');
                if(!ids.insert(native).second||std::count_if(f.bags.host.items.begin(),f.bags.host.items.end(),[&](const auto& item){return item.id==native&&item.object;})!=1)return false;
                if(sep!=std::string_view::npos)raw.remove_prefix(sep+1);
            }
            return true;
        }
        if(const auto* rule=stock_campaign_custody::find(callback,f.graph.id,phrase)){
            const auto prefix="stock_campaign_custody:"+expected_npc+":";
            if(read.shape.compare(0,prefix.size(),prefix)!=0)return false;
            std::string_view row(read.shape);row.remove_prefix(prefix.size());
            const auto checked=stock_campaign_custody::evaluate(*rule,[&](std::string_view section)->std::optional<bool>{
                const auto end=row.find(':');if(end==std::string_view::npos)return {};
                const auto raw=row.substr(0,end);row.remove_prefix(end+1);
                std::optional<std::uint16_t> native;
                if(raw!="none"){
                    if(!stock_registry_world::object_id(raw))return {};
                    unsigned id=0;for(char c:raw)id=id*10+unsigned(c-'0');
                    if(id==f.scope.npc||id==f.scope.actor||std::none_of(f.bags.host.items.begin(),f.bags.host.items.end(),
                        [&](const auto& item){return item.id==id&&item.object;}))return {};
                    native=static_cast<std::uint16_t>(id);
                }
                const std::string key(section);
                for(const auto& [other,id]:custody)if(other!=key&&native&&id==native)return {};
                const auto prior=custody.emplace(key,native);
                if(!prior.second&&prior.first->second!=native)return {};
                return native.has_value();
            });
            return row.empty()&&checked&&*checked==read.passed;
        }
        if(stock_party_recruitment::allowed(callback,f.graph.id,phrase)){
            const auto prefix="original_topic_disabled:"+expected_npc+":";
            if(read.shape.compare(0,prefix.size(),prefix)!=0)return false;
            const auto state=read.shape.substr(prefix.size());
            if(state!="0:0"&&state!="0:1"&&state!="1:0"&&state!="1:1")return false;
            return stock_party_recruitment::available(state[0]=='1',state[2]=='1')==read.passed;
        }
        // Exact original actor-zero Sokolov no-note read (not the delivery).
        return callback=="dialogs_jupiter.pri_a15_sokolov_actor_has_not_note"&&
            read.shape=="original_sokolov_evacuation_note:"+expected_npc+":"+(read.passed?"1":"0");
    }
};
// Only the one exact two-speaker Cardan XML contributes a member flag
// before the terminal NPC's flag. The single deferred receipt is associated
// with that original NPC answer; neither flag may be replayed independently.
inline bool split_handoff_effect(const Frame& f,const Node& terminal,const tq::Definition& d){
    const auto* r=stock_shared_turnin::find(f.graph.id);
    if(!r||!r->split_flags()||!shared_turnin_shape(f.graph)||!f.scope.managed||f.registry_source.empty()||
       terminal.id!=r->terminal()||f.effects.count("0")||!f.eligible.count("0")||!f.eligible.count(terminal.id)||
       d.dialogue!=f.graph.id||d.phrase!=terminal.id||d.kind!=tq::Kind::story_sequence||!tq::registry_source_effect(d)||
       d.give_info!=r->gives[0]||d.story_additions.size()!=1||d.story_additions[0].flag!=r->gives[1]||
       d.reward||d.item_payment||d.info_action||d.close_member_first||d.replacement||d.have!=terminal.have||d.lacks!=terminal.lacks)return false;
    const auto absent=[&](const char* flag){const auto row=f.info_reads.find(flag);return row!=f.info_reads.end()&&!row->second;};
    return absent(r->gives[0])&&absent(r->gives[1]);
}
inline bool registry_source_frame(const Frame& f){
    if(!f.scope.managed||f.scope.script==script_dialogue::Person::none||f.registry_source.empty()||
       !stock_registry_xml::source(f.registry_source)||!registry_source_topic(f.graph)||
       !tq::registry_counterparty(f.scope,f.bags)||
       (f.graph.id=="jup_a10_stalker_vano_outfit_money_yes"&&f.scope.script!=script_dialogue::Person::vano))return false;
    // The exact simulation inquiry belongs only to the base original
    // dialogue XML, not an identically shaped topic in a regional file.
    if(simulation_skadovsk_topic(f.graph)&&stock_registry_xml::source(f.registry_source)!=&stock_registry_xml::sources[0])return false;
    if((f.graph.id==stock_zulus_counter::topic||f.graph.id==stock_faction_dialogue::topic(true)||
        f.graph.id==stock_faction_dialogue::topic(false))&&stock_registry_xml::source(f.registry_source)!=&stock_registry_xml::sources[2])return false;
    if(const auto* rule=flag_closing_rule(f.graph.id))
        if(stock_registry_xml::source(f.registry_source)!=&stock_registry_xml::sources[rule->level=="zaton"?1:2])return false;
    if(const auto* handin=stock_shared_turnin::find(f.graph.id))
        if(stock_registry_xml::source(f.registry_source)!=&stock_registry_xml::sources[std::string_view(handin->level)=="zaton"?1:2])return false;
    // No other actor may borrow a start graph, even if a different
    // installed NPC happens to expose the same XML topic.
    if((stock_pripyat_start::topic(f.graph.id)||f.graph.id==stock_pripyat_start::evacuation_ready)&&
       (f.scope.script!=script_dialogue::Person::kovalsky||stock_registry_xml::source(f.registry_source)!=&stock_registry_xml::sources[3]))return false;
    if(f.graph.generic_npc_opening){
        const auto* rule=intro_rule(f.graph.id);
        if(!rule||f.scope.script!=rule->person||stock_registry_xml::source(f.registry_source)!=&stock_registry_xml::sources[rule->source])return false;
    }
    if(stock_raid::topic(f.graph.id)&&stock_registry_xml::source(f.registry_source)!=&stock_registry_xml::sources[1])return false;
    if(const auto* lead=stock_campaign_custody::lead(f.graph.id))
        if(stock_registry_xml::source(f.registry_source)!=&stock_registry_xml::sources[lead->level=="zaton"?1:2])return false;
    const auto reads=[&](const Strings& required,bool expected)->std::optional<bool>{
        bool all=true;
        for(const auto& id:required){const auto it=f.info_reads.find(id);if(it==f.info_reads.end())return {};all=all&&(it->second==expected);}
        return all;
    };
    stock_registry_world::Snapshot world;RegistryContactReads contact;std::size_t reviewed_rows=0;
    const auto flag=[&](std::string_view id)->std::optional<bool>{
        const auto it=f.info_reads.find(std::string(id));if(it==f.info_reads.end())return {};return it->second;
    };
    const auto conditions=[&](const std::string& id,const Strings& callbacks)->std::optional<bool>{
        const auto row=f.reviewed.find(id);
        if(callbacks.empty()){if(row!=f.reviewed.end())return {};return true;}
        if(row==f.reviewed.end()||row->second.size()!=callbacks.size())return {};
        ++reviewed_rows;bool all=true;
        for(std::size_t i=0;i<callbacks.size();++i){
            const auto& read=row->second[i];
            if(shared_world_condition_name(callbacks[i])||(id.empty()&&simulation_skadovsk_topic(f.graph)&&
               (callbacks[i]=="dialogs.npc_stalker"||callbacks[i]=="dialogs.npc_bandit"))){
                if(!stock_registry_world::matches(world,callbacks[i],read.shape,read.passed,flag))return {};
            }else if(!contact.matches(f,id,callbacks[i],read))return {};
            if(!read.passed)all=false;
        }
        return all;
    };
    const auto topic=conditions("",f.graph.conditions);
    const auto h=reads(f.graph.have,true);
    if(!topic||!*topic||!h||!*h||
       (world.native_npc&&(!simulation_skadovsk_topic(f.graph)||world.native_npc->first!=std::to_string(f.scope.npc))))return false;
    const auto parity=roles(f.graph);if(!parity)return false;
    if(!f.resumed_gives.empty()){
        if(!stageable_topic(f.graph)||f.resumed_gives.size()>tq::story_give_limit*f.graph.nodes.size())return false;
        // An already written flag belongs to a COMPLETE original staged
        // give-list somewhere in this very graph. It remains actual host
        // evidence, not a way to enter an initially unavailable topic.
        for(const auto& id:f.resumed_gives){
            const auto prior=f.info_reads.find(id);if(prior==f.info_reads.end()||!prior->second)return false;
            const auto giving=std::find_if(f.graph.nodes.begin(),f.graph.nodes.end(),[&](const auto& n){
                return registry_stageable_node(f.graph,n,parity->at(n.id))&&
                    (n.info==id||std::find(n.more_info.begin(),n.more_info.end(),id)!=n.more_info.end())&&
                    f.resumed_gives.count(n.info)&&std::all_of(n.more_info.begin(),n.more_info.end(),
                        [&](const auto& addition){return f.resumed_gives.count(addition)!=0;});
            });
            if(giving==f.graph.nodes.end())return false;
        }
    }
    for(const auto& id:f.graph.lacks){
        const auto row=f.info_reads.find(id);
        if(row==f.info_reads.end()||row->second!=bool(f.resumed_gives.count(id)))return false;
    }
    std::size_t expected_effects=0,expected_closes=0;
    for(const auto& n:f.graph.nodes){
        const auto have=reads(n.have,true),lacks=reads(n.lacks,false);
        const auto pass=conditions(n.id,n.conditions);
        if(!have||!lacks||!pass||bool(f.eligible.count(n.id))!=(*have&&*lacks&&*pass))return false;
        if(!f.eligible.count(n.id))continue;
        // All original predicates (including masked alternatives) remain
        // exact. Session::viable()/npc_after() separately prove reachability
        // of each offered ORIGINAL choice: zero eligible answers, different
        // simultaneous alternatives and unavailable effects remove only that
        // branch, not its unrelated supported siblings. Equivalent pure
        // flavor replies retain existing source-order presentation.
        const bool original_close=n.next.empty()&&n.action=="dialogs.break_dialog";
        const bool original_credit=registry_cash_node(f.graph,n,parity->at(n.id));
        const auto passive=f.passive_closes.find(n.id);
        if(passive!=f.passive_closes.end()){
            if(!original_close||info_effect(n)||passive->second!=parity->at(n.id))return false;
            ++expected_closes;
        }
        if(!info_effect(n))continue;
        const auto& primary=n.info.empty()?n.disable:n.info;
        const auto kind=n.info.empty()?tq::Kind::story_disable:(!n.disable.empty()?tq::Kind::story_replace:
            (n.more_info.empty()?tq::Kind::story:tq::Kind::story_sequence));
        const auto present=[&](const std::string& id,bool expected){
            const auto row=f.info_reads.find(id);return row!=f.info_reads.end()&&row->second==expected;
        };
        const auto effect=f.effects.find(n.id);
        // Missing derivation is not a successful no-op. The source graph
        // retains the actual give/disable list, so viability refuses it
        // when selected or spoken by the NPC, even if an unrelated branch
        // can be offered. Never authorize a receipt for the missing effect.
        if(effect==f.effects.end())continue;
        if(const auto* shared=stock_shared_turnin::find(f.graph.id);shared&&shared->split_flags()){
            if(!split_handoff_effect(f,n,effect->second))return false;
            ++expected_effects;continue;
        }
        if((!n.info.empty()&&!present(n.info,false))||
           (!n.disable.empty()&&!present(n.disable,true)))return false;
        const auto& d=effect->second;
        if(!tq::registry_source_effect(d)||d.kind!=kind||d.dialogue!=f.graph.id||d.phrase!=n.id||
           d.give_info!=primary||d.have!=n.have||d.lacks!=n.lacks||d.story_additions.size()!=n.more_info.size()||
           bool(d.close_member_first)!=original_close||
           bool(d.reward)!=original_credit||
           (original_credit&&((!tq::registry_cash_credit(d)&&!tq::registry_cash_payment(d))||
              (tq::registry_cash_payment(d)&&(!f.bags.counterparty||f.scope.script!=script_dialogue::Person::vano))||
              *d.reward->stock_member_first!=parity->at(n.id)||
              d.reward->action!=n.action||!f.bags.guest.read_only_custody||!f.bags.guest.wallet_settlement||
              !tq::verified_supply_bag(f.bags.guest)))||
           (d.close_member_first&&(*d.close_member_first!=parity->at(n.id)||n.info.empty()))||
           (kind==tq::Kind::story_replace&&(!d.replacement||d.replacement->flag!=n.disable)))return false;
        for(std::size_t i=0;i<n.more_info.size();++i)
            if(!present(n.more_info[i],false)||d.story_additions[i].flag!=n.more_info[i])return false;
        ++expected_effects;
    }
    return reviewed_rows==f.reviewed.size()&&expected_effects==f.effects.size()&&expected_closes==f.passive_closes.size();
}
// Only exact already-displayed source effects may continue a registered
// visit. Debit, removal, hidden action and unrelated reactive replies
// cannot enter this lane; the original Vano memory itself has no debit.
inline bool registry_staged_effect(const Frame& f,const tq::Definition& effect){
    if(!registry_source_frame(f)||!tq::registry_source_effect(effect))return false;
    const auto* node=f.graph.get(effect.phrase);const auto speakers=roles(f.graph);const auto actual=f.effects.find(effect.phrase);
    return node&&speakers&&f.eligible.count(node->id)&&stageable_effect(f.graph,*node,effect)&&registry_stageable_node(f.graph,*node,speakers->at(node->id))&&
        actual!=f.effects.end()&&tq::same_visit_definition(actual->second,effect);
}
// A genuine final member utterance may itself give the original flag;
// the mounted source has no NPC answer at all. The ordinary offer selects
// that original node, and the same fresh transaction still has to commit.
inline bool registry_terminal_member_effect(const Frame& f,const tq::Definition& effect,const std::string& selected){
    if(!registry_source_frame(f)||!tq::registry_source_effect(effect)||effect.dialogue!=f.graph.id)return false;
    const auto* node=f.graph.get(effect.phrase);const auto speakers=roles(f.graph);const auto actual=f.effects.find(effect.phrase);
    return node&&speakers&&speakers->at(node->id)&&f.eligible.count(node->id)&&node->next.empty()&&
        node->label==selected&&actual!=f.effects.end()&&tq::same_visit_definition(actual->second,effect);
}
// Only an actor-initiated, wholly spoken inquiry unlocked by the canonical
// campaign. Check the original graph, not merely an empty derived effect
// list: an unimplemented item transfer is not a harmless conversation.
// Called after graph and loaded CPhrase validation. The member chooses;
// each member line has at most one original NPC answer (no RNG substitute).
inline bool passive_story_inquiry(const Frame& f,const std::map<std::string,bool>& speakers){
    const auto& g=f.graph;
    if(!f.scope.managed||stock_pripyat_start::topic(g.id)||g.have.empty()||!g.conditions.empty()||
       !g.topic_action.empty()||!f.effects.empty()||!f.passive_closes.empty()||!f.resumed_gives.empty()||
       !f.reviewed.empty()||g.nodes.size()<2||speakers.size()!=g.nodes.size())return false;
    InfoReads expected;
    for(const auto& flag:g.have)if(!expected.emplace(flag,true).second)return false;
    for(const auto& flag:g.lacks)if(!expected.emplace(flag,false).second)return false;
    if(f.info_reads!=expected)return false;
    for(const auto& n:g.nodes){
        const auto speaker=speakers.find(n.id);
        if(speaker==speakers.end()||(speaker->second&&n.next.size()>1)||!f.eligible.count(n.id)||
           n.text!=g.id+"_"+n.id||n.finalizer||info_effect(n)||!n.action.empty()||
           !n.conditions.empty()||!n.have.empty()||!n.lacks.empty())return false;
    }
    return true;
}
// The exact original two-speaker close comes AFTER all XML gives and
// any independently checked pure removal. Reprove the whole authored list
// in its original order, including a task-bearing last prefix grant.
inline bool terminal_close_effect(const Node& n,const tq::Definition& d){
    if(!d.close_member_first||n.action!="dialogs.break_dialog"||!n.next.empty()||n.info.empty()||
       (d.replacement?n.disable!=d.replacement->flag:!n.disable.empty()))return false;
    if(!d.grant_prefix.empty()){
        if(n.info!=d.grant_prefix.front().flag||n.more_info.size()!=d.grant_prefix.size()||
           n.more_info.back()!=d.give_info)return false;
        for(std::size_t i=1;i<d.grant_prefix.size();++i)if(n.more_info[i-1]!=d.grant_prefix[i].flag)return false;
    }else{
        if(n.info!=d.give_info||n.more_info.size()!=d.story_additions.size())return false;
        for(std::size_t i=0;i<d.story_additions.size();++i)if(n.more_info[i]!=d.story_additions[i].flag)return false;
    }
    return true;
}
// Compare every displayed member/NPC option against the exact canonical
// reads; missing world evidence must not be interpreted as a negative fact.
inline bool kovalsky_frame(const Frame& f){
    if(f.graph.id!=stock_kovalsky::topic)return true;
    const auto& reads=f.info_reads;
    for(const char* key:{stock_kovalsky::heli,"pri_a17_colonel_question_unavailable","pri_b305_fifth_cam_end",
                         "jup_b43_stalker_assistant_met","pri_a15_sokolov_out","pas_b400_sokolov_dead"})
        if(!reads.count(key))return false;
    if(reads.at("pri_a17_colonel_question_unavailable")||reads.at("pri_b305_fifth_cam_end"))return false;
    const bool absent=reads.at("pri_a15_sokolov_out")&&reads.at("pas_b400_sokolov_dead");
    const auto review=f.reviewed.find("11121");
    if(review==f.reviewed.end()||review->second.size()!=1||review->second[0].passed!=absent||
       review->second[0].shape!=std::string("stock_alife_info:")+stock_kovalsky::source_callback)return false;
    for(const auto& row:f.graph.nodes){
        bool pass=true;
        for(const auto& id:row.have){const auto r=reads.find(id);if(r==reads.end())return false;pass&=r->second;}
        for(const auto& id:row.lacks){const auto r=reads.find(id);if(r==reads.end())return false;pass&=!r->second;}
        if(row.id=="11121")pass&=absent;
        if(pass!=bool(f.eligible.count(row.id)))return false;
    }
    const auto grant=f.effects.find("1411");
    return reads.at(stock_kovalsky::heli)?f.effects.empty():(f.effects.size()==1&&grant!=f.effects.end()&&grant->second.kind==tq::Kind::story&&stageable(grant->second));
}
inline bool campaign_custody_frame(const Frame& f){
    namespace c=stock_campaign_custody;
    if(!c::topic(f.graph.id))return true;
    const auto exact_read=[&](const std::string& phrase)->const PredicateRead*{
        const auto row=f.reviewed.find(phrase);
        if(row==f.reviewed.end()||row->second.size()!=1||row->second.front().shape.rfind("stock_campaign_custody:",0)!=0)return nullptr;
        return &row->second.front();
    };
    if(f.graph.id==c::lair){
        const auto* present=exact_read("13");const auto* absent=exact_read("11");
        if(!present||!absent||present->passed==absent->passed||present->shape!=absent->shape||
           present->passed!=bool(f.eligible.count("13"))||absent->passed!=bool(f.eligible.count("11")))return false;
        // The extra NPC terminal is spoken only from the actually held-gas
        // branch. Its ordered grants cannot make the no-gas option eligible.
        return true;
    }
    const auto* read=exact_read("");return read&&read->passed;
}
inline bool pripyat_start_frame(const Frame& f){
    namespace p=stock_pripyat_start;
    if(!p::topic(f.graph.id)&&f.graph.id!=p::evacuation_ready)return true;
    const auto& reads=f.info_reads;
    const auto present=[&](const char* id,bool expected){const auto r=reads.find(id);return r!=reads.end()&&r->second==expected;};
    if(f.graph.id==p::mission){if(!present(p::mission_done,false))return false;}
    else if(f.graph.id==p::evacuation||f.graph.id==p::evacuation_ready){
        if(!present(p::instructions,true)||!present(p::ready,f.graph.id==p::evacuation_ready))return false;
        if(f.graph.id==p::evacuation_ready&&!present(p::cover,false))return false;
        if(f.graph.id==p::evacuation){const auto silent=f.effects.find("1011");
            if(silent!=f.effects.end()&&(silent->second.label!=f.graph.get("11")->label||silent->second.kind!=tq::Kind::story||!stageable(silent->second)))return false;}
    }else if(!present(p::mission_done,true)||!present(p::recon_done,true)||!present(p::got_gauss,false))return false;
    for(const auto& row:f.graph.nodes){
        bool pass=true;
        for(const auto& id:row.have){const auto r=reads.find(id);if(r==reads.end())return false;pass&=r->second;}
        for(const auto& id:row.lacks){const auto r=reads.find(id);if(r==reads.end())return false;pass&=!r->second;}
        if(pass!=bool(f.eligible.count(row.id)))return false;
    }
    return true;
}
inline bool flag_closing_frame(const Frame& f){
    const auto* r=flag_closing_rule(f.graph.id);if(!r)return true;
    const auto* root=f.graph.get("0");
    if(!f.scope.managed||!root||!flag_closing_replies(f.graph,*root)||!f.reviewed.empty()||
       !f.passive_closes.empty())return false;
    const std::string give(r->give);
    const bool resumed=!f.resumed_gives.empty();
    if(resumed&&f.resumed_gives!=std::set<std::string>{give})return false;
    if(f.info_reads.size()!=f.graph.have.size()+f.graph.lacks.size()+1)return false;
    const auto has=[&](const std::string& flag,bool expected){
        const auto it=f.info_reads.find(flag);return it!=f.info_reads.end()&&it->second==expected;
    };
    for(const auto& flag:f.graph.have)if(!has(flag,true))return false;
    for(const auto& flag:f.graph.lacks)if(!has(flag,resumed&&flag==give))return false;
    const auto branch=f.info_reads.find(std::string(r->branch));if(branch==f.info_reads.end())return false;
    const auto response=branch->second==r->positive_first?"1":"2";
    if(f.eligible!=std::set<std::string>{"0",response})return false;
    if(resumed)return f.effects.empty();
    const auto effect=f.effects.find("0");
    return f.effects.size()==1&&effect!=f.effects.end()&&effect->second.kind==tq::Kind::story&&
        effect->second.give_info==give&&stageable(effect->second);
}
inline bool stock_farewell_frame(const Frame& f){
    const auto& g=f.graph;
    const auto* n=g.get("0");
    return f.scope.managed&&script_dialogue::is_generic(f.scope.script)&&f.farewell&&f.farewell->closure&&
        f.farewell->seed<=99&&stock_registry_xml::source(f.registry_source)==&stock_registry_xml::sources[0]&&
        g.id=="actor_break_dialog"&&g.priority==-5&&g.caption.empty()&&!g.generic_npc_opening&&g.nodes.size()==1&&
        g.have.empty()&&g.lacks.empty()&&g.conditions.empty()&&g.topic_action.empty()&&n&&
        n->text=="actor_break_dialog_0"&&n->action=="dialogs.break_dialog"&&n->finalizer&&n->next.empty()&&
        n->have.empty()&&n->lacks.empty()&&n->conditions.empty()&&!info_effect(*n)&&
        f.eligible==std::set<std::string>{"0"}&&f.passive_closes==std::map<std::string,bool>{{"0",true}}&&
        f.reviewed.empty()&&f.effects.empty()&&f.info_reads.empty()&&f.resumed_gives.empty()&&!f.bags.counterparty;
}
inline bool stock_universal_frame(const Frame& f){
    if(!f.universal||!stock_universal::valid(*f.universal)||!f.scope.managed||!script_dialogue::is_generic(f.scope.script)||
       !tq::valid(f.scope)||!f.journal.valid()||!(f.scope.context==f.journal.context)||!tq::valid(f.bags,f.scope)||
       !valid_dialogue_label(f.npc_label,dialogue_name_max)||f.bags.counterparty||f.farewell||
       stock_registry_xml::source(f.registry_source)!=&stock_registry_xml::sources[0]||
       !f.effects.empty()||!f.passive_closes.empty()||!f.resumed_gives.empty()||!f.reviewed.empty()||!f.info_reads.empty())return false;
    const auto& g=f.graph;const auto& u=*f.universal;
    const auto* entry=g.get("0");const auto* npc=g.get(u.npc_id);
    Strings choices;for(const auto& q:u.questions)choices.push_back(q.id);choices.push_back(u.exit_id);
    if(g.id!="dm_universal_dialog"||g.nodes.size()!=u.questions.size()+3||g.priority||!g.caption.empty()||g.generic_npc_opening||
       !g.have.empty()||!g.lacks.empty()||!g.topic_action.empty()||g.conditions!=Strings{"dialog_manager.uni_dialog_precond"}||
       !entry||!npc||entry->text!="dm_universal_actor_start"||entry->next!=Strings{u.npc_id}||
       npc->text!="dm_universal_npc_start_"+std::to_string(unsigned(u.npc_id.front()-'1'))||npc->label!=u.npc_label||
       npc->next!=choices)return false;
    for(const auto& n:g.nodes)if(!valid_dialogue_label(n.label)||n.finalizer||info_effect(n)||!n.have.empty()||!n.lacks.empty()||
       !n.conditions.empty()||!f.eligible.count(n.id))return false;
    if(f.eligible.size()!=g.nodes.size()||!entry->action.empty()||!npc->action.empty())return false;
    for(const auto& q:u.questions){
        const auto* n=g.get(q.id);if(!n||n->label!=q.label||!n->next.empty()||
           n->text!="dm_"+std::string(stock_universal::name(q.category))+"_general"||n->action!="dialog_manager.fill_priority_"+std::string(stock_universal::name(q.category))+"_table")return false;
        std::set<std::string> ids;for(const auto& reply:q.replies)if(!ids.insert(reply.id).second||!valid_dialogue_label(reply.label))return false;
    }
    const auto* leave=g.get(u.exit_id);return leave&&leave->text=="dm_universal_actor_exit"&&leave->label==u.exit_label&&leave->action.empty()&&leave->next.empty();
}
inline bool stock_inquiry_frame(const Frame& f){
    namespace qi=stock_quest_inquiry;
    if(!f.inquiry||!qi::valid(*f.inquiry)||!inquiry_roles(f.graph)||!f.scope.managed||!script_dialogue::is_generic(f.scope.script)||
       !tq::valid(f.scope)||!f.journal.valid()||!(f.scope.context==f.journal.context)||!tq::valid(f.bags,f.scope)||
       !valid_dialogue_label(f.npc_label,dialogue_name_max)||f.bags.counterparty||f.farewell||f.universal||
       stock_registry_xml::source(f.registry_source)!=&stock_registry_xml::sources[0]||
       !f.effects.empty()||!f.passive_closes.empty()||!f.resumed_gives.empty())return false;
    // The local provider observes original native world predicates and
    // canonical flags. Independently validate the exact complete set
    // of eligible NPC alternatives for each displayed original question.
    stock_registry_world::Snapshot world;
    const auto flag=[&](std::string_view key)->std::optional<bool>{
        const auto at=f.info_reads.find(std::string(key));return at==f.info_reads.end()?std::nullopt:std::optional<bool>(at->second);
    };
    const auto allowed=[&](const Node& n)->std::optional<bool>{
        bool yes=true;
        for(const auto& value:n.have){const auto v=flag(value);if(!v)return {};yes=yes&&*v;}
        for(const auto& value:n.lacks){const auto v=flag(value);if(!v)return {};yes=yes&&!*v;}
        const auto found=f.reviewed.find(n.id);
        std::size_t k=0;
        for(const auto& cb:n.conditions){
            if(std::string_view(cb)==qi::disabled){yes=yes&&qi::available(f.inquiry->cache,n.id);continue;}
            if(const auto* rule=qi::terrain_rule(cb)){const auto pass=qi::terrain_pass(*rule,f.inquiry->terrain);if(!pass)return {};yes=yes&&*pass;continue;}
            if(!shared_world_condition_name(cb)||found==f.reviewed.end()||k>=found->second.size())return {};
            const auto& read=found->second[k++];
            if(!stock_registry_world::matches(world,cb,read.shape,read.passed,flag))return {};
            yes=yes&&read.passed;
        }
        if(found!=f.reviewed.end()&&found->second.size()!=k)return {};
        return yes;
    };
    std::set<std::string> exact{"0","1","98"};
    for(const auto& q:f.inquiry->questions){
        const auto* node=f.graph.get(q.id);if(!node)return false;const auto pass=allowed(*node);if(!pass||!*pass)return false;
        if(!exact.insert(q.id).second)return false;
        std::set<std::string> replies;
        for(const auto& id:node->next){
            const auto* reply=f.graph.get(id);if(!reply)return false;const auto permit=allowed(*reply);if(!permit)return false;
            if(*permit){
                if(info_effect(*reply)||!reply->action.empty()||!reply->next.empty()||!replies.insert(id).second||!exact.insert(id).second)return false;
            }
        }
        if(replies!=std::set<std::string>(q.replies.begin(),q.replies.end()))return false;
    }
    return f.eligible==exact;
}
// The complete original graph is pinned by the native source provider;
// this is just its spoken 0 -> 1 -> (11 yes / 12 no) display projection.
// The invisible effectful 111 is executed only by the route escrow after
// a real save, never by the generic pure dialogue lane.
// Resolve the price from the exact offered NPC row, not a received amount
// or a generic infer-from-phrase convention. A contradictory graph fails.
inline const stock_route_autosave::Fare* shown_route_fare(const Graph& g){
    namespace r=stock_route_autosave;
    const auto* normal=r::fare(g.id,false);const auto* discount=r::fare(g.id,true);
    if(!normal||normal==discount)return normal;
    const bool n=g.get(normal->offer),d=g.get(discount->offer);
    return n==d?nullptr:n?normal:discount;
}
inline Strings fare_edges(const stock_route_autosave::Fare& t,std::string_view key){
    return key=="0"?Strings{t.offer}:key==t.offer?Strings{t.choose,t.decline}:
        t.decline_reply&&key==t.decline?Strings{t.decline_reply}:Strings{};
}
inline bool stock_remote_route_frame(const Frame& f){
    namespace r=stock_route_autosave;
    const bool zulus=f.graph.id==r::zulus_topic,pilot=r::pilot_route(f.graph.id);
    const auto* terms=shown_route_fare(f.graph);
    if(r::fare(f.graph.id,false)&&!terms)return false;
    if((f.zulus_after_save||f.zulus_full_crew)&&!zulus)return false;
    if(f.zulus_after_save&&f.zulus_full_crew)return false;
    std::set<std::string> expected_ids=terms?std::set<std::string>{"0",terms->offer,terms->choose,terms->decline}:
        zulus&&!f.zulus_after_save?std::set<std::string>{"0"}:std::set<std::string>{"0","1","11","12"};
    if(terms&&terms->decline_reply)expected_ids.emplace(terms->decline_reply);
    if(!f.stock_remote_route||!r::remote_route(f.graph.id)||!f.scope.managed||
       !tq::valid(f.scope)||!f.journal.valid()||!(f.scope.context==f.journal.context)||!tq::valid(f.bags,f.scope)||
       !valid_dialogue_label(f.npc_label,dialogue_name_max)||f.graph.nodes.size()!=expected_ids.size()||f.graph.priority||!f.graph.caption.empty()||
       !f.graph.have.empty()||!f.graph.lacks.empty()||!f.graph.conditions.empty()||!f.graph.topic_action.empty()||f.graph.generic_npc_opening||
       !f.effects.empty()||!f.reviewed.empty()||!f.info_reads.empty()||!f.passive_closes.empty()||!f.resumed_gives.empty()||
       f.farewell||f.universal||f.inquiry||stock_registry_xml::source(f.registry_source)!=&stock_registry_xml::sources[pilot?1:2]||f.eligible!=expected_ids)return false;
    if(terms&&(!f.bags.guest.custody||!f.bags.guest.wallet_settlement||!f.bags.guest.custody->money||!r::funded(*terms,*f.bags.guest.custody->money)))return false;
    for(const auto& key:expected_ids){
        const auto* n=f.graph.get(key);if(!n||n->text!=f.graph.id+"_"+key||!valid_dialogue_label(n->label)||
           !n->have.empty()||!n->lacks.empty()||!n->conditions.empty()||info_effect(*n)||n->finalizer||!n->action.empty())return false;
        const Strings expected=terms?fare_edges(*terms,key):key=="0"&&(!zulus||f.zulus_after_save)?Strings{"1"}:key=="1"?Strings{"11","12"}:Strings{};
        if(n->next!=expected)return false;
    }
    return true;
}
inline bool valid(const Frame& f){
    if(f.stock_remote_route)return stock_remote_route_frame(f);
    if(stock_route_autosave::remote_route(f.graph.id)||f.zulus_after_save||f.zulus_full_crew)return false;
    if(f.inquiry)return stock_inquiry_frame(f);
    if(stock_quest_inquiry::find(f.graph.id))return false;
    if(f.universal)return stock_universal_frame(f);
    const bool automatic_intro=f.graph.generic_npc_opening&&intro_shape(f.graph);
    if((registry_start_id(f.graph.id)||f.graph.generic_npc_opening)&&!automatic_intro)return false; // never a member option
    if(automatic_intro){
        const auto* terminal=intro_terminal(f.graph,f.eligible);
        if(!terminal||f.registry_source.empty()||!f.resumed_gives.empty()||!f.passive_closes.empty()||f.effects.size()!=1)return false;
        const auto effect=f.effects.find(terminal->id);
        if(effect==f.effects.end()||effect->second.give_info!=terminal->info||!tq::registry_pure_effect(effect->second)||
           effect->second.label!=terminal->label||effect->second.source_identity.size()<2||
           effect->second.source_identity[0]!=terminal->text||effect->second.source_identity[1]!=terminal->text)return false;
    }
    if(f.farewell){if(!stock_farewell_frame(f))return false;}
    else if(!f.registry_source.empty()){
        if(!registry_source_frame(f))return false;
    }else if(f.scope.script!=script_dialogue::Person::none){
        if(!f.passive_closes.empty()||!f.resumed_gives.empty()||!tq::registry_counterparty(f.scope,f.bags))return false;
        if(registry_effect_topic(f.scope.script,f.graph)){
            const auto* rule=script_dialogue::commit_rule(f.scope.script,f.graph.id);
            if(!rule||f.eligible!=std::set<std::string>{"0","1"})return false;
            const auto reads_all=[&](const Strings& ids,bool expected){
                for(const auto& id:ids){const auto it=f.info_reads.find(id);if(it==f.info_reads.end()||it->second!=expected)return false;}
                return true;
            };
            // A new/old topic ordinal cannot revive a lead once any other
            // party member has changed its live host prerequisites.
            if(!(reads_all(f.graph.have,true)&&reads_all(f.graph.lacks,false)))return false;
            const auto effect=f.effects.find(rule->phrase);
            if(f.effects.size()!=1||effect==f.effects.end()||!tq::registry_flag_effect(f.scope.script,effect->second))return false;
        }else if(!registry_read_only_topic(f.scope.script,f.graph)||!f.effects.empty())return false;
    }
    const auto parity=roles(f.graph);
    if((stock_party_recruitment::topic(f.graph.id)||f.graph.id==stock_kovalsky::topic||stock_campaign_custody::topic(f.graph.id)||stock_pripyat_start::topic(f.graph.id)||f.graph.id==stock_pripyat_start::evacuation_ready)&&!f.scope.managed)return false;
    if(!valid_dialogue_label(f.npc_label,dialogue_name_max)||!tq::valid(f.scope)||!f.journal.valid()||!(f.scope.context==f.journal.context)||!tq::valid(f.bags,f.scope)||!parity||!kovalsky_frame(f)||!campaign_custody_frame(f)||!pripyat_start_frame(f)||!flag_closing_frame(f))return false;
    for(const auto& k:f.eligible)if(!f.graph.get(k))return false;
    if(!f.resumed_gives.empty()){
        if(!f.scope.managed||!stageable_topic(f.graph)||has_silent_nodes(f.graph)||f.resumed_gives.size()>tq::story_give_limit*24)return false;
        for(const auto& id:f.resumed_gives){const auto proof=f.info_reads.find(id);if(proof==f.info_reads.end()||!proof->second)return false;bool original=false;
            for(const auto& n:f.graph.nodes)if((parity->at(n.id)?(pure_staged_replies(f.graph,n)||reactive_member_reply(f.graph,n)||verified_closing_replies(f.graph,n)):(pure_staged_npc(f.graph,n)||money_staged_npc_close(f.graph,n)))&&
                (n.info==id||std::find(n.more_info.begin(),n.more_info.end(),id)!=n.more_info.end()))original=true;
            if(!original)return false;}
    }
    if(has_silent_nodes(f.graph)&&f.graph.id!=stock_pripyat_start::evacuation&&!automatic_intro&&(!f.effects.empty()||!f.passive_closes.empty()||f.eligible.size()!=f.graph.nodes.size()))return false;
    for(const auto& [id,member_first]:f.passive_closes){
        const auto* n=f.graph.get(id);
        if(!f.scope.managed||!n||!f.eligible.count(id)||f.effects.count(id)||member_first!=parity->at(id)||
           n->action!="dialogs.break_dialog"||!n->next.empty()||info_effect(*n))return false;
    }
    std::map<std::string,std::size_t> requires_review;
    if(!f.graph.conditions.empty())requires_review.emplace("",f.graph.conditions.size());
    for(const auto& n:f.graph.nodes)if(!n.conditions.empty())requires_review.emplace(n.id,n.conditions.size());
    if(f.reviewed.size()!=requires_review.size())return false;
    for(const auto& [key,rows]:f.reviewed){
        const auto expected=requires_review.find(key);
        if(expected==requires_review.end()||rows.size()!=expected->second)return false;
        for(const auto& read:rows)if(read.shape.empty()||read.shape.size()>128||
            (!read.passed&&(key.empty()||f.eligible.count(key))))return false;
    }
    if(f.info_reads.size()>25u*(32u+6u*condition_limit))return false;
    for(const auto& read:f.info_reads)if(!tq::id(read.first))return false;
    for(const auto& [id,d]:f.effects){const auto* n=f.graph.get(id);if(!n||d.dialogue!=f.graph.id||
       d.phrase!=id||!tq::compatible(d,f.journal)||!tq::projected_bags(d,f.scope,f.bags))return false;
        if(const auto* r=stock_shared_turnin::find(f.graph.id);r&&r->split_flags()){
            if(!split_handoff_effect(f,*n,d))return false;
            continue;
        }
        if(verified_closing_replies(f.graph,*n)&&(!f.scope.managed||d.kind!=tq::Kind::story||!stageable(d)))return false;
        if(!n->next.empty()&&(parity->at(id)?(pure_staged_replies(f.graph,*n)||reactive_member_reply(f.graph,*n)):(pure_staged_npc(f.graph,*n)||money_staged_npc_close(f.graph,*n)))&&
           (!f.scope.managed||!stageable_effect(f.graph,*n,d)))return false;
        if(!parity->at(id)&&money_staged_npc_close(f.graph,*n)&&(!money_close_effect(f.graph,*n,d)||
           !f.passive_closes.count(n->next.front())||!f.passive_closes.at(n->next.front())))return false;
        if(d.close_member_first){
            if(!f.scope.managed||*d.close_member_first!=parity->at(id)||!terminal_close_effect(*n,d))return false;
            continue; // compatible() already verified every independently derived original effect
        }
        if(d.info_action){
            // Exact actor's original direct info action instead of an XML
            // flag. Never silently add, duplicate or skip a loaded effect.
            if(info_effect(*n)||n->action!=d.info_action->action||!parity->at(id)||!pure_closing_replies(f.graph,*n))return false;
            // A compound info+credit action must end on that same original
            // member utterance, not skip or reorder any NPC continuation.
            if(d.reward&&!n->next.empty())return false;
            continue;
        }
        if(!d.grant_prefix.empty()){
            // Exactly the whole original ordered list: pure prefix flags
            // FIRST, one actual task-bearing grant LAST. Never omit or
            // reorder the original list or attach a scripted effect.
            if(n->info!=d.grant_prefix.front().flag||n->more_info.size()!=d.grant_prefix.size()||
               n->more_info.back()!=d.give_info||!n->action.empty()||!n->disable.empty()||
               (!n->next.empty()&&(parity->at(id)?(!pure_closing_replies(f.graph,*n)&&!pure_staged_replies(f.graph,*n)):!pure_staged_npc(f.graph,*n))))return false;
            for(std::size_t i=1;i<d.grant_prefix.size();++i)if(d.grant_prefix[i].flag!=n->more_info[i-1])return false;
            continue;
        }
        if(d.kind==tq::Kind::story_sequence||d.conjunction_source||d.kind==tq::Kind::story_replace){
            if(n->info.empty()||d.give_info!=n->info||(!n->disable.empty()&&d.kind!=tq::Kind::story_replace)||
               ((!n->action.empty()&&(!d.conjunction_source||(!d.reward&&!d.item_payment)))&&!tq::story_money_helper(d))||
               d.story_additions.size()!=n->more_info.size())return false;
            for(std::size_t i=0;i<n->more_info.size();++i)if(d.story_additions[i].flag!=n->more_info[i])return false;
        }else if(!n->more_info.empty())return false;
        if(d.kind==tq::Kind::story_replace){
            if(n->info.empty()||n->disable.empty()||d.give_info!=n->info||!d.replacement||
               d.replacement->flag!=n->disable||!n->action.empty())return false;
        }else if(d.kind==tq::Kind::story_disable){
            if(n->disable.empty()||d.give_info!=n->disable||!n->info.empty()||!n->action.empty())return false;
        }else if(n->info.empty()||d.give_info!=n->info||!n->disable.empty())return false;
        if(d.reward||d.item_payment){
            // Exact terminal member speech only. Never skip an intermediate
            // original action or substitute a debit for a real NPC handoff.
            const auto& action=d.reward?d.reward->action:d.item_payment->action;
            const bool helper_closing=d.reward&&tq::original_money_helper(*d.reward)&&*d.reward->stock_member_first&&pure_closing_replies(f.graph,*n);
            if(n->action!=action||(!n->next.empty()&&!helper_closing&&!(!parity->at(id)&&money_close_effect(f.graph,*n,d))))return false;
            if(d.reward&&d.reward->stock_member_first){
                if(!tq::original_money_helper(*d.reward)||*d.reward->stock_member_first!=parity->at(id))return false;
            }else if(!parity->at(id))return false;
        }else if(!n->action.empty()){
            const auto* handin=stock_shared_turnin::find(f.graph.id);
            const bool original_handoff=handin&&handin->accepts_terminal(id)&&
                ((handin->blackbox()&&!parity->at(id))||
                 (handin->member_receipt()&&parity->at(id)&&pure_closing_replies(f.graph,*n)));
            if(!original_handoff||!f.scope.managed||f.registry_source.empty()||!shared_turnin_shape(f.graph)||
               n->action!=handin->action||!tq::registry_pure_effect(d))return false;
        }
    }
    return true;
}
// Authenticated entry to the original supplied evacuation conversation
// has no member choice at all. The stock GUI automatically says both
// dummy lines. The caller must still own the exact live begin request
// and native Gate receipt before committing this one actual effect.
inline const tq::Definition* automatic_intro(const Frame& f){
    if(!f.graph.generic_npc_opening||!intro_rule(f.graph.id)||!valid(f))return nullptr;
    const auto* terminal=intro_terminal(f.graph,f.eligible);
    return terminal?&f.effects.at(terminal->id):nullptr;
}
inline const tq::Definition* automatic_evacuation(const Frame& f){
    namespace p=stock_pripyat_start;
    if(f.graph.id!=p::evacuation||!valid(f)||!f.scope.managed)return nullptr;
    for(const char* turn:{"0","1","11","101","1011"})if(!f.eligible.count(turn))return nullptr;
    for(const char* rejected:{"2","12","111"})if(f.eligible.count(rejected))return nullptr;
    const auto effect=f.effects.find("1011");
    return effect!=f.effects.end()&&effect->second.kind==tq::Kind::story&&stageable(effect->second)&&effect->second.give_info==p::ready?&effect->second:nullptr;
}
// Only the audited NPC-first graphs have an initial spoken line that
// precedes the member's first actual choice. The evacuation path's root
// is an authored dummy; never put its blank label on the wire.
inline std::optional<std::string> opening_text_key(const Frame& f){
    namespace p=stock_pripyat_start;
    if(const auto* intro=automatic_intro(f)){const auto* line=f.graph.get(intro->phrase);return line?std::optional<std::string>(line->text):std::nullopt;}
    if(!p::topic(f.graph.id)||!valid(f)||!f.scope.managed)return {};
    const auto* line=f.graph.get(f.graph.id==p::evacuation?"11":"0");
    if(!line||line->text.empty()||!f.eligible.count(line->id)||info_effect(*line)||!line->action.empty()||
       !valid_dialogue_label(line->label))return {};
    // The label in the offer graph is deliberately bounded for ordinary
    // menu lines; read the actual original localization key for the full
    // initial NPC utterance instead of reusing its short display caption.
    return line->text;
}
inline bool same(const Frame& a,const Frame& b){
    if(!valid(a)||!valid(b)||!tq::same_scope(a.scope,b.scope)||!(a.graph==b.graph)||a.journal.book.rows!=b.journal.book.rows||a.journal.roots!=b.journal.roots||
       !tq::same_visit_bags(a.bags,b.bags,a.scope)||a.eligible!=b.eligible||a.reviewed!=b.reviewed||a.info_reads!=b.info_reads||a.passive_closes!=b.passive_closes||a.resumed_gives!=b.resumed_gives||a.registry_source!=b.registry_source||!(a.farewell==b.farewell)||!(a.universal==b.universal)||!(a.inquiry==b.inquiry)||a.stock_remote_route!=b.stock_remote_route||a.zulus_after_save!=b.zulus_after_save||a.zulus_full_crew!=b.zulus_full_crew||a.npc_label!=b.npc_label||a.effects.size()!=b.effects.size())return false;
    for(const auto& [id,d]:a.effects){const auto it=b.effects.find(id);if(it==b.effects.end()||!tq::same_visit_definition(d,it->second))return false;}
    return true;
}
struct Choice{std::string id,label;};
struct Offer{std::uint64_t token{};std::vector<Choice> options;};
struct Continuation{std::uint64_t origin{};std::string selected,reply,effect;std::vector<std::string> successors;std::set<std::string> gives;bool reactive{},terminal{};};
struct Step{std::string selected,npc_reply;std::optional<Offer> next;std::optional<tq::Definition> quest;std::optional<bool> passive_close{};std::optional<Continuation> resume{};std::optional<stock_universal::Category> universal_choice{};std::optional<std::string> inquiry_choice{};bool stock_route_choice{};};
class Session final{
    using Time=tq::Clock::time_point;
    std::optional<Frame> frame_;std::vector<Frame> topics_;std::optional<Offer> offer_;std::vector<std::string> candidates_;Time until_{};
    std::uint64_t next_{};const std::thread::id thread_=std::this_thread::get_id();
    bool owner()const noexcept{return thread_==std::this_thread::get_id();}
    static bool eligible(const Frame& f,const Node& n){return f.eligible.count(n.id)!=0;}
    static bool reactive_branch(const Frame& f,const Node& member,const Node& warm,bool present){
        if(member.next.size()!=2)return false;
        for(const auto& id:member.next){const auto* reply=f.graph.get(id);if(!reply||eligible(f,*reply)!=((reply->id==warm.id)==present))return false;}
        return true;
    }
    static const Node* npc_after(const Frame& f,const Node& guest){
        const Node* reply=nullptr;
        for(const auto& id:guest.next){
            const auto* n=f.graph.get(id);
            if(!n||!eligible(f,*n))continue;
            // Do not filter an inconvenient paid, scripted or different
            // continuation out of an original eligible NPC random tie.
            if(reply&&!equivalent_npc_reply(*reply,*n))return nullptr;
            if(!reply)reply=n;
        }
        // The host gives everyone one actual eligible original utterance
        // (first in source order) when the only difference is flavor text.
        // Downstream choices/effects remain the exact same original IDs.
        return reply;
    }
    // Backward reachability for the one audited spoken hub. A return loop
    // alone does not make an option viable: seed genuine exits and grow only
    // through a currently eligible member and its actual verified NPC reply.
    // Thus eligibility does not depend on DFS order, nor recurse on a cycle.
    static bool kovalsky_viable(const Frame& f,const Node& n,std::map<std::string,bool>& memo){
        if(memo.empty()){
            const auto sides=roles(f.graph);if(!sides)return false;
            for(const auto& row:f.graph.nodes)if(sides->at(row.id))memo.emplace(row.id,false);
            for(size_t pass=0;pass<memo.size();++pass){
                bool changed=false;
                for(const auto& row:f.graph.nodes){
                    auto key=memo.find(row.id);if(key==memo.end()||key->second||!eligible(f,row))continue;
                    if(info_effect(row)){
                        const auto effect=f.effects.find(row.id);
                        if(effect==f.effects.end()||effect->second.kind!=tq::Kind::story||!stageable(effect->second))continue;
                    }
                    const Node* reply=row.next.empty()?nullptr:npc_after(f,row);
                    const bool reachable=row.next.empty()||(reply&&(reply->next.empty()||
                        std::any_of(reply->next.begin(),reply->next.end(),[&](const auto& id){return memo.at(id);})));
                    if(reachable){key->second=true;changed=true;}
                }
                if(!changed)break;
            }
        }
        const auto got=memo.find(n.id);return got!=memo.end()&&got->second;
    }
    static bool viable(const Frame& f,const Node& n,std::map<std::string,bool>& memo){
        if(f.graph.id==stock_kovalsky::topic)return kovalsky_viable(f,n,memo);
        if(shared_turnin_shape(f.graph)){
            const auto* rule=stock_shared_turnin::find(f.graph.id);const auto* reply=f.graph.get(rule->member_receipt()?"1":rule->terminal());
            if(rule->blackbox()){
                const auto* chosen=n.id=="0"?npc_after(f,n):nullptr;
                return chosen&&rule->accepts_terminal(chosen->id)&&f.effects.count(chosen->id)==1&&
                    f.eligible.count("1")!=f.eligible.count("2")&&eligible(f,n)&&f.scope.managed&&!f.registry_source.empty();
            }
            return (n.id=="0"||(rule->bundle()&&n.id=="2"))&&reply&&eligible(f,n)&&eligible(f,*reply)&&
                f.effects.count(rule->terminal())==1&&f.scope.managed&&!f.registry_source.empty()&&
                (!rule->bundle()||(eligible(f,*f.graph.get("0"))&&eligible(f,*f.graph.get("1"))&&eligible(f,*f.graph.get("2"))));
        }
        if(f.graph.id==stock_pripyat_start::evacuation&&n.text.empty())return false; // original dummy is never a click
        // valid() has proved this entire passive menu has authored exits,
        // deterministic automatic edges and no per-phrase reads/effects.
        if(has_silent_nodes(f.graph)&&f.graph.id!=stock_pripyat_start::evacuation)return !n.text.empty()&&eligible(f,n);
        auto old=memo.find(n.id);if(old!=memo.end())return old->second;
        const auto effect=f.effects.find(n.id);
        const bool reviewed_action=effect!=f.effects.end()&&
            ((effect->second.close_member_first&&n.action=="dialogs.break_dialog")||(effect->second.reward&&effect->second.reward->action==n.action)||(effect->second.item_payment&&effect->second.item_payment->action==n.action)||
             (effect->second.info_action&&effect->second.info_action->action==n.action));
        const bool passive_close=f.passive_closes.count(n.id)!=0;
        bool ok=false;if(eligible(f,n)&&(n.action.empty()||reviewed_action||passive_close)){
            if(n.next.empty())ok=!info_effect(n)||f.effects.count(n.id);
            else if(const auto* warm=reactive_member_reply(f.graph,n)){
                const auto proof=f.info_reads.find(n.info);
                if(f.scope.managed&&proof!=f.info_reads.end()){
                    if(!proof->second)ok=effect!=f.effects.end()&&stageable(effect->second)&&reactive_branch(f,n,*warm,false);
                    else if(effect==f.effects.end()&&reactive_branch(f,n,*warm,true)&&npc_after(f,n)==warm){
                        // The actual stock duplicate InfoPortion receive is
                        // a no-op, even across a later new conversation.
                        for(const auto& id:warm->next){const auto* child=f.graph.get(id);if(child&&viable(f,*child,memo)){ok=true;break;}}
                    }
                }
            }
            else if(verified_closing_replies(f.graph,n))ok=f.scope.managed&&effect!=f.effects.end()&&effect->second.kind==tq::Kind::story&&stageable(effect->second)&&npc_after(f,n);
            else if(pure_staged_replies(f.graph,n))ok=f.scope.managed&&effect!=f.effects.end()&&stageable(effect->second);
            else if(const auto* npc=npc_after(f,n)){
                const auto closing=f.effects.find(npc->id);
                const bool proven_close=closing!=f.effects.end()&&closing->second.close_member_first&&
                    !*closing->second.close_member_first&&npc->next.empty()&&npc->action=="dialogs.break_dialog";
                const bool pure_close=f.passive_closes.count(npc->id)!=0;
                const bool native_money=closing!=f.effects.end()&&closing->second.reward&&
                    tq::original_money_helper(*closing->second.reward)&&!(*closing->second.reward->stock_member_first)&&npc->next.empty()&&
                    closing->second.reward->action==npc->action;
                if(money_staged_npc_close(f.graph,*npc))ok=!info_effect(n)&&n.action.empty()&&effect==f.effects.end()&&
                    f.scope.managed&&closing!=f.effects.end()&&money_close_effect(f.graph,*npc,closing->second)&&f.passive_closes.count(npc->next.front());
                else if(pure_staged_npc(f.graph,*npc))ok=!info_effect(n)&&n.action.empty()&&effect==f.effects.end()&&
                    f.scope.managed&&closing!=f.effects.end()&&stageable(closing->second);
                else if(native_money)ok=!info_effect(n)&&n.action.empty(); // exact actual NPC's original payout, no other member mutation
                else if(!npc->action.empty()&&!proven_close&&!pure_close)ok=false; // never skip an original eligible NPC alternative
                else if(pure_close)ok=!info_effect(n)&&n.action.empty(); // no silently dropped member effect
                else if(npc->next.empty())ok=(info_effect(n)||reviewed_action)?f.effects.count(n.id)!=0:(!info_effect(*npc)||f.effects.count(npc->id));
                else for(const auto& id:npc->next){const auto* child=f.graph.get(id);if(child&&viable(f,*child,memo)){ok=true;break;}}
            }
        }
        memo.emplace(n.id,ok);return ok;
    }
    std::optional<Offer> choices(const Frame& f,const std::vector<std::string>& ids){
        if(next_==UINT64_MAX)return {};
        Offer pending{++next_,{}};std::map<std::string,bool> memo;
        for(const auto& id:ids){const auto* n=f.graph.get(id);if(n&&viable(f,*n,memo))pending.options.push_back({id,n->label});}
        if(pending.options.empty())return {};
        candidates_=ids;offer_=pending;return pending;
    }
public:
    bool active()const noexcept{return owner()&&frame_&&offer_;}
    bool expired(Time now)const noexcept{return active()&&(!tq::valid(frame_->scope)||now>=until_);}
    std::optional<Offer> offer()const {return active()?offer_:std::nullopt;}
    const Frame* frame()const noexcept{return active()?&*frame_:nullptr;}
    void clear()noexcept{if(owner()){offer_.reset();frame_.reset();topics_.clear();candidates_.clear();until_={};}}
    std::optional<Offer> begin(const Frame& f,Time now)noexcept{
        if(!owner()||active())return {};
        try{if(!valid(f)||f.graph.generic_npc_opening||!f.resumed_gives.empty()||f.universal||f.inquiry||(f.farewell&&!f.farewell->seed))return {};frame_=f;until_=now+std::chrono::seconds(20);
            // An actual NPC starter speaks original phrase zero before its
            // first authored member alternatives. Never offer an NPC line
            // as if the member had said it.
            std::optional<Offer> first;
            if(f.zulus_after_save){
                // The actual NPC reply has already requested and received
                // its common save. The *fresh* member receives only the
                // original confirmation/refusal choices, never root again.
                first=choices(f,{"11","12"});
            }else if(f.graph.id==stock_pripyat_start::evacuation){
                // EXACT original automatic start: NPC dummy root 0,
                // conditional member dummy 1, spoken NPC 11. Never make
                // the invisible lines into choices or omit their flags.
                const auto* member=npc_after(f,*f.graph.get("0"));
                const auto* npc=member&&member->id=="1"?npc_after(f,*member):nullptr;
                if(npc&&npc->id=="11")first=choices(f,npc->next);
            }else first=stock_pripyat_start::topic(f.graph.id)?choices(f,f.graph.get("0")->next):choices(f,{"0"});
            if(!first)clear();return first;
        }catch(...){clear();return {};}
    }
    bool selecting_topic()const noexcept{return active()&&!topics_.empty();}
    // Input is a valid, freshly inspected ordinary actor-start frame, not
    // an NPC starter or a post-choice continuation. A verified effect on a
    // descendant does not imply the actor can reach it from the topic root.
    static bool reachable_topic_root(const Frame& f){
        if(f.graph.generic_npc_opening)return false;
        if(f.inquiry)return stock_inquiry_frame(f);
        if(f.universal)return stock_universal_frame(f);
        const auto* entry=f.graph.get("0");std::map<std::string,bool> memo;
        return entry&&viable(f,*entry,memo);
    }
    // The host chooses no topic on the member's behalf. Options are actual
    // reachable original root labels, sorted by stock priority then stable ID.
    // The recipient only echoes the token and a row, not a local content ID.
    std::optional<Offer> begin_topics(std::vector<Frame> frames,Time now)noexcept{
        if(!owner()||active()||frames.empty()||frames.size()>topic_source_limit)return {};
        // Even a sole actor topic is selected by its original topic ID. An
        // actual NPC starter instead speaks first and offers member replies.
        if(frames.size()==1&&(stock_pripyat_start::topic(frames.front().graph.id)||frames.front().zulus_after_save))return begin(frames.front(),now);
        if(std::any_of(frames.begin(),frames.end(),[](const Frame& f){return stock_pripyat_start::topic(f.graph.id)||f.zulus_after_save;}))return {}; // native starter precedes actor topics
        try{
            std::sort(frames.begin(),frames.end(),[](const Frame& a,const Frame& b){
                return a.graph.priority!=b.graph.priority?a.graph.priority>b.graph.priority:a.graph.id<b.graph.id;});
            const auto& base=frames.front();std::set<std::string> ids,labels;Offer pending{};
            std::vector<std::size_t> admitted;
            for(std::size_t i=0;i<frames.size();++i){
                const auto& f=frames[i];
                if(!valid(f)||f.graph.generic_npc_opening||!f.resumed_gives.empty()||(f.farewell&&!f.farewell->seed)||!tq::same_scope(base.scope,f.scope)||f.npc_label!=base.npc_label||!(f.bags==base.bags)||
                   base.journal.roots!=f.journal.roots||base.journal.book.rows!=f.journal.book.rows||!ids.insert(f.graph.id).second)return {};
                if(!reachable_topic_root(f))continue;
                const auto& label=f.graph.get("0")->label;
                if(pending.options.size()>=topic_offer_limit||!labels.insert(label).second)return {};
                admitted.push_back(i);pending.options.push_back({f.graph.id,label});
            }
            if(pending.options.empty()||next_==UINT64_MAX)return {};
            // frame_ here is a scope anchor only. It never authorizes or
            // supplies the definition of a different catalogue row.
            frame_=frames[admitted.front()];topics_.reserve(admitted.size());
            for(const auto i:admitted)topics_.push_back(std::move(frames[i]));
            until_=now+std::chrono::seconds(20);
            pending.token=++next_;offer_=pending;return pending;
        }catch(...){clear();return {};}
    }
    // A continuation is produced only from an already offered original
    // choice. Re-open exactly the authored next member rows after the
    // native canonical Gate has committed and invalidated every old offer.
    std::optional<Offer> resume(const Frame& before,const Frame& fresh,const Continuation& next,Time now)noexcept{
        if(!owner()||active()||!next.origin||next.origin!=next_||next.terminal)return {};
        try{
            if(!valid(before)||!valid(fresh)||!tq::same_scope(before.scope,fresh.scope)||!(before.graph==fresh.graph)||
               before.npc_label!=fresh.npc_label||before.registry_source!=fresh.registry_source||
               fresh.resumed_gives!=next.gives)return {};
            const auto* selected=before.graph.get(next.selected);const auto* reply=before.graph.get(next.reply);
            const auto* giving=before.graph.get(next.effect);const auto effect=before.effects.find(next.effect);
            const auto parity=roles(before.graph);
            if(!selected||!reply||!giving||!parity||!parity->at(selected->id)||parity->at(reply->id)||!eligible(before,*selected)||
               effect==before.effects.end()||!stageable_effect(before.graph,*giving,effect->second)||reply->next!=next.successors)return {};
            if(!before.registry_source.empty()&&(!registry_staged_effect(before,effect->second)||
               (next.reactive&&registry_reactive_member(before.graph,*selected)!=reply)))return {};
            if(next.reactive){
                const auto absent=before.info_reads.find(selected->info);
                const auto* fresh_selected=fresh.graph.get(selected->id);const auto* fresh_reply=fresh.graph.get(reply->id);
                if(giving!=selected||reactive_member_reply(before.graph,*selected)!=reply||absent==before.info_reads.end()||absent->second||!reactive_branch(before,*selected,*reply,false)||
                   !fresh_selected||!fresh_reply||!reactive_branch(fresh,*fresh_selected,*fresh_reply,true)||npc_after(fresh,*fresh_selected)!=fresh_reply)return {};
            }else{
                if(npc_after(before,*selected)!=reply)return {};
                if(giving==selected){if(!pure_staged_replies(before.graph,*selected))return {};}
                else if(giving!=reply||info_effect(*selected)||!selected->action.empty()||before.effects.count(selected->id)||(!pure_staged_npc(before.graph,*reply)&&!money_close_effect(before.graph,*reply,effect->second)))return {};
            }
            if(before.graph.id==stock_kovalsky::topic||stock_pripyat_start::topic(before.graph.id)){
                auto expected=before.info_reads;
                if(before.graph.id==stock_kovalsky::topic)expected[stock_kovalsky::heli]=true;
                else expected[giving->info]=true;
                if(fresh.info_reads!=expected||fresh.reviewed!=before.reviewed||
                   !tq::same_visit_bags(before.bags,fresh.bags,before.scope))return {};
            }
            if(staged_faction_npc(before.graph,*giving)){
                const auto old=before.reviewed.find(giving->id),live=fresh.reviewed.find(giving->id);
                if(old==before.reviewed.end()||live==fresh.reviewed.end()||old->second!=live->second||
                   old->second.size()!=1||!old->second.front().passed)return {};
            }
            if(money_close_effect(before.graph,*giving,effect->second)){
                const auto expected=tq::projected_bags(effect->second,before.scope,before.bags);
                if(!expected||!(*expected==fresh.bags))return {}; // actual settled private wallet, never re-credit on resume
            }
            auto grants=before.resumed_gives;grants.insert(giving->info);grants.insert(giving->more_info.begin(),giving->more_info.end());
            if(grants!=next.gives)return {};
            frame_=fresh;until_=now+std::chrono::seconds(20);auto offer=choices(fresh,next.successors);if(!offer)clear();return offer;
        }catch(...){clear();return {};}
    }
    std::optional<std::string> finish_terminal(const Frame& before,const Frame& fresh,const Continuation& next)noexcept{
        if(!owner()||active()||!next.terminal||next.reactive||!next.origin||next.origin!=next_||!next.successors.empty())return {};
        try{
            const auto* member=before.graph.get(next.selected);const auto* live=fresh.graph.get(next.selected);
            const auto effect=before.effects.find(next.effect);
            if(!member||!live||next.effect!=next.selected||!verified_closing_replies(before.graph,*member)||!valid(before)||!valid(fresh)||
               !tq::same_scope(before.scope,fresh.scope)||!(before.graph==fresh.graph)||before.npc_label!=fresh.npc_label||
               before.registry_source!=fresh.registry_source||
               !eligible(before,*member)||effect==before.effects.end()||effect->second.kind!=tq::Kind::story||!stageable(effect->second)||
               next.gives!=std::set<std::string>{member->info}||fresh.resumed_gives!=next.gives||fresh.effects.count(member->id)||
               before.reviewed!=fresh.reviewed)return {};
            if(!before.registry_source.empty()&&!registry_staged_effect(before,effect->second))return {};
            if(flag_closing_rule(before.graph.id)||!before.registry_source.empty()){
                auto expected_info=before.info_reads;expected_info[member->info]=true;
                if(fresh.info_reads!=expected_info||!tq::same_visit_bags(before.bags,fresh.bags,before.scope))return {};
            }
            const auto* expected=npc_after(before,*member);const auto* reply=npc_after(fresh,*live);
            if(!expected||!reply||expected->id!=next.reply||reply->id!=next.reply||next_==UINT64_MAX)return {};
            ++next_; // this accepted terminal presentation cannot reuse its old continuation
            return reply->label; // exact current original terminal response, never a speculative one
        }catch(...){return {};}
    }
    bool current(const Frame& f,Time now)const noexcept{
        try{
            if(!active()||now>=until_)return false;
            if(same(*frame_,f))return true;
            // Stock may actually grant/update a dynamic task after our
            // committed previous phrase. Revalidate CURRENT source and the
            // exact displayed original options, never reuse an old effect.
            if(frame_->resumed_gives.empty()||f.resumed_gives!=frame_->resumed_gives||!valid(f)||
               !tq::same_scope(frame_->scope,f.scope)||!(frame_->graph==f.graph)||frame_->npc_label!=f.npc_label||
               frame_->registry_source!=f.registry_source)return false;
            std::vector<Choice> current;std::map<std::string,bool> memo;
            for(const auto& id:candidates_){const auto* n=f.graph.get(id);if(n&&viable(f,*n,memo))current.push_back({id,n->label});}
            if(current.size()!=offer_->options.size())return false;
            for(std::size_t n=0;n<current.size();++n)if(current[n].id!=offer_->options[n].id||current[n].label!=offer_->options[n].label)return false;
            return true;
        }catch(...){return false;}
    }
    std::optional<Step> choose(const Frame& f,std::uint64_t token,const std::string& id,Time now)noexcept{
        if(!active()||offer_->token!=token)return {};
        // An invalid token or unrelated selection is never consumed as a
        // different valid response; exact stale source closes the session.
        try{
            std::string chosen=id;
            if(selecting_topic()){
                if(!std::any_of(offer_->options.begin(),offer_->options.end(),[&](const Choice& c){return c.id==id;}))return {};
                const auto displayed=std::find_if(topics_.begin(),topics_.end(),[&](const Frame& old){return old.graph.id==id;});
                if(now>=until_||displayed==topics_.end()||!same(*displayed,f)){clear();return {};}
                // The topic selection is itself the original actor's root
                // phrase, not an extra invented utterance or task assignment.
                frame_=f;topics_.clear();chosen="0";offer_->options={{"0",f.graph.get("0")->label}};
            }
            if(!current(f,now)){clear();return {};}
            const auto option=std::find_if(offer_->options.begin(),offer_->options.end(),[&](const auto& c){return c.id==chosen;});
            if(option==offer_->options.end())return {};
            Step result;result.selected=option->label;offer_.reset();const auto* selected=f.graph.get(chosen);
            if(!selected){clear();return {};}
            if(f.stock_remote_route){
                if(f.graph.id==stock_route_autosave::zulus_topic&&!f.zulus_after_save){
                    if(chosen!="0"){clear();return {};}
                    result.stock_route_choice=true;clear();return result; // original choice requests NPC save, not departure
                }
                const auto* terms=shown_route_fare(f.graph);
                const std::string yes=terms?terms->choose:"11",no=terms?terms->decline:"12";
                if(chosen=="0"){
                    result.npc_reply=f.graph.get(terms?terms->offer:"1")->label;result.next=choices(f,{yes,no});
                    if(!result.next){clear();return {};}
                    frame_=f;until_=now+std::chrono::seconds(20);return result;
                }
                if(chosen==yes||chosen==no){
                    result.stock_route_choice=chosen==yes;
                    if(chosen==no&&terms&&terms->decline_reply)result.npc_reply=f.graph.get(terms->decline_reply)->label;
                    clear();return result;
                }
                clear();return {};
            }
            if(f.inquiry){
                if(chosen=="0"){
                    if(next_==UINT64_MAX){clear();return {};}
                    result.npc_reply=f.graph.get("1")->label;Offer next{++next_,{}};
                    candidates_.clear();
                    for(const auto& q:f.inquiry->questions){next.options.push_back({q.id,f.graph.get(q.id)->label});candidates_.push_back(q.id);}
                    next.options.push_back({"98",f.graph.get("98")->label});candidates_.push_back("98");
                    offer_=next;frame_=f;until_=now+std::chrono::seconds(20);result.next=std::move(next);return result;
                }
                if(chosen=="98"){clear();return result;}
                for(const auto& q:f.inquiry->questions)if(chosen==q.id){result.inquiry_choice=q.id;clear();return result;}
                clear();return {};
            }
            if(f.universal){
                const auto& u=*f.universal;
                if(chosen=="0"){
                    if(next_==UINT64_MAX){clear();return {};}
                    result.npc_reply=u.npc_label;Offer next{++next_,{}};
                    for(const auto& q:u.questions)next.options.push_back({q.id,q.label});
                    next.options.push_back({u.exit_id,u.exit_label});candidates_.clear();
                    for(const auto& q:u.questions)candidates_.push_back(q.id);candidates_.push_back(u.exit_id);
                    offer_=next;frame_=f;until_=now+std::chrono::seconds(20);result.next=std::move(next);return result;
                }
                if(chosen==u.exit_id){clear();return result;}
                for(const auto& q:u.questions)if(chosen==q.id){result.universal_choice=q.category;clear();return result;}
                clear();return {};
            }
            if(verified_closing_replies(f.graph,*selected)){
                const auto effect=f.effects.find(selected->id);const auto* reply=npc_after(f,*selected);
                if(!f.scope.managed||!f.resumed_gives.empty()||!reply||effect==f.effects.end()||effect->second.kind!=tq::Kind::story||!stageable(effect->second)){clear();return {};}
                result.quest=effect->second;result.resume=Continuation{token,selected->id,reply->id,selected->id,{}, {selected->info},false,true};clear();return result;
            }
            if(const auto* warm=reactive_member_reply(f.graph,*selected)){
                const auto effect=f.effects.find(selected->id);const auto absent=f.info_reads.find(selected->info);
                if(!f.scope.managed||absent==f.info_reads.end()){clear();return {};}
                if(absent->second){
                    if(effect!=f.effects.end()||!reactive_branch(f,*selected,*warm,true)||npc_after(f,*selected)!=warm){clear();return {};}
                    result.npc_reply=warm->label;result.next=choices(f,warm->next);if(!result.next){clear();return {};}
                    frame_=f;until_=now+std::chrono::seconds(20);return result; // no second original info write
                }
                if(effect==f.effects.end()||!stageable(effect->second)||!reactive_branch(f,*selected,*warm,false)){clear();return {};}
                auto gives=f.resumed_gives;gives.insert(selected->info);
                // The NPC line is deliberately left unset until its actual
                // fresh original post-write eligibility has been proved.
                result.quest=effect->second;result.resume=Continuation{token,selected->id,warm->id,selected->id,warm->next,std::move(gives),true};
                clear();return result;
            }
            const Node* terminal=selected;
            if(!selected->next.empty()){
                const auto* response=npc_after(f,*selected);if(!response){clear();return {};}
                result.npc_reply=response->label;terminal=response;
            }
            if(terminal->next.empty()){
                const auto spoken=f.effects.find(selected->id),response=f.effects.find(terminal->id);
                if(spoken!=f.effects.end()&&response!=f.effects.end()&&spoken!=response){clear();return {};}
                const auto closing=f.passive_closes.find(terminal->id);
                if(closing!=f.passive_closes.end()){
                    // Exactly one reviewed no-effect close on the original
                    // terminal utterance. Do not lose a member-side effect.
                    if(spoken!=f.effects.end()||response!=f.effects.end()||
                       (selected!=terminal&&(info_effect(*selected)||!selected->action.empty()))){clear();return {};}
                    result.passive_close=closing->second;
                }else if(spoken!=f.effects.end())result.quest=spoken->second;
                else if(response!=f.effects.end())result.quest=response->second;
                else if(info_effect(*selected)||!selected->action.empty()||info_effect(*terminal)||!terminal->action.empty()){clear();return {};}
                clear();return result;
            }
            if(info_effect(*selected)||info_effect(*terminal)){
                // The offered player line and the unique actual eligible
                // NPC answer may supply exactly ONE reviewed pure give.
                // Never combine two actions or hide a different NPC branch.
                const bool member_gives=info_effect(*selected);
                if(member_gives?(info_effect(*terminal)||!pure_staged_replies(f.graph,*selected)):
                    (!selected->action.empty()||f.effects.count(selected->id)||(!pure_staged_npc(f.graph,*terminal)&&!money_staged_npc_close(f.graph,*terminal)))){clear();return {};}
                const auto* giving=member_gives?selected:terminal;
                const auto intermediate=f.effects.find(giving->id);
                if(intermediate==f.effects.end()||!f.scope.managed||!stageable_effect(f.graph,*giving,intermediate->second)){clear();return {};}
                auto gives=f.resumed_gives;gives.insert(giving->info);gives.insert(giving->more_info.begin(),giving->more_info.end());
                result.quest=intermediate->second;result.resume=Continuation{token,selected->id,terminal->id,giving->id,terminal->next,std::move(gives)};
                clear();return result;
            }
            // Only unique, previously verified NPC reply; only original next
            // actor nodes may be selected in the following generation.
            const auto* successors=&terminal->next;
            if(has_silent_nodes(f.graph)){
                const auto* first=f.graph.get(successors->front());
                if(first&&first->text.empty()){
                    // Both real stock silent lines were source-checked, with
                    // exactly one possible automatic route. Never emit text
                    // or issue an input token for either invisible line.
                    const auto* silent_reply=f.graph.get(first->next.front());
                    if(!silent_reply||!silent_reply->text.empty()){clear();return {};}
                    successors=&silent_reply->next;
                }
            }
            result.next=choices(f,*successors);if(!result.next){clear();return {};}
            // Keep the latest accepted native owner-frame snapshot. The
            // terminal definition always comes from the actual fresh f.
            frame_=f;
            until_=now+std::chrono::seconds(20);return result;
        }catch(...){clear();return {};}
    }
};
}
