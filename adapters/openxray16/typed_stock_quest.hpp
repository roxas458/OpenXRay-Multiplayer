#pragma once
#include "stock_shared_turnin_rules.hpp"
#include "stock_quest_witness.hpp"
#include "oxrmp/script_dialogue_person.hpp"
#include "stock_dialogue_money_rules.hpp"
#include "managed_sleep_story.hpp"
#include "managed_supply_debit.hpp"
#include "managed_world_drop.hpp"
#include "oxrmp/local_lifetime.hpp"
#include "oxrmp/personal_profile.hpp"
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <set>
#include <thread>
namespace oxrmp::typed_stock_quest {
// No wire IDs or script functions. A future host adapter fills this ONLY from
// actual loaded static stock dialogue/info/task definitions, never a packet.
enum class Kind{grant,finish,fail,progress,story,story_disable,story_replace,story_sequence};
inline constexpr bool story_only(Kind kind)noexcept{return kind==Kind::story||kind==Kind::story_disable||kind==Kind::story_replace||kind==Kind::story_sequence;}
constexpr std::size_t story_give_limit=4;
inline constexpr bool flag_only(Kind kind)noexcept{return kind==Kind::progress||story_only(kind);}
// The stock CheckInfo predicate is an AND. Keep the loaded order of
// additional conditions and the actual held subset, independently of the
// one original selected info effect. A dormant root has >=1 missing flag.
struct CompletionWitness{
    std::vector<std::string> additional{},held{};
    bool operator==(const CompletionWitness& b)const{return additional==b.additional&&held==b.held;}
};
constexpr std::size_t completion_limit=4;
// Native root's two original ordered terminal action lists. Only the
// selected branch's pure absent flags are actually applied by stock code.
// Keep the full loaded list, including any dormant opposite-branch outputs.
inline constexpr std::size_t task_signal_limit=4;
struct TaskSignals{
    std::string complete{},fail{};
    std::vector<std::string> complete_additional{},fail_additional{};
    bool operator==(const TaskSignals& b)const{return std::tie(complete,fail,complete_additional,fail_additional)==
        std::tie(b.complete,b.fail,b.complete_additional,b.fail_additional);}
};
// Exact host-native dormant sibling. No task names, flags or rows from a peer.
struct Sibling {
    JournalKey key;std::string complete_info,fail_info{};CompletionWitness completion{},failure{};
    TaskSignals signals{};
    bool operator==(const Sibling& b)const{return key==b.key&&complete_info==b.complete_info&&fail_info==b.fail_info&&completion==b.completion&&failure==b.failure&&signals==b.signals;}
};
constexpr std::size_t sibling_limit=64;
// Real native active roots whose stock Lua/timer predicates must be left
// to the ordinary Level::UpdateTasks owner frame. No authored condition
// or actual reward is inferred from these observer-only identities.
struct PassiveObjective {
    const void* native{};std::uint32_t index{},state{},type{};
    std::array<std::uint64_t,4> times{};
    std::array<std::vector<std::string>,8> source{}; // actual native flags + registered script names
    std::array<std::size_t,4> counts{};std::array<const void*,4> storage{};
    const void* marker{};std::uint16_t map_object{};bool marker_enabled{};
    std::array<std::string,7> presentation{}; // exact local raw title/description/map/article/icon names
    bool operator==(const PassiveObjective& b)const{return std::tie(native,index,state,type,times,source,counts,storage,marker,map_object,marker_enabled,presentation)==
        std::tie(b.native,b.index,b.state,b.type,b.times,b.source,b.counts,b.storage,b.marker,b.map_object,b.marker_enabled,b.presentation);}
};
struct PassiveRoot {
    JournalKey key;const void* task{};std::string id;std::uint32_t priority{},active{};bool read{};
    std::vector<PassiveObjective> objectives;
    bool operator==(const PassiveRoot& b)const{return std::tie(key,task,id,priority,active,read,objectives)==std::tie(b.key,b.task,b.id,b.priority,b.active,b.read,b.objectives);}
};
// Exact original terminal member-spoken money effect. Mint for a completed
// task, finite NPC reward or finite player payment. Source/destination are
// part of the one-shot original definition; never take a peer amount.
struct MintReward {
    std::string action;std::uint32_t amount{};bool from_contact{},to_contact{};
    std::optional<bool> stock_member_first{}; // actual stock relocation helper permits either original speaker
    bool operator==(const MintReward& b)const{return std::tie(action,amount,from_contact,to_contact,stock_member_first)==std::tie(b.action,b.amount,b.from_contact,b.to_contact,b.stock_member_first);}
};
// Only the original direct member->NPC handoff of six ordinary supplies. The exact native
// private unit is selected by the owner, never by a packet or guessed section.
// Retain its real birth through the stock adoption and ordinary NPC receipt.
inline bool handoff_supply(personal::Kind kind)noexcept{return managed_supply::world_drop::reviewed_handoff(kind);}
inline bool unique_handoff_supply(const personal::State& state,personal::Kind kind)noexcept{
    // The existing stock NPC receipt provider has been reviewed for the
    // passive hand only. Active PM custody can witness info/money, but no
    // original NPC handoff may consume or move a supply in this state yet.
    if(state.hand||!handoff_supply(kind))return false;
    unsigned count=0;for(const auto& item:state.items)if(item.kind==kind)count+=item.count;
    return count==1;
}
struct ItemPayment{
    std::string action;managed_supply::debit::Plan plan;const void* npc_entity{};
    bool operator==(const ItemPayment& b)const{return action==b.action&&npc_entity==b.npc_entity&&managed_supply::debit::same(plan,b.plan);}
};
// Original script-only info action: exactly one native give_info_portion
// call, separately identified from an XML <give_info>. The reviewed local
// literal must match the canonical transition; never inject it into the graph.
// A terminal direct (not returned) call may precede just one actual credit
// or conserved NPC fee from the exact same original callback, proven by
// the existing money gate.
struct InfoAction{
    std::string action,info;bool returned{},disable{};
    bool operator==(const InfoAction& b)const{return std::tie(action,info,returned,disable)==std::tie(b.action,b.info,b.returned,b.disable);}
};
// Exact root task icon is presentation, not an action or a network asset.
// Stock stores atlas x/y plus width/height, including the resolved texture
// file for a named UITextureMaster alias. Keep both local source and result.
struct TaskIcon{
    std::string source,texture;
    std::array<float,4> rect{};
    bool operator==(const TaskIcon& b)const{return source==b.source&&texture==b.texture&&rect==b.rect;}
};
inline bool texture_id(std::string_view s){
    if(s.empty()||s.size()>128)return false;
    for(char c:s)if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_'||c=='-'||c=='.'||c=='/'||c=='\\'))return false;
    return true;
}
inline bool valid(const TaskIcon& icon){
    if(!texture_id(icon.source)||!texture_id(icon.texture))return false;
    for(float v:icon.rect)if(!std::isfinite(v)||v<0.f||v>32768.f)return false;
    return icon.rect[2]>0.f&&icon.rect[3]>0.f;
}
// Source of an original already-created root map location. This is native
// task metadata, not a guest-selected marker, target or independent map.
struct TaskMapSource{
    std::string type,story_name,hint;
    bool default_enabled{};
    bool operator==(const TaskMapSource& b)const{return std::tie(type,story_name,hint,default_enabled)==std::tie(b.type,b.story_name,b.hint,b.default_enabled);}
};
struct TaskMap{
    TaskMapSource source;
    std::uint32_t story{};std::uint16_t object{};
    const void* entity{};const void* marker{};const void* manager{};const void* rows{};
    bool operator==(const TaskMap& b)const{return std::tie(source,story,object,entity,marker,manager,rows)==std::tie(b.source,b.story,b.object,b.entity,b.marker,b.manager,b.rows);}
};
// Exact original grant factory witness (not a marker yet). All addresses
// are current local source cookies and never serialized. A real new TaskMap
// can only be obtained by the original stock constructor's postcondition.
struct TaskMapGrant{
    TaskMapSource source;
    std::uint32_t story{};std::uint16_t object{};
    const void* entity{};const void* factory{};const void* factory_entity{};const void* manager{};const void* rows{};
    const void* spot_xml{};const void* spot_node{};
    const void* enum_vm{};const void* enum_class{};const void* enum_meta{};const void* enum_index{};
    unsigned groups{},visuals{};
    // Per stock level/mini/complex group: spot, pointer, active border,
    // inactive border. All paths and installed XML nodes must match the
    // real factory layout, even if its native location type name differs.
    std::array<std::string,12> references{};
    std::array<const void*,12> reference_nodes{};
    std::string factory_type;const void* factory_spot_node{};std::uint16_t factory_object=UINT16_MAX;
    std::array<const void*,6> factory_parts{}; // actual native spot/pointer widgets, never copied
    std::string source_hint,factory_hint;
    bool source_store{},source_no_offline{},factory_store{},factory_no_offline{};
    bool operator==(const TaskMapGrant& b)const{return std::tie(source,story,object,entity,factory,factory_entity,manager,rows,spot_xml,spot_node,enum_vm,enum_class,enum_meta,enum_index,groups,visuals,references,reference_nodes,factory_type,factory_spot_node,factory_object,factory_parts,source_hint,factory_hint,source_store,source_no_offline,factory_store,factory_no_offline)==std::tie(b.source,b.story,b.object,b.entity,b.factory,b.factory_entity,b.manager,b.rows,b.spot_xml,b.spot_node,b.enum_vm,b.enum_class,b.enum_meta,b.enum_index,b.groups,b.visuals,b.references,b.reference_nodes,b.factory_type,b.factory_spot_node,b.factory_object,b.factory_parts,b.source_hint,b.factory_hint,b.source_store,b.source_no_offline,b.factory_store,b.factory_no_offline);}
};
// Original already-loaded pure InfoPortion with no native task grant,
// scripts, disabled info or articles. DialogNames are passive stock
// catalogue unlocks; keep exact source cookies and ordered literals.
struct StoryInfo{
    const void* indexed{};const void* data{};std::vector<std::string> unlocks;
    // CoP accepts an original symbolic flag even when its installed
    // InfoPortion catalogue has no row. Keep a real absence witness and
    // the actual loaded empty native data, not a fictional XML cookie.
    const void* catalogue{};std::size_t catalogue_count{};
    bool symbolic()const noexcept{return !indexed&&catalogue&&catalogue_count;}
    bool operator==(const StoryInfo& b)const{return std::tie(indexed,data,unlocks,catalogue,catalogue_count)==std::tie(b.indexed,b.data,b.unlocks,b.catalogue,b.catalogue_count);}
};
// Exact secondary source of the original ordered XML give/disable pair.
struct StoryRemoval{
    std::string flag;StoryInfo source;
    bool operator==(const StoryRemoval& b)const{return flag==b.flag&&source==b.source;}
};
struct StoryAddition{
    std::string flag;StoryInfo source;
    bool operator==(const StoryAddition& b)const{return flag==b.flag&&source==b.source;}
};
struct Definition{
    Kind kind{};std::string dialogue,phrase,give_info,task,complete_info,label;
    std::vector<std::string> have,lacks;
    std::optional<JournalKey> root; // exact active root for completion/failure
    // Host-only raw source fingerprint: exact phrase/caption/task title,
    // objective text, priority and passive dialogue catalogue unlocks.
    // Never serialized as guest-controlled task identifiers.
    std::vector<std::string> source_identity;
    std::vector<Sibling> siblings{};
    std::optional<MintReward> reward{};
    std::optional<ItemPayment> item_payment{};
    std::optional<InfoAction> info_action{};
    std::string fail_info{}; // actual optional first flag of stock failure conjunction
    CompletionWitness completion{};
    std::optional<TaskIcon> icon{};
    std::optional<TaskMap> map{};
    std::optional<TaskMapGrant> map_grant{};
    CompletionWitness failure{}; // optional bounded failure AND; same stock CheckInfo semantics
    std::optional<StoryInfo> story_info{};
    std::optional<StoryRemoval> replacement{};
    // Only a non-grant stock task selected by the real symbolic original
    // action. Pure story actions retain this same witness in story_info.
    std::optional<StoryInfo> symbolic_effect{};
    TaskSignals signals{};
    std::optional<StoryInfo> outcome_source{}; // actual selected stock terminal output only
    std::vector<StoryAddition> story_additions{}; // exact original ordered remaining XML gives
    // Actual pure source of the first XML give when two or more conditions
    // belong to one selected original native AND root (not a story-only list).
    std::optional<StoryInfo> conjunction_source{};
    std::vector<StoryAddition> outcome_additions{}; // actual remaining stock terminal outputs in loaded order
    // Original XML gives BEFORE the one task-bearing final InfoPortion.
    // Every prefix flag is independently pure and cannot affect any task.
    std::vector<StoryAddition> grant_prefix{};
    std::optional<bool> close_member_first{}; // actual terminal stock close after the XML give; false = NPC first
    // When present, do not classify any opaque stock task as a typed
    // terminal reward. The actual original pure InfoPortion is committed
    // once and the stock game subsequently evaluates its real tasks.
    std::optional<std::vector<PassiveRoot>> passive_roots{};
};
// Do not open the general transaction Gate on registry-only identities.
// These closed original flags may let the real opaque stock task manager
// complete an exact already-active original inquiry on a later update. No
// guessed task definition, early SetTaskState, reward or guest Lua action.
inline bool registry_flag_effect(script_dialogue::Person p,const Definition& d){
    namespace r=script_dialogue;
    const auto* rule=r::commit_rule(p,d.dialogue);
    return rule&&d.kind==Kind::story&&d.phrase==rule->phrase&&
        d.give_info==rule->flag&&d.have.empty()&&d.lacks.empty()&&!d.root&&d.task.empty()&&
        d.complete_info.empty()&&d.fail_info.empty()&&d.story_info&&d.story_info->unlocks.empty()&&
        !d.reward&&!d.item_payment&&!d.info_action&&!d.icon&&!d.map&&!d.map_grant&&!d.replacement&&!d.symbolic_effect&&
        !d.outcome_source&&!d.conjunction_source&&d.story_additions.empty()&&d.outcome_additions.empty()&&d.grant_prefix.empty()&&
        !d.close_member_first&&d.passive_roots&&
        std::count_if(d.passive_roots->begin(),d.passive_roots->end(),[&](const auto& root){return root.id==rule->task;})==1;
}
// Source-derived registry effects share the same exact native pure flag
// transaction. Source identity, graph and selected ordinal are additionally
// required and re-read in the registry provider immediately before mutation.
inline bool registry_pure_effect(const Definition& d){
    return d.kind==Kind::story&&!d.root&&d.task.empty()&&d.complete_info.empty()&&d.fail_info.empty()&&
        d.story_info&&d.story_info->unlocks.empty()&&d.passive_roots&&
        !d.reward&&!d.item_payment&&!d.info_action&&!d.icon&&!d.map&&!d.map_grant&&!d.replacement&&!d.symbolic_effect&&
        !d.outcome_source&&!d.conjunction_source&&d.story_additions.empty()&&d.outcome_additions.empty()&&d.grant_prefix.empty()&&
        !d.close_member_first;
}
// Only a real original constant positive relocation to actor zero is
// adapted to the requesting member's independent finite wallet. The
// native provider independently compares the whole original wrapper and
// dependencies; this structural predicate never authorizes a Lua call.
inline bool registry_cash_credit(const Definition& d){
    if(!d.reward||!d.reward->stock_member_first||d.reward->from_contact||d.reward->to_contact||
       (d.kind!=Kind::story&&d.kind!=Kind::story_sequence)||d.close_member_first)return false;
    const auto* rule=stock_dialogue_money::find(d.reward->action);
    return rule&&!rule->payment&&rule->amount==d.reward->amount;
}
// First exact script-registered finite NPC payment. Unlike a credit,
// this retains both actual native wallets and must conserve both totals.
inline bool registry_cash_payment(const Definition& d){
    if(!d.reward||!d.reward->stock_member_first||!*d.reward->stock_member_first||d.reward->from_contact||!d.reward->to_contact||
       d.kind!=Kind::story||d.close_member_first||d.dialogue!="jup_a10_stalker_vano_outfit_money_yes"||
       d.phrase!="11"||d.give_info!="jup_a10_stalker_vano_get_money"||
       d.reward->action!="dialogs_jupiter.jup_a10_actor_give_outfit_money")return false;
    const auto* rule=stock_dialogue_money::find(d.reward->action);
    return rule&&rule->payment&&rule->amount==d.reward->amount;
}
// A wholly source-derived original XML give list, or give-list
// followed by its one original disable_info, uses the exact same
// native ordered info transaction as the numeric-story lane. No task,
// arbitrary action, unlock payload, or symbolic task grant. An exact native
// credit, named finite-NPC payment or terminal stock close may
// follow the complete checked give-list, with exact mounted graph evidence.
inline bool registry_source_effect(const Definition& d){
    if(registry_pure_effect(d))return true;
    const bool wallet=registry_cash_credit(d)||registry_cash_payment(d);
    if(!story_only(d.kind)||(d.kind==Kind::story&&!d.close_member_first&&!wallet)||d.root||!d.task.empty()||!d.complete_info.empty()||!d.fail_info.empty()||
       !d.story_info||!d.story_info->unlocks.empty()||!d.passive_roots||
       (d.reward&&!wallet)||d.item_payment||d.info_action||d.icon||d.map||d.map_grant||d.symbolic_effect||
       d.outcome_source||d.conjunction_source||!d.outcome_additions.empty()||!d.grant_prefix.empty()||
       (d.close_member_first&&d.kind==Kind::story_disable))return false;
    if((d.kind==Kind::story_replace)!=bool(d.replacement)||
       (d.replacement&&!d.replacement->source.unlocks.empty())||
       (d.kind==Kind::story_sequence&&d.story_additions.empty())||
       (d.kind==Kind::story_disable&&!d.story_additions.empty()))return false;
    return std::all_of(d.story_additions.begin(),d.story_additions.end(),
        [](const auto& addition){return addition.source.unlocks.empty();});
}
inline bool registry_effect_allowed(script_dialogue::Person p,const Definition& d){
    if(p==script_dialogue::Person::none)return false;
    if(script_dialogue::commit_rule(p,d.dialogue))return registry_flag_effect(p,d);
    return registry_source_effect(d);
}
inline const std::string& selected_signal(const Definition& d){
    static const std::string empty;
    return d.kind==Kind::finish?d.signals.complete:d.kind==Kind::fail?d.signals.fail:empty;
}
inline const std::vector<std::string>& selected_signal_additions(const Definition& d){
    static const std::vector<std::string> empty;
    return d.kind==Kind::finish?d.signals.complete_additional:d.kind==Kind::fail?d.signals.fail_additional:empty;
}
inline std::size_t outcome_count(const Definition& d)noexcept{return d.outcome_source?1+d.outcome_additions.size():0;}
inline bool info_receipt_required(const Definition& d)noexcept{return flag_only(d.kind)||bool(d.outcome_source)||bool(d.conjunction_source)||!d.grant_prefix.empty();}
inline bool id(std::string_view s){if(s.empty()||s.size()>128)return false;for(char c:s)if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_'||c=='-'||c=='.'||c==':'))return false;return true;}
inline bool valid(const StoryInfo& info){
    if(!info.data||info.indexed==info.data||info.unlocks.size()>32)return false;
    if(info.symbolic())return info.catalogue!=info.data&&info.catalogue_count<=8192&&info.unlocks.empty();
    if(!info.indexed||info.catalogue||info.catalogue_count)return false;
    std::set<std::string> unique;
    for(const auto& name:info.unlocks)if(!id(name)||!unique.insert(name).second)return false;
    return true;
}
inline bool valid(const TaskMapSource& source){
    if(!id(source.type)||!id(source.story_name)||source.hint.size()>journal_description_max)return false;
    for(const unsigned char c:source.hint)if(c<32u||c==127u)return false;
    return true;
}
inline bool valid(const TaskMap& map){
    return valid(map.source)&&map.story!=UINT32_MAX&&map.object&&map.object!=UINT16_MAX&&map.entity&&map.marker&&map.manager&&map.rows&&
        map.entity!=map.marker&&map.entity!=map.manager&&map.marker!=map.manager&&map.rows!=map.marker&&map.rows!=map.entity;
}
inline bool valid(const TaskMapGrant& grant){
    if(!valid(grant.source)||grant.story==UINT32_MAX||!grant.object||grant.object==UINT16_MAX||!grant.entity||!grant.factory||!grant.factory_entity||
       !grant.manager||!grant.rows||!grant.spot_xml||!grant.spot_node||!grant.enum_vm||!grant.enum_class||!grant.enum_meta||!grant.enum_index||
       grant.factory==grant.entity||grant.factory==grant.factory_entity||grant.factory==grant.manager||grant.factory==grant.rows||
       !id(grant.factory_type)||grant.factory_type.find(':')!=std::string::npos||grant.source.type.find(':')!=std::string::npos||!grant.factory_spot_node||grant.factory_object==UINT16_MAX||
       (grant.factory_type==grant.source.type)!=(grant.factory_spot_node==grant.spot_node)||!grant.visuals||(grant.groups&~7u)||(grant.visuals&~grant.groups))return false;
    const auto hint=[](std::string_view value){
        if(value.size()>journal_description_max)return false;
        for(const unsigned char c:value)if(c<32u||c==127u)return false;
        return true;
    };
    if(!hint(grant.source_hint)||!hint(grant.factory_hint))return false;
    std::set<const void*> parts;
    for(std::size_t group=0;group<3;++group){
        const bool present=(grant.groups&(1u<<group))!=0;
        const bool visual=(grant.visuals&(1u<<group))!=0;
        for(std::size_t slot=0;slot<4;++slot){
            const auto i=group*4+slot;const bool reference=!grant.references[i].empty();
            if(reference!=bool(grant.reference_nodes[i])||(reference&&(!present||!id(grant.references[i]))))return false;
            if(!slot&&reference!=visual)return false;
            if(slot==2&&present&&!reference)return false; // original default/explicit active border
            if(slot<2){
                const auto* part=grant.factory_parts[group*2+slot];
                if(bool(part)!=reference||(part&&!parts.insert(part).second))return false;
            }
        }
    }
    return true;
}
inline bool map_source_matches(const std::optional<TaskMapSource>& source,const std::optional<TaskMap>& map,const std::optional<TaskMapGrant>& grant={}){
    if(map&&grant)return false;
    if(!source)return !map&&!grant;
    return map?(valid(*map)&&map->source==*source):(grant&&valid(*grant)&&grant->source==*source);
}
inline bool completion_has(const std::string& primary,const CompletionWitness& c,const std::string& flag){
    return primary==flag||std::find(c.additional.begin(),c.additional.end(),flag)!=c.additional.end();
}
inline bool completion_valid(const std::string& primary,const CompletionWitness& c){
    if(!id(primary)||c.additional.size()>=completion_limit||c.held.size()>c.additional.size())return false;
    std::set<std::string> unique{primary};std::vector<std::string> ordered;
    if(std::find(c.held.begin(),c.held.end(),primary)!=c.held.end())ordered.push_back(primary);
    for(const auto& flag:c.additional){
        if(!id(flag)||!unique.insert(flag).second)return false;
        if(std::find(c.held.begin(),c.held.end(),flag)!=c.held.end())ordered.push_back(flag);
    }
    return ordered==c.held;
}
inline bool completion_last_missing(const std::string& primary,const CompletionWitness& c,const std::string& flag){
    return completion_valid(primary,c)&&c.held.size()==c.additional.size()&&completion_has(primary,c,flag)&&
           std::find(c.held.begin(),c.held.end(),flag)==c.held.end();
}
// A genuine earlier condition of the stock AND must have been absent,
// and at least one other required condition must remain absent after it.
inline bool completion_partial_missing(const std::string& primary,const CompletionWitness& c,const std::string& flag){
    return completion_valid(primary,c)&&c.held.size()<c.additional.size()&&completion_has(primary,c,flag)&&
        std::find(c.held.begin(),c.held.end(),flag)==c.held.end();
}
inline bool completion_overlaps(const std::string& a,const CompletionWitness& aw,const std::string& b,const CompletionWitness& bw){
    if(completion_has(b,bw,a))return true;
    for(const auto& flag:aw.additional)if(completion_has(b,bw,flag))return true;
    return false;
}
// The stock failure list is also AND, but an empty list is FALSE
// (CheckInfo starts res=false). An absent primary may not hide flags.
inline bool failure_valid(const std::string& primary,const CompletionWitness& c){
    return primary.empty()?(c.additional.empty()&&c.held.empty()):completion_valid(primary,c);
}
inline bool failure_has(const std::string& primary,const CompletionWitness& c,const std::string& flag){
    return !primary.empty()&&completion_has(primary,c,flag);
}
inline bool failure_last_missing(const std::string& primary,const CompletionWitness& c,const std::string& flag){
    return !primary.empty()&&completion_last_missing(primary,c,flag);
}
inline bool failure_partial_missing(const std::string& primary,const CompletionWitness& c,const std::string& flag){
    return !primary.empty()&&completion_partial_missing(primary,c,flag);
}
inline bool failure_overlaps(const std::string& failure,const CompletionWitness& fw,const std::string& other,const CompletionWitness& ow){
    return !failure.empty()&&!other.empty()&&completion_overlaps(failure,fw,other,ow);
}
inline bool task_signals_have(const TaskSignals& s,const std::string& flag){
    return s.complete==flag||s.fail==flag||std::find(s.complete_additional.begin(),s.complete_additional.end(),flag)!=s.complete_additional.end()||
        std::find(s.fail_additional.begin(),s.fail_additional.end(),flag)!=s.fail_additional.end();
}
inline bool valid_task_signals(const TaskSignals& signals,const std::string& complete,const CompletionWitness& completion,
                               const std::string& failure,const CompletionWitness& fail){
    const auto valid_list=[&](const std::string& first,const std::vector<std::string>& additional){
        if(first.empty())return additional.empty();
        if(additional.size()>=task_signal_limit)return false;
        std::set<std::string> seen;
        const auto pure_reference=[&](const std::string& flag){return id(flag)&&seen.insert(flag).second&&
            !completion_has(complete,completion,flag)&&!failure_has(failure,fail,flag);};
        return pure_reference(first)&&std::all_of(additional.begin(),additional.end(),pure_reference);
    };
    return valid_list(signals.complete,signals.complete_additional)&&valid_list(signals.fail,signals.fail_additional);
}
// Exactly one original conjunction may receive the whole group. Its
// previously held subset is immutable; only the supplied missing members
// count. true = all missing members, false = genuine earlier progress.
inline std::optional<bool> group_missing(const std::string& primary,const CompletionWitness& c,
                                        const std::string& first,const std::vector<StoryAddition>& additional){
    if(primary.empty()||!completion_valid(primary,c)||additional.empty()||additional.size()>=story_give_limit)return {};
    const auto missing=[&](const std::string& flag){
        return completion_has(primary,c,flag)&&std::find(c.held.begin(),c.held.end(),flag)==c.held.end();
    };
    if(!missing(first))return {};
    std::set<std::string> seen{first};
    for(const auto& item:additional)if(!missing(item.flag)||!seen.insert(item.flag).second)return {};
    if(c.held.size()+1+additional.size()>1+c.additional.size())return {};
    return c.held.size()+1+additional.size()==1+c.additional.size();
}
inline std::optional<Kind> group_result(const Definition& d){
    const auto complete=group_missing(d.complete_info,d.completion,d.give_info,d.story_additions);
    const auto failure=group_missing(d.fail_info,d.failure,d.give_info,d.story_additions);
    if(bool(complete)==bool(failure))return {}; // not one and only one native predicate
    if(complete)return *complete?Kind::finish:Kind::progress;
    return *failure?Kind::fail:Kind::progress;
}
inline bool original_money_helper(const MintReward& r){
    const auto* rule=r.stock_member_first?stock_dialogue_money::find(r.action):nullptr;
    return rule&&rule->amount==r.amount&&rule->payment==r.to_contact&&!r.from_contact;
}
inline bool story_money_helper(const Definition& d){
    return (d.kind==Kind::story||d.kind==Kind::story_sequence)&&d.reward&&original_money_helper(*d.reward)&&
        !d.info_action&&!d.item_payment&&!d.close_member_first&&!d.replacement;
}
inline bool valid(const Definition& d){
    if(!id(d.dialogue)||!id(d.phrase)||!id(d.give_info)||managed_sleep_story::reserved(d.give_info)||d.have.size()+d.lacks.size()>32||d.source_identity.size()<5||d.source_identity.size()>37||!valid_dialogue_label(d.label,dialogue_label_max))return false;
    const bool story=story_only(d.kind),disable=d.kind==Kind::story_disable,replace=d.kind==Kind::story_replace,sequence=d.kind==Kind::story_sequence;
    const bool compound=bool(d.conjunction_source),group=sequence||compound||(replace&&!d.story_additions.empty());
    // A terminal stock close may follow a complete independently proved
    // XML give list (+ optional pure removal), never a payment or other
    // action. The existing group/prefix/receipt requirements below still
    // apply; no extra or reordered flags can hide inside the close.
    if(d.close_member_first&&(d.reward||d.item_payment||d.info_action||disable))return false;
    if(bool(d.replacement)!=replace||group!=!d.story_additions.empty()||d.story_additions.size()>=story_give_limit||d.outcome_additions.size()>=task_signal_limit||d.grant_prefix.size()>=story_give_limit||
       (compound&&(story||d.kind==Kind::grant||d.symbolic_effect||(d.item_payment&&d.kind!=Kind::finish)||
         (d.reward&&(d.kind!=Kind::finish||d.reward->to_contact))||!valid(*d.conjunction_source))))return false;
    if(group){
        const auto& primary=compound?d.conjunction_source:d.story_info;
        if(!primary||!valid(*primary)||d.info_action)return false;
        std::set<std::string> flags{d.give_info};std::set<const void*> data{primary->data},indices;
        if(primary->indexed)indices.insert(primary->indexed);
        for(const auto& addition:d.story_additions)
            if(!id(addition.flag)||managed_sleep_story::reserved(addition.flag)||!valid(addition.source)||!flags.insert(addition.flag).second||
               !data.insert(addition.source.data).second||(addition.source.indexed&&!indices.insert(addition.source.indexed).second)||
               std::find(d.have.begin(),d.have.end(),addition.flag)!=d.have.end()||
               (replace&&(addition.flag==d.replacement->flag||addition.source.data==d.replacement->source.data||
                  (addition.source.indexed&&addition.source.indexed==d.replacement->source.indexed))))return false;
        if(d.outcome_source&&(!data.insert(d.outcome_source->data).second||
           (d.outcome_source->indexed&&!indices.insert(d.outcome_source->indexed).second)))return false;
        for(const auto& addition:d.outcome_additions)
            if(!data.insert(addition.source.data).second||(addition.source.indexed&&!indices.insert(addition.source.indexed).second))return false;
    }
    if(!d.grant_prefix.empty()){
        // Exactly one stock task-bearing grant at the END of the original
        // list. All earlier entries are pure absent narrative sources; no
        // new/old objective or future terminal output may depend on them.
        if(d.kind!=Kind::grant||group||d.reward||d.item_payment||d.info_action||d.story_info||d.symbolic_effect||d.outcome_source)return false;
        std::set<std::string> flags{d.give_info};std::set<const void*> data,indices;
        for(const auto& addition:d.grant_prefix)
            if(!id(addition.flag)||managed_sleep_story::reserved(addition.flag)||!valid(addition.source)||!flags.insert(addition.flag).second||
               !data.insert(addition.source.data).second||(addition.source.indexed&&!indices.insert(addition.source.indexed).second)||
               completion_has(d.complete_info,d.completion,addition.flag)||failure_has(d.fail_info,d.failure,addition.flag)||
               task_signals_have(d.signals,addition.flag)||std::find(d.have.begin(),d.have.end(),addition.flag)!=d.have.end())return false;
    }
    if(replace&&(!d.story_info||!id(d.replacement->flag)||managed_sleep_story::reserved(d.replacement->flag)||d.replacement->flag==d.give_info||
        !valid(d.replacement->source)||(d.replacement->source.indexed&&d.replacement->source.indexed==d.story_info->indexed)||
        d.replacement->source.data==d.story_info->data||d.info_action))return false;
    if(d.symbolic_effect&&(story||d.kind==Kind::grant||!d.symbolic_effect->symbolic()||!valid(*d.symbolic_effect)))return false;
    const auto& signal=selected_signal(d);
    if(bool(d.outcome_source)!=!signal.empty()||
       (d.outcome_source&&(!valid(*d.outcome_source)||managed_sleep_story::reserved(signal)||(d.item_payment&&d.kind!=Kind::finish)||signal==d.give_info||
        std::find(d.have.begin(),d.have.end(),signal)!=d.have.end())))return false;
    if(selected_signal_additions(d).size()!=d.outcome_additions.size()||
       !valid_task_signals(d.signals,d.complete_info,d.completion,d.fail_info,d.failure)||task_signals_have(d.signals,d.give_info))return false;
    if(d.outcome_source){
        std::set<const void*> data{d.outcome_source->data},indices;
        if(d.outcome_source->indexed)indices.insert(d.outcome_source->indexed);
        if(d.symbolic_effect&&(!data.insert(d.symbolic_effect->data).second||
           (d.symbolic_effect->indexed&&!indices.insert(d.symbolic_effect->indexed).second)))return false;
        for(std::size_t i=0;i<d.outcome_additions.size();++i){
            const auto& addition=d.outcome_additions[i];
            if(addition.flag!=selected_signal_additions(d)[i]||managed_sleep_story::reserved(addition.flag)||
               !valid(addition.source)||!data.insert(addition.source.data).second||
               (addition.source.indexed&&!indices.insert(addition.source.indexed).second)||
               std::find(d.have.begin(),d.have.end(),addition.flag)!=d.have.end())return false;
        }
    }
    if(story){
        // No made-up task ID, root, completion predicate, or payout for
        // a real pure original narrative flag.
        if(!d.story_info||!valid(*d.story_info)||!d.task.empty()||d.root||!d.complete_info.empty()||!d.fail_info.empty()||!d.signals.complete.empty()||!d.signals.fail.empty()||
           !failure_valid("",d.completion)||!failure_valid("",d.failure)||d.icon||d.map||d.map_grant||(d.reward&&!story_money_helper(d))||d.item_payment||
           d.source_identity.size()<5+d.story_info->unlocks.size()||d.source_identity[2]!=(disable?"pure_original_info_disable":replace?"pure_original_info_replace":sequence?"pure_original_info_sequence":"pure_original_info")||
           d.source_identity[3]!=d.give_info||d.source_identity[4]!="0"||
           !std::equal(d.story_info->unlocks.begin(),d.story_info->unlocks.end(),d.source_identity.begin()+5))return false;
    }else if(d.story_info||!id(d.task)||!completion_valid(d.complete_info,d.completion)||!failure_valid(d.fail_info,d.failure)||
       failure_overlaps(d.fail_info,d.failure,d.complete_info,d.completion))return false;
    if(d.icon&&!valid(*d.icon))return false;
    // Already-created marker and one original new factory proof are
    // disjoint. Only the exact stock constructor can establish a grant.
    if(d.map&&(d.kind==Kind::grant||!valid(*d.map)||d.map_grant))return false;
    if(d.map_grant&&(d.kind!=Kind::grant||!valid(*d.map_grant)||d.map))return false;
    if(d.kind==Kind::fail&&(d.reward||d.item_payment))return false; // no reward/fee on a rejected failure recipe
    if(d.kind==Kind::progress&&(d.reward||d.item_payment))return false; // no unreviewed payment for a nonterminal step
    for(const auto& field:d.source_identity)if(field.size()>journal_description_max)return false;
    std::set<std::string> seen;
    for(const auto& row:d.have)if(!id(row)||(!disable&&row==d.give_info)||!seen.insert(row).second)return false;
    for(const auto& row:d.lacks)if(!id(row)||(disable&&row==d.give_info)||(replace&&row==d.replacement->flag)||!seen.insert(row).second)return false;
    if(d.siblings.size()>sibling_limit)return false;
    if(d.passive_roots){
        if(!story||!d.siblings.empty()||(d.reward&&!story_money_helper(d))||d.item_payment||d.passive_roots->size()>sibling_limit)return false;
        const JournalKey* prior=nullptr;std::size_t total=0;
        for(const auto& row:*d.passive_roots){
            if(!row.task||!id(row.id)||row.key.task!=journal_capture::content(row.id.c_str())||row.key.occurrence||
               (prior&&!(*prior<row.key))||row.objectives.empty()||row.active>=row.objectives.size()||row.objectives.size()>journal_rows_max-total)return false;
            total+=row.objectives.size();prior=&row.key;
            for(std::size_t i=0;i<row.objectives.size();++i){const auto& obj=row.objectives[i];
                if(!obj.native||obj.index!=i)return false;
                for(const auto& list:obj.source){if(list.size()>64)return false;for(const auto& item:list)if(item.empty()||item.size()>512)return false;}
                for(std::size_t n=0;n<obj.counts.size();++n)if(obj.counts[n]>64||(obj.counts[n]&&!obj.storage[n]))return false;
                for(const auto& item:obj.presentation)if(item.size()>1024)return false;
            }
        }
    }
    if(d.reward&&((d.reward->stock_member_first&&!original_money_helper(*d.reward))||
                  (d.kind!=Kind::finish&&!d.reward->to_contact&&!story_money_helper(d))||(d.reward->from_contact&&d.reward->to_contact)||
                  !id(d.reward->action)||!d.reward->amount||d.reward->amount>20000u))return false;
    if(d.info_action&&(d.item_payment||!id(d.info_action->action)||d.info_action->info!=d.give_info||d.info_action->disable!=disable||
       (d.reward&&(d.info_action->returned||(!d.reward->to_contact&&d.kind!=Kind::finish)||d.reward->action!=d.info_action->action))))return false;
    if(d.item_payment){const auto& p=*d.item_payment;
        if((d.reward&&(d.kind!=Kind::finish||d.reward->to_contact||d.reward->action!=p.action))||
           !id(p.action)||!p.npc_entity||!handoff_supply(p.plan.kind)||p.plan.count!=1||
           !unique_handoff_supply(p.plan.before,p.plan.kind)||!managed_supply::debit::valid(p.plan)||p.npc_entity==p.plan.units.front().entity)return false;
    }
    const JournalKey* prior=nullptr;
    for(const auto& sibling:d.siblings){
        if(!sibling.key.task||sibling.key.occurrence||(prior&&!(*prior<sibling.key))||!completion_valid(sibling.complete_info,sibling.completion)||
           !failure_valid(sibling.fail_info,sibling.failure)||!valid_task_signals(sibling.signals,sibling.complete_info,sibling.completion,sibling.fail_info,sibling.failure)||
           (!signal.empty()&&(completion_has(sibling.complete_info,sibling.completion,signal)||failure_has(sibling.fail_info,sibling.failure,signal)))||
           completion_has(sibling.complete_info,sibling.completion,d.give_info)||failure_has(sibling.fail_info,sibling.failure,d.give_info)||
           (replace&&(completion_has(sibling.complete_info,sibling.completion,d.replacement->flag)||
                     failure_has(sibling.fail_info,sibling.failure,d.replacement->flag)))||
           completion_overlaps(sibling.complete_info,sibling.completion,d.complete_info,d.completion)||
           failure_overlaps(d.fail_info,d.failure,sibling.complete_info,sibling.completion)||
           failure_overlaps(sibling.fail_info,sibling.failure,sibling.complete_info,sibling.completion)||
           failure_overlaps(sibling.fail_info,sibling.failure,d.complete_info,d.completion)||
           failure_overlaps(sibling.fail_info,sibling.failure,d.fail_info,d.failure)||
           sibling.key.task==journal_capture::content(d.task.c_str()))return false;
        for(const auto* additions:{&d.story_additions,&d.outcome_additions,&d.grant_prefix})for(const auto& addition:*additions)
            if(completion_has(sibling.complete_info,sibling.completion,addition.flag)||failure_has(sibling.fail_info,sibling.failure,addition.flag))return false;
        for(const auto& addition:d.grant_prefix)if(task_signals_have(sibling.signals,addition.flag))return false;
        prior=&sibling.key;
    }
    if(story)return true;
    if(d.kind==Kind::grant)return !d.root&&!completion_has(d.complete_info,d.completion,d.give_info)&&!failure_has(d.fail_info,d.failure,d.give_info);
    if(!d.root||d.root->task!=journal_capture::content(d.task.c_str())||d.root->occurrence)return false;
    if(d.conjunction_source)return group_result(d)==std::optional<Kind>(d.kind);
    if(d.kind==Kind::finish)return completion_last_missing(d.complete_info,d.completion,d.give_info);
    if(d.kind==Kind::progress)return completion_partial_missing(d.complete_info,d.completion,d.give_info)||
        failure_partial_missing(d.fail_info,d.failure,d.give_info);
    return d.kind==Kind::fail&&failure_last_missing(d.fail_info,d.failure,d.give_info);
}
inline bool same_definition(const Definition& a,const Definition& b){return a.close_member_first==b.close_member_first&&a.passive_roots==b.passive_roots&&std::tie(a.kind,a.dialogue,a.phrase,a.give_info,a.task,a.complete_info,a.label,a.have,a.lacks,a.root,a.source_identity,a.siblings,a.reward,a.item_payment,a.info_action,a.fail_info,a.completion,a.icon,a.map,a.map_grant,a.failure,a.story_info,a.replacement,a.symbolic_effect,a.signals,a.outcome_source,a.story_additions,a.conjunction_source,a.outcome_additions,a.grant_prefix)==std::tie(b.kind,b.dialogue,b.phrase,b.give_info,b.task,b.complete_info,b.label,b.have,b.lacks,b.root,b.source_identity,b.siblings,b.reward,b.item_payment,b.info_action,b.fail_info,b.completion,b.icon,b.map,b.map_grant,b.failure,b.story_info,b.replacement,b.symbolic_effect,b.signals,b.outcome_source,b.story_additions,b.conjunction_source,b.outcome_additions,b.grant_prefix);}
// Verify actual canonical info readback after the sole original mutation.
// A completion must satisfy the entire conjunction; every still-dormant
// unrelated condition (and the failure flag) must be exactly unchanged.
template<class Known>bool terminal_info_readback(const Definition& d,Known&& known,bool outcome_applied=true){
    if(!valid(d)||bool(known(d.give_info))==(d.kind==Kind::story_disable)||(d.replacement&&known(d.replacement->flag))||
       (d.outcome_source&&bool(known(selected_signal(d)))!=outcome_applied))return false;
    for(const auto* additions:{&d.story_additions,&d.grant_prefix})for(const auto& addition:*additions)if(!known(addition.flag))return false;
    for(const auto& addition:d.outcome_additions)if(bool(known(addition.flag))!=outcome_applied)return false;
    auto matches=[&](const std::string& primary,const CompletionWitness& c,bool all,const std::string* added=nullptr){
        const auto already_added=[&](const std::string& flag){
            return added&&(*added==flag||(d.conjunction_source&&std::any_of(d.story_additions.begin(),d.story_additions.end(),
                [&](const StoryAddition& item){return item.flag==flag;})));
        };
        auto present=[&](const std::string& flag){return all||already_added(flag)||std::find(c.held.begin(),c.held.end(),flag)!=c.held.end();};
        if(known(primary)!=present(primary))return false;
        for(const auto& flag:c.additional)if(known(flag)!=present(flag))return false;
        return true;
    };
    if(!story_only(d.kind)&&(!matches(d.complete_info,d.completion,d.kind==Kind::finish,d.kind==Kind::progress?&d.give_info:nullptr)||
       (!d.fail_info.empty()&&!matches(d.fail_info,d.failure,d.kind==Kind::fail,d.kind==Kind::progress?&d.give_info:nullptr))))return false;
    for(const auto& sibling:d.siblings)if(!matches(sibling.complete_info,sibling.completion,false)||
       (!sibling.fail_info.empty()&&!matches(sibling.fail_info,sibling.failure,false)))return false;
    return true;
}
// A progress receipt has no new journal row or terminal state. Its real
// proof is the complete canonical known-info registry and exact one-flag
// delta, not the mere fact that the journal remains unchanged.
inline bool progress_before(const Definition& d,const std::set<std::string>& known){
    const bool disable=d.kind==Kind::story_disable;
    // Replacement first appends a genuine stock row, then removes the old.
    if(!info_receipt_required(d)||!valid(d)||known.size()>(disable?8192u:8191u-d.story_additions.size()-outcome_count(d)-d.grant_prefix.size())||bool(known.count(d.give_info))!=disable||
       (d.replacement&&!known.count(d.replacement->flag))||(d.outcome_source&&known.count(selected_signal(d))))return false;
    for(const auto* additions:{&d.story_additions,&d.outcome_additions,&d.grant_prefix})for(const auto& addition:*additions)if(known.count(addition.flag))return false;
    for(const auto& flag:d.have)if(!known.count(flag))return false;
    for(const auto& flag:d.lacks)if(known.count(flag))return false;
    const auto held=[&](const std::string& primary,const CompletionWitness& c){
        const auto agrees=[&](const std::string& flag){return bool(known.count(flag))==
            (std::find(c.held.begin(),c.held.end(),flag)!=c.held.end());};
        return agrees(primary)&&std::all_of(c.additional.begin(),c.additional.end(),agrees);
    };
    if(!story_only(d.kind)&&(!held(d.complete_info,d.completion)||(!d.fail_info.empty()&&!held(d.fail_info,d.failure))))return false;
    for(const auto& sibling:d.siblings)if(!held(sibling.complete_info,sibling.completion)||
        (!sibling.fail_info.empty()&&!held(sibling.fail_info,sibling.failure)))return false;
    return true;
}
inline bool progress_delta(const Definition& d,const std::set<std::string>& before,const std::set<std::string>& after){
    if(!progress_before(d,before))return false;
    if(!d.grant_prefix.empty()){
        if(after.size()!=before.size()+1+d.grant_prefix.size()||!after.count(d.give_info)||
           !std::includes(after.begin(),after.end(),before.begin(),before.end()))return false;
    }else if(d.conjunction_source){
        if(after.size()!=before.size()+1+d.story_additions.size()+outcome_count(d)||!after.count(d.give_info)||
           !std::includes(after.begin(),after.end(),before.begin(),before.end()))return false;
    }else if(d.kind==Kind::story_sequence){
        if(after.size()!=before.size()+1+d.story_additions.size()||!after.count(d.give_info)||
           !std::includes(after.begin(),after.end(),before.begin(),before.end()))return false;
    }else if(d.outcome_source){
        if(after.size()!=before.size()+1+outcome_count(d)||before.count(selected_signal(d))||!after.count(d.give_info)||!after.count(selected_signal(d))||
           !std::includes(after.begin(),after.end(),before.begin(),before.end()))return false;
    }else if(d.kind==Kind::story_replace){
        if(after.size()!=before.size()+d.story_additions.size()||!after.count(d.give_info)||!before.count(d.replacement->flag)||after.count(d.replacement->flag))return false;
        for(const auto& flag:before)if(flag!=d.replacement->flag&&!after.count(flag))return false;
    }else if(d.kind==Kind::story_disable){
        if(after.size()+1!=before.size()||after.count(d.give_info)||
           !std::includes(before.begin(),before.end(),after.begin(),after.end()))return false;
    }else if(after.size()!=before.size()+1||!after.count(d.give_info)||
       !std::includes(after.begin(),after.end(),before.begin(),before.end()))return false;
    return terminal_info_readback(d,[&](const std::string& flag){return bool(after.count(flag));});
}
inline bool compatible(const Definition& d,const stock_quest::View& v){
    if(!valid(d)||!v.valid())return false;
    if(d.passive_roots){
        std::size_t count=0;
        for(const auto& row:v.book.rows)if(!row.objective&&row.phase==QuestPhase::active){
            const auto found=std::lower_bound(d.passive_roots->begin(),d.passive_roots->end(),row.key,
                [](const PassiveRoot& s,const JournalKey& k){return s.key<k;});
            const auto native=v.roots.find(row.key);
            if(found==d.passive_roots->end()||found->key!=row.key||native==v.roots.end()||native->second!=found->task)return false;
            const auto objectives=std::count_if(v.book.rows.begin(),v.book.rows.end(),[&](const JournalRow& obj){return obj.key==row.key;});
            if(std::size_t(objectives)!=found->objectives.size())return false;
            ++count;
        }
        return count==d.passive_roots->size();
    }
    std::size_t active_siblings=0,matched=0;const auto hash=journal_capture::content(d.task.c_str());
    for(const auto& row:v.book.rows){
        if(row.key.task==hash){
            // The static InfoPortion grant uses the stock default
            // bCheckExisting=true; a past native instance still forbids
            // that grant. For an already-active repeatable task selected by
            // its exact receive key, preserve every distinct terminal
            // historical instance instead of treating its name as an alias.
            if(d.kind==Kind::grant)return false;
            if(row.key!=*d.root){if(row.phase==QuestPhase::active)return false;continue;}
            if(row.objective||row.phase!=QuestPhase::active)return false;
            ++matched;
        }else if(!row.objective&&row.phase==QuestPhase::active){
            const auto it=std::lower_bound(d.siblings.begin(),d.siblings.end(),row.key,
                [](const Sibling& s,const JournalKey& k){return s.key<k;});
            if(it==d.siblings.end()||it->key!=row.key)return false;
            ++active_siblings;
        }
    }
    return active_siblings==d.siblings.size()&&matched==((d.kind==Kind::grant||story_only(d.kind))?0u:1u);
}
inline bool same_row_except_selected(const JournalRow& a,const JournalRow& b){return std::tie(a.key,a.objective,a.phase,a.title,a.description)==std::tie(b.key,b.objective,b.phase,b.title,b.description);}
inline bool transition(const Definition& d,const stock_quest::View& before,const stock_quest::View& after){
    if(!compatible(d,before)||!after.valid()||!(before.context==after.context))return false;
    // A nonterminal native flag may never create/finish/fail an objective
    // or change another root. Real effect is sealed by Gate's info receipt.
    if(flag_only(d.kind))return before.roots==after.roots&&before.book.rows==after.book.rows;
    const bool grant=d.kind==Kind::grant;const auto delta=grant?1u:0u;
    const auto terminal=d.kind==Kind::fail?QuestPhase::failed:QuestPhase::completed;
    if(after.roots.size()!=before.roots.size()+delta||after.book.rows.size()!=before.book.rows.size()+delta)return false;
    for(const auto& pair:before.roots){auto it=after.roots.find(pair.first);if(it==after.roots.end()||it->second!=pair.second)return false;}
    unsigned changed=0;const auto hash=journal_capture::content(d.task.c_str());
    for(const auto& row:after.book.rows){
        auto old=std::find_if(before.book.rows.begin(),before.book.rows.end(),[&](const auto& r){return r.key==row.key&&r.objective==row.objective;});
        if(old==before.book.rows.end()){if(!grant||row.objective||row.key.task!=hash||row.key.occurrence||row.phase!=QuestPhase::active)return false;++changed;continue;}
        if(!grant&&row.key==*d.root&&!row.objective){if(old->phase!=QuestPhase::active||row.phase!=terminal||old->title!=row.title||old->description!=row.description)return false;++changed;continue;}
        // Preserve the full historical rows (even local selection) of this
        // repeated native ID. They never become a second reward source.
        if(!grant&&row.key.task==hash&&row.key!=*d.root&&!(*old==row))return false;
        if(!same_row_except_selected(*old,row))return false;
    }
    return changed==1;
}
struct ManagedVisit{std::uint64_t birth{},grant{},role{};const void* row{};
    bool operator==(const ManagedVisit& v)const{return std::tie(birth,grant,role,row)==std::tie(v.birth,v.grant,v.role,v.row);}};
struct Scope{stock_quest::Context context;std::uint64_t peer{};std::uint16_t actor{};std::uint32_t client{};std::uint16_t npc{};std::uint32_t story{};std::uint64_t agent{};personal::Guid member{};lifetime::Mark lease,actor_life,scene_life,owner_life;const void* contact{};const void* actor_object{};const void* native_owner{};std::optional<ManagedVisit> managed{};script_dialogue::Person script=script_dialogue::Person::none;std::uint64_t registry_identity{};};
inline bool valid(const Scope& s){return (!s.managed||(s.managed->birth&&s.managed->grant&&s.managed->role&&s.managed->row))&&s.context.valid()&&s.peer>1&&s.actor&&s.actor!=UINT16_MAX&&s.client&&s.npc&&s.npc!=UINT16_MAX&&s.npc!=s.actor&&script_dialogue::valid(s.story,s.script)&&(script_dialogue::is_generic(s.script)==bool(s.registry_identity))&&(s.script==script_dialogue::Person::none||s.managed)&&s.agent&&s.member!=personal::Guid{}&&s.lease.alive()&&s.actor_life.alive()&&s.scene_life.alive()&&s.owner_life.alive()&&s.contact&&s.actor_object&&s.native_owner&&s.contact!=s.actor_object&&s.actor_object!=s.context.actor&&s.native_owner!=s.actor_object&&s.native_owner!=s.context.actor&&!s.lease.same(s.actor_life)&&!s.lease.same(s.scene_life)&&!s.lease.same(s.owner_life)&&!s.actor_life.same(s.scene_life)&&!s.actor_life.same(s.owner_life)&&!s.scene_life.same(s.owner_life);}
inline bool same_scope(const Scope& a,const Scope& b){return valid(a)&&valid(b)&&a.context==b.context&&a.managed==b.managed&&a.script==b.script&&a.registry_identity==b.registry_identity&&std::tie(a.peer,a.actor,a.client,a.npc,a.story,a.agent,a.member,a.contact,a.actor_object,a.native_owner)==std::tie(b.peer,b.actor,b.client,b.npc,b.story,b.agent,b.member,b.contact,b.actor_object,b.native_owner)&&a.lease.same(b.lease)&&a.actor_life.same(b.actor_life)&&a.scene_life.same(b.scene_life)&&a.owner_life.same(b.owner_life);}
struct Item{std::uint16_t id{};const void* object{};float condition{};bool operator==(const Item& o)const{return std::tie(id,object,condition)==std::tie(o.id,o.object,o.condition);}};
struct Bag{
    const void* inventory{};std::uint16_t actor{};std::uint32_t money{},modify_frame{};std::vector<Item> items;
    // Absent means personal custody is unknown. A present empty, matched
    // native snapshot is the only evidence for a negative item predicate.
    std::optional<personal::State> custody{};
    // Owner-local exact snapshot provenance. A read-only native Handoff
    // alone is never a physical delivery provider. A separately proven
    // quiescent wallet and independently retained original native handoff
    // each authorize only their exact stock-derived effect. None of these
    // flags is decoded from a player input.
    bool read_only_custody{},wallet_settlement{},handoff_settlement{};
    bool operator==(const Bag& b)const{return std::tie(inventory,actor,money,modify_frame,items,custody,read_only_custody,wallet_settlement,handoff_settlement)==std::tie(b.inventory,b.actor,b.money,b.modify_frame,b.items,b.custody,b.read_only_custody,b.wallet_settlement,b.handoff_settlement);}
};
inline bool verified_supply_bag(const Bag& b){
    // Full native custody already audited CActor/CSE child identity and
    // actual ownership. Reuse the durable managed state contract, including
    // its exact passive or active PM slot and cartridge-counted ammo box.
    // A native sample must prove that slot; the value predicate alone is
    // never an equipment grant.
    return b.custody&&(b.read_only_custody?pending_inventory::managed_checkpoint_state(*b.custody):pending_inventory::managed_state(*b.custody))&&b.custody->money&&*b.custody->money==b.money&&
        pending_inventory::managed_carry_units(*b.custody)==b.items.size();
}
inline std::optional<std::set<personal::Kind>> verified_supply_kinds(const Bag& b){
    if(!verified_supply_bag(b))return {};
    std::set<personal::Kind> out;
    // Gear remains in the exact Bag and stale-choice witness, but the
    // existing closed supply selector set alone participates in predicates.
    for(const auto& item:b.custody->items)if(managed_supply::debit::supply(item.kind))out.insert(item.kind);
    return out;
}
// A finite native wallet reading is separate evidence from the bag's
// displayed money value. Unknown custody, unknown finite status, or a stale
// mismatch is not a negative answer and must never unlock a paid branch.
inline std::optional<bool> verified_money_at_least(const Bag& bag,std::optional<std::uint32_t> wallet,std::uint32_t threshold){
    if(!threshold||threshold>20000u||!wallet||!verified_supply_bag(bag)||*wallet!=bag.money)return {};
    return *wallet>=threshold;
}
struct NpcBalance {
    std::uint16_t native_id{};std::uint32_t story{};std::uint64_t agent{};const void* object{};const void* entity{};std::uint32_t money{};
    bool operator==(const NpcBalance& b)const{return std::tie(native_id,story,agent,object,entity,money)==std::tie(b.native_id,b.story,b.agent,b.object,b.entity,b.money);}
};
struct BagStamp{Bag guest,host;std::optional<NpcBalance> counterparty{};
    bool operator==(const BagStamp& b)const{return guest==b.guest&&host==b.host&&counterparty==b.counterparty;}};

// The named original Vano route can carry an exact verified native
// finite counterparty stamp. All other script-registered contacts remain
// outside the debit provider, and numeric story contacts are unchanged.
inline bool registry_counterparty(const Scope& s,const BagStamp& b){
    return !b.counterparty||(s.script==script_dialogue::Person::vano&&s.story==UINT32_MAX&&
        s.registry_identity==0&&s.managed.has_value());
}
inline bool valid(const BagStamp& b,const Scope& s){
    if(!b.guest.inventory||!b.host.inventory||b.guest.inventory==b.host.inventory||b.guest.actor!=s.actor||b.host.actor||b.guest.items.size()>512||b.host.items.size()>512)return false;
    if(b.host.custody||b.host.read_only_custody||b.host.wallet_settlement||b.host.handoff_settlement||(b.guest.read_only_custody&&!b.guest.custody)||
       (b.guest.wallet_settlement&&(!b.guest.read_only_custody||!b.guest.custody))||
       (b.guest.handoff_settlement&&(!b.guest.read_only_custody||!b.guest.wallet_settlement||!b.guest.custody||
                                    !pending_inventory::managed_state(*b.guest.custody)))||
       (b.guest.custody&&(!s.managed||!verified_supply_bag(b.guest))))return false;
    if(b.counterparty){
        const auto& npc=*b.counterparty;
        if(!s.managed||npc.native_id!=s.npc||npc.story!=s.story||npc.agent!=s.agent||npc.object!=s.contact||!npc.entity||
           npc.entity==npc.object||npc.entity==s.actor_object||npc.entity==s.native_owner||npc.entity==s.context.actor)return false;
    }
    std::set<std::uint16_t> ids;std::set<const void*> objects;
    for(const auto* bag:{&b.guest,&b.host}){std::uint16_t last=0;for(const auto& i:bag->items){if(!i.id||i.id==UINT16_MAX||i.id<=last||i.id==s.actor||!i.object||!std::isfinite(i.condition)||i.condition<0||i.condition>1||!ids.insert(i.id).second||!objects.insert(i.object).second)return false;last=i.id;}}
    return true;
}
// Two disjoint projections: physical NPC delivery (wallet unchanged), then
// one original credit. Never overwrite the paid wallet with the debit plan.
inline std::optional<BagStamp> projected_item_delivery(const Definition& d,const Scope& s,const BagStamp& before){
    if(!valid(d)||!d.item_payment||!valid(before,s)||(before.guest.read_only_custody&&!before.guest.handoff_settlement))return {};
    const auto& p=*d.item_payment;const auto& unit=p.plan.units.front();
    if(!s.managed||!verified_supply_bag(before.guest)||!before.guest.custody||!(*before.guest.custody==p.plan.before)||
       p.npc_entity==s.contact||p.npc_entity==s.actor_object||p.npc_entity==s.native_owner||
       (d.reward&&((d.reward->from_contact&&!before.counterparty)||
                   (before.counterparty&&before.counterparty->entity!=p.npc_entity))))return {};
    auto after=before;
    const auto found=std::find_if(after.guest.items.begin(),after.guest.items.end(),[&](const Item& i){return i.id==unit.native&&i.object==unit.object;});
    if(found==after.guest.items.end())return {};
    after.guest.items.erase(found);after.guest.custody=p.plan.after;
    return valid(after,s)?std::optional<BagStamp>(std::move(after)):std::nullopt;
}
inline std::optional<BagStamp> projected_reward(const MintReward& reward,const Scope& s,const BagStamp& before){
    if(!valid(before,s)||(before.guest.read_only_custody&&!before.guest.wallet_settlement)||
       !s.managed||!verified_supply_bag(before.guest)||!reward.amount||reward.amount>20000u||
       (reward.from_contact&&reward.to_contact))return {};
    auto after=before;const auto amount=reward.amount;
    if(reward.to_contact){
        if(!after.counterparty||before.guest.money<amount||amount>UINT32_MAX-after.counterparty->money)return {};
        after.guest.money-=amount;after.counterparty->money+=amount;
    }else{
        if(amount>UINT32_MAX-before.guest.money)return {};
        after.guest.money+=amount;
        if(reward.from_contact){
            if(!after.counterparty||after.counterparty->money<amount)return {};
            after.counterparty->money-=amount;
        }
    }
    after.guest.custody->money=after.guest.money;
    return valid(after,s)?std::optional<BagStamp>(std::move(after)):std::nullopt;
}
inline std::optional<BagStamp> projected_bags(const Definition& d,const Scope& s,const BagStamp& before){
    if(!valid(d)||!valid(before,s))return {};
    auto after=d.item_payment?projected_item_delivery(d,s,before):std::optional<BagStamp>(before);
    if(!after)return {};
    return d.reward?projected_reward(*d.reward,s,*after):after;
}
// The exact native provider must prove stock NPC parent, inventory and ALife
// custody before producing this local receipt. No item or NPC selector comes
// from the network. A debit or a public world-drop appearance is NOT this.
struct Delivery{
    std::uint16_t item{},npc{};const void* item_entity{};const void* npc_object{};const void* npc_entity{};
    lifetime::Mark birth,bag;std::uint64_t serial{};personal::Kind kind=personal::Kind::medkit;
};
inline bool matches_delivery(const ItemPayment& p,const Scope& s,const Delivery& x){
    if(!managed_supply::debit::valid(p.plan)||!unique_handoff_supply(p.plan.before,p.plan.kind)||p.plan.count!=1||!x.serial||x.kind!=p.plan.kind)return false;
    const auto& item=p.plan.units.front();return x.item==item.native&&x.item_entity==item.entity&&x.birth.same(item.birth)&&
        x.bag.same(p.plan.owner)&&x.npc==s.npc&&x.npc_object==s.contact&&x.npc_entity==p.npc_entity;
}
// Two actual native host-owner frames can see different condition words
// while a guest reads an original dialogue or waits for stock NPC take.
// These clocks are not part of any supported typed dialogue predicate.
// Never let this cross-frame comparison authorize an unknown/new provider,
// different asset, equipped slot, item wear, currency or dead actor.
inline bool same_visit_assets(const personal::State& a,const personal::State& b,bool read_only=false){
    const bool known=read_only?(pending_inventory::managed_checkpoint_state(a)&&pending_inventory::managed_checkpoint_state(b)):
        (pending_inventory::managed_state(a)&&pending_inventory::managed_state(b));
    return known&&a.native_worn==b.native_worn&&
        a.items==b.items&&a.money==b.money&&a.hand==b.hand&&a.outfit==b.outfit&&a.detector==b.detector&&
        a.wounds.has_value()==b.wounds.has_value()&&a.metabolism.has_value()==b.metabolism.has_value()&&
        a.psy_health_bits.has_value()==b.psy_health_bits.has_value()&&a.survival==b.survival;
}
inline bool copy_visit_conditions(personal::State& expected,const personal::State& actual){
    if(!same_visit_assets(expected,actual))return false;
    expected.health=actual.health;expected.wounds=actual.wounds;
    expected.metabolism=actual.metabolism;expected.psy_health_bits=actual.psy_health_bits;
    return true;
}
inline bool same_visit_definition(const Definition& a,const Definition& b){
    if(same_definition(a,b))return true;
    // The full two-time debit plans must be independently genuine. Copy
    // ONLY the later condition words into an ephemeral comparison of the
    // older definition. Never use the rebased copy to execute a debit.
    if(!a.item_payment||!b.item_payment)return false;
    const auto& old=a.item_payment->plan;const auto& fresh=b.item_payment->plan;
    if(!managed_supply::debit::valid(old)||!managed_supply::debit::valid(fresh)||
       !same_visit_assets(old.before,fresh.before)||!same_visit_assets(old.after,fresh.after))return false;
    auto rebased=a;auto& plan=rebased.item_payment->plan;
    return copy_visit_conditions(plan.before,fresh.before)&&copy_visit_conditions(plan.after,fresh.after)&&
        same_definition(rebased,b); // exact original metadata, unit births, tickets, direction and amount
}
inline bool same_visit_bags(const BagStamp& a,const BagStamp& b,const Scope& s){
    if(!valid(a,s)||!valid(b,s))return false;
    if(a==b)return true;
    return s.managed&&a.host==b.host&&a.counterparty==b.counterparty&&
        a.guest.inventory==b.guest.inventory&&a.guest.actor==b.guest.actor&&a.guest.money==b.guest.money&&
        a.guest.modify_frame==b.guest.modify_frame&&a.guest.items==b.guest.items&&
        a.guest.read_only_custody==b.guest.read_only_custody&&a.guest.wallet_settlement==b.guest.wallet_settlement&&
        a.guest.handoff_settlement==b.guest.handoff_settlement&&a.guest.custody&&b.guest.custody&&
        same_visit_assets(*a.guest.custody,*b.guest.custody,a.guest.read_only_custody);
}
inline bool delivered_bags(const Definition& d,const Scope& s,const BagStamp& before,const BagStamp& current){
    auto expected=projected_item_delivery(d,s,before);
    if(!d.item_payment||!expected||!valid(current,s)||!current.guest.custody||!current.guest.custody->health)return false;
    // Actual native CInventory::ModifyFrame and independently sampled
    // living condition may advance during the physical NPC delivery.
    // Require identical non-condition assets and known provider layout.
    // Gate then stores the FULL latest native custody and uses exact bit
    // equality, not this cross-frame predicate, for reward and finish.
    expected->guest.modify_frame=current.guest.modify_frame;
    return same_visit_bags(*expected,current,s);
}
struct Snapshot{Scope scope;Definition definition;stock_quest::View journal;BagStamp bags;};
inline bool valid(const Snapshot& s){return (s.scope.script==script_dialogue::Person::none||(registry_effect_allowed(s.scope.script,s.definition)&&registry_counterparty(s.scope,s.bags)&&
    (!registry_cash_payment(s.definition)||(s.scope.script==script_dialogue::Person::vano&&s.bags.counterparty))&&s.bags.guest.custody&&s.bags.guest.read_only_custody))&&valid(s.scope)&&s.scope.context==s.journal.context&&compatible(s.definition,s.journal)&&projected_bags(s.definition,s.scope,s.bags).has_value();}
inline bool same_snapshot(const Snapshot& a,const Snapshot& b){return valid(a)&&valid(b)&&same_scope(a.scope,b.scope)&&same_definition(a.definition,b.definition)&&a.journal.roots==b.journal.roots&&a.journal.book.rows==b.journal.book.rows&&a.bags==b.bags;}
using Clock=std::chrono::steady_clock;
inline constexpr auto handoff_timeout=std::chrono::seconds(12); // stock appearance (8s) + exact NPC take
struct Offer{std::uint64_t token{};Kind kind{};std::string label;};
class Gate final{
    struct Pending{std::uint64_t token;Clock::time_point expires;Snapshot before;bool reward_claimed{};
        bool handoff_started{};Clock::time_point handoff_deadline{};std::optional<BagStamp> delivered{};
        std::optional<std::set<std::string>> progress_flags{};bool progress_confirmed{};std::optional<std::vector<Item>> shared_host_item{};
    };
    const std::thread::id thread_=std::this_thread::get_id();std::optional<Pending> pending_,inflight_;std::uint64_t next_{};bool poisoned_=false;
    bool owner()const noexcept{return thread_==std::this_thread::get_id();}
public:
    class Receipt final{friend class Gate;const Gate* gate_;std::uint64_t token_;Receipt(const Gate* gate,std::uint64_t token):gate_(gate),token_(token){}};
    Gate()=default;Gate(const Gate&)=delete;Gate& operator=(const Gate&)=delete;
    bool poisoned()const noexcept{return !owner()||poisoned_;}
    std::optional<Offer> publish(const Snapshot& s,Clock::time_point now)noexcept{
        if(poisoned()||inflight_)return {};
        pending_.reset();try{if(!valid(s)||next_==UINT64_MAX)return {};pending_.emplace(Pending{++next_,now+std::chrono::seconds(8),s});return Offer{next_,s.definition.kind,s.definition.label};}catch(...){pending_.reset();return {};}
    }
    std::optional<Receipt> take(std::uint64_t token,const Snapshot& current,Clock::time_point now)noexcept{
        if(poisoned()||inflight_||!pending_||pending_->token!=token)return {};
        auto p=std::move(*pending_);pending_.reset(); // consume even stale or refused
        try{if(now>=p.expires||!same_snapshot(p.before,current))return {};inflight_.emplace(std::move(p));return Receipt(this,token);}catch(...){inflight_.reset();return {};}
    }
    // Can consume a receipt before any native mutation; never after a
    // reward claim. The owner calls only from its pre-write refusal path.
    void deny_unstarted(const Receipt& r)noexcept{
        if(owner()&&inflight_&&r.gate_==this&&r.token_==inflight_->token&&!inflight_->reward_claimed&&!inflight_->handoff_started)inflight_.reset();
    }
    bool begin_handoff(const Receipt& r,const Snapshot& exact,Clock::time_point now)noexcept{
        if(poisoned()||!inflight_||r.gate_!=this||r.token_!=inflight_->token||inflight_->handoff_started)return false;
        try{
            if(!inflight_->before.definition.item_payment||!same_snapshot(inflight_->before,exact))return false;
            inflight_->handoff_started=true;inflight_->handoff_deadline=now+handoff_timeout;return true;
        }catch(...){return false;}
    }
    // A shared original quest object remains in actor zero's physical bag
    // until the reviewed stock relocation helper makes the actual NPC take.
    // The guest never receives or spends this canonical object.
    bool begin_shared_handoff(const Receipt& r,const Snapshot& exact,const std::vector<Item>& selected,Clock::time_point now)noexcept{
        if(poisoned()||!inflight_||r.gate_!=this||r.token_!=inflight_->token||inflight_->handoff_started)return false;
        try{
            const auto& d=inflight_->before.definition;const auto* rule=stock_shared_turnin::find(d.dialogue);
            if(!rule||!rule->accepts_terminal(d.phrase)||!registry_source_effect(d)||d.item_payment||d.reward||d.info_action||
               !same_snapshot(inflight_->before,exact)||selected.size()!=rule->item_count())return false;
            if(rule->blackbox()){
                const bool materials=d.phrase=="1";
                if(d.have!=(materials?std::vector<std::string>{"jup_b200_tech_materials_started"}:std::vector<std::string>{})||
                   d.lacks!=(materials?std::vector<std::string>{}:std::vector<std::string>{"jup_b200_tech_materials_started"}))return false;
            }
            if(rule->split_flags()&&(!d.have.empty()||!d.lacks.empty()))return false;
            if(rule->twisted()&&(!d.have.empty()||!d.lacks.empty()))return false;
            // Keep the entire original authored terminal list exact even
            // inside Gate (or both authored gives, for the split hand-in);
            // matching a topic ID cannot authorize other effects.
            std::vector<std::string> flags;for(const auto* raw:rule->gives)if(raw)flags.emplace_back(raw);
            if(flags.empty()||d.give_info!=flags.front()||d.story_additions.size()+1!=flags.size()||d.replacement||d.close_member_first||
               (flags.size()==1?d.kind!=Kind::story:d.kind!=Kind::story_sequence))return false;
            for(std::size_t n=1;n<flags.size();++n)if(d.story_additions[n-1].flag!=flags[n])return false;
            std::set<std::uint16_t> ids;
            for(const auto& item:selected)if(!ids.insert(item.id).second||std::count(exact.bags.host.items.begin(),exact.bags.host.items.end(),item)!=1)return false;
            inflight_->shared_host_item=selected;inflight_->handoff_started=true;inflight_->handoff_deadline=now+handoff_timeout;return true;
        }catch(...){return false;}
    }
    bool claim_shared_handoff(const Receipt& r,const Scope& scope,const stock_quest::View& unchanged,const BagStamp& current,
                              const std::vector<Item>& selected,Clock::time_point now)noexcept{
        if(poisoned()||!inflight_||r.gate_!=this||r.token_!=inflight_->token||!inflight_->handoff_started||inflight_->delivered||
           !inflight_->shared_host_item||!(*inflight_->shared_host_item==selected)||now>=inflight_->handoff_deadline)return false;
        try{
            const auto& b=inflight_->before;
            if(!same_scope(b.scope,scope)||!(unchanged.context==b.journal.context)||unchanged.roots!=b.journal.roots||
               unchanged.book.rows!=b.journal.book.rows||!unchanged.valid()||!valid(current,scope))return false;
            auto projected=b.bags;auto& items=projected.host.items;
            for(const auto& item:selected){
                const auto old=std::find(items.begin(),items.end(),item);if(old==items.end())return false;
                items.erase(old);
            }
            projected.host.modify_frame=current.host.modify_frame;
            if(!same_visit_bags(projected,current,scope))return false;
            inflight_->delivered=current;return true;
        }catch(...){return false;}
    }
    bool shared_handoff_ready(const Receipt& r)const noexcept{return handoff_ready(r)&&bool(inflight_->shared_host_item);}
    // Only the native provider's definite pre-write refusal may abandon the
    // claimed receipt. A timeout, missing NPC or partial promotion is a fault.
    void deny_handoff_before_write(const Receipt& r)noexcept{
        if(owner()&&inflight_&&r.gate_==this&&r.token_==inflight_->token&&inflight_->handoff_started&&!inflight_->delivered)inflight_.reset();
    }
    bool claim_handoff(const Receipt& r,const Scope& scope,const stock_quest::View& unchanged,const BagStamp& current,
                       const Delivery& delivered,Clock::time_point now)noexcept{
        if(poisoned()||!inflight_||r.gate_!=this||r.token_!=inflight_->token||!inflight_->handoff_started||inflight_->delivered||
           now>=inflight_->handoff_deadline)return false;
        try{
            const auto& b=inflight_->before;
            if(!b.definition.item_payment||!same_scope(b.scope,scope)||!(unchanged.context==b.journal.context)||
               unchanged.roots!=b.journal.roots||unchanged.book.rows!=b.journal.book.rows||!unchanged.valid()||
               !matches_delivery(*b.definition.item_payment,scope,delivered)||!delivered_bags(b.definition,scope,b.bags,current))return false;
            inflight_->delivered=current;return true;
        }catch(...){return false;}
    }
    bool handoff_ready(const Receipt& r)const noexcept{
        return !poisoned()&&inflight_&&r.gate_==this&&r.token_==inflight_->token&&inflight_->handoff_started&&bool(inflight_->delivered);
    }
    std::optional<BagStamp> handoff_snapshot(const Receipt& r)const noexcept{
        try{return handoff_ready(r)?inflight_->delivered:std::nullopt;}catch(...){return {};}
    }
    // Credit once, only after the actual original story transition and the
    // exact delivered-only (or unchanged for money-only) custody witness.
    std::optional<MintReward> claim_reward(const Receipt& r,const Scope& scope,const stock_quest::View& after,const BagStamp& bags)noexcept{
        if(poisoned()||!inflight_||r.gate_!=this||r.token_!=inflight_->token||inflight_->reward_claimed)return {};
        try{
            const auto& b=inflight_->before;
            const auto* base=&b.bags;
            if(b.definition.item_payment||inflight_->shared_host_item){
                if(!handoff_ready(r)||!inflight_->delivered)return {};
                base=&*inflight_->delivered;
            }
            if(!b.definition.reward||((b.definition.outcome_source||b.definition.conjunction_source)&&!inflight_->progress_confirmed)||(story_money_helper(b.definition)&&!inflight_->progress_confirmed)||!same_scope(b.scope,scope)||!(*base==bags)||!projected_reward(*b.definition.reward,scope,bags)||!transition(b.definition,b.journal,after))return {};
            auto result=*b.definition.reward;inflight_->reward_claimed=true;return result;
        }catch(...){return {};}
    }
    bool prepare_progress(const Receipt& r,const std::set<std::string>& known)noexcept{
        if(poisoned()||!inflight_||r.gate_!=this||r.token_!=inflight_->token||
           inflight_->progress_flags||inflight_->progress_confirmed)return false;
        try{
            // The original item handoff must already have an actual
            // destination NPC receipt before preparing any coupled stock
            // terminal output. A mere private debit is not permission.
            if(((inflight_->before.definition.item_payment||inflight_->shared_host_item)&&!handoff_ready(r))||!progress_before(inflight_->before.definition,known))return false;
            inflight_->progress_flags=known;return true;
        }catch(...){return false;}
    }
    bool confirm_progress(const Receipt& r,const Scope& scope,const stock_quest::View& after,const BagStamp& bags,
        const std::set<std::string>& known)noexcept{
        if(poisoned()||!inflight_||r.gate_!=this||r.token_!=inflight_->token||
           !inflight_->progress_flags||inflight_->progress_confirmed)return false;
        try{
            const auto& b=inflight_->before;
            const auto* base=&b.bags;
            if(b.definition.item_payment||inflight_->shared_host_item){
                // Same owner frame as the proved physical delivery. No
                // pre-debit bag, lost custody or fresh arbitrary wallet
                // can seal the original stock terminal info receipt.
                base=handoff_ready(r)&&inflight_->delivered?&*inflight_->delivered:nullptr;
            }
            if(base&&same_scope(b.scope,scope)&&*base==bags&&transition(b.definition,b.journal,after)&&
               progress_delta(b.definition,*inflight_->progress_flags,known)){
                inflight_->progress_confirmed=true;return true;
            }
        }catch(...){}
        fail(r);return false; // actual native flag was attempted; never retry the effect
    }
    void cancel_pending()noexcept{if(owner()&&!inflight_)pending_.reset();}
    void cancel(std::uint64_t token)noexcept{if(owner()&&pending_&&pending_->token==token)pending_.reset();}
    void fail(const Receipt& r)noexcept{if(owner()&&inflight_&&r.gate_==this&&r.token_==inflight_->token){poisoned_=true;inflight_.reset();pending_.reset();}}
    bool finish(const Receipt& r,const Scope& scope,const stock_quest::View& after,const BagStamp& bags)noexcept{
        if(poisoned()||!inflight_||r.gate_!=this||r.token_!=inflight_->token)return false;
        try{const auto& b=inflight_->before;
            std::optional<BagStamp> expected;
            if(b.definition.item_payment||inflight_->shared_host_item){
                if(handoff_ready(r)&&inflight_->delivered){
                    expected=b.definition.reward?projected_reward(*b.definition.reward,scope,*inflight_->delivered):inflight_->delivered;
                }
            }else if(!inflight_->handoff_started)expected=projected_bags(b.definition,scope,b.bags);
            const bool custody=expected&&*expected==bags;
            if(same_scope(b.scope,scope)&&valid(bags,scope)&&bool(b.definition.reward)==inflight_->reward_claimed&&custody&&
               (!info_receipt_required(b.definition)||inflight_->progress_confirmed)&&transition(b.definition,b.journal,after)){
                inflight_.reset();return true;}
        }catch(...){}
        fail(r);return false;
    }
};
}
