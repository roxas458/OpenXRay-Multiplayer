#pragma once
#include "typed_stock_quest.hpp"
#include <functional>
namespace oxrmp::stock_dialogue {
namespace tq=typed_stock_quest;
// Actual local CPhrase graph metadata only. No raw wire IDs, task construction,
// callback dispatch or personal payment. Node parity is derived from root 0.
struct Node{
    std::string id,text,label;
    std::vector<std::string> have,lacks;
    std::string condition,info;
    std::vector<std::string> next;
    bool finalizer{};
    bool operator==(const Node& n)const{return std::tie(id,text,label,have,lacks,condition,info,next,finalizer)==std::tie(n.id,n.text,n.label,n.have,n.lacks,n.condition,n.info,n.next,n.finalizer);}
};
struct Graph{
    std::string id,caption;int priority{};
    std::vector<std::string> have,lacks;std::string condition;
    std::vector<Node> nodes;
    bool operator==(const Graph& x)const{return std::tie(id,caption,priority,have,lacks,condition,nodes)==std::tie(x.id,x.caption,x.priority,x.have,x.lacks,x.condition,x.nodes);}
    const Node* get(const std::string& id)const{for(const auto& n:nodes)if(n.id==id)return &n;return nullptr;}
};
inline bool flags(const std::vector<std::string>& have,const std::vector<std::string>& lacks){
    if(have.size()+lacks.size()>32)return false;
    std::set<std::string> seen;for(const auto* list:{&have,&lacks})for(const auto& id:*list)if(!tq::id(id)||!seen.insert(id).second)return false;
    return true;
}
inline std::optional<std::map<std::string,bool>> roles(const Graph& g){
    if(!tq::id(g.id)||g.caption.size()>journal_description_max||g.nodes.size()<2||g.nodes.size()>24||!flags(g.have,g.lacks)||
       (!g.condition.empty()&&!tq::id(g.condition)))return {};
    std::set<std::string> ids;
    for(const auto& n:g.nodes){
        if(!tq::id(n.id)||!ids.insert(n.id).second||n.text.empty()||n.text.size()>journal_description_max||
           !valid_dialogue_label(n.label)||!flags(n.have,n.lacks)||(!n.condition.empty()&&!tq::id(n.condition))||
           (!n.info.empty()&&!tq::id(n.info))||n.next.size()>8||(n.finalizer&&!n.next.empty()))return {};
        std::set<std::string> edges;for(const auto& k:n.next)if(!tq::id(k)||!edges.insert(k).second)return {};
    }
    const auto* root=g.get("0");if(!root||root->next.empty()||!root->condition.empty())return {};
    std::map<std::string,bool> parity;std::set<std::string> stack;
    std::function<bool(const Node&,bool)> visit=[&](const Node& n,bool guest){
        if(stack.count(n.id))return false;
        auto found=parity.find(n.id);if(found!=parity.end())return found->second==guest;
        if(!guest&&!n.condition.empty())return false; // first speaker would be NPC, never guest inventory
        parity.emplace(n.id,guest);stack.insert(n.id);
        for(const auto& id:n.next){const auto* child=g.get(id);if(!child||!visit(*child,!guest))return false;}
        stack.erase(n.id);return true;
    };
    if(!visit(*root,true)||parity.size()!=g.nodes.size())return {};
    // A final member answer may also contain the sole original info effect
    // followed by exactly one unconditional, side-effect-free NPC closing line.
    // No predicate may depend on the mutation before it has committed.
    for(const auto& n:g.nodes)if(!n.info.empty()&&!n.next.empty()){
        if(!parity.at(n.id)||n.next.size()!=1)return {};
        const auto* reply=g.get(n.next.front());if(!reply||!reply->next.empty()||!reply->have.empty()||!reply->lacks.empty()||!reply->condition.empty()||!reply->info.empty())return {};
    }
    return parity;
}
struct Frame{
    tq::Scope scope;Graph graph;stock_quest::View journal;tq::BagStamp bags;
    // Exact evaluated original info predicates and reviewed guest-only item
    // predicates, NOT a peer's opinion of eligibility. An eligible terminal
    // whose original effect is unsupported is not a successful choice.
    std::set<std::string> eligible;std::map<std::string,tq::Definition> effects;
    std::map<std::string,std::string> reviewed; // exact local callback shape per predicate, empty key = topic
    std::string npc_label;
};
inline bool valid(const Frame& f){
    if(!valid_dialogue_label(f.npc_label,dialogue_name_max)||!tq::valid(f.scope)||!f.journal.valid()||!(f.scope.context==f.journal.context)||!tq::valid(f.bags,f.scope)||!roles(f.graph))return false;
    for(const auto& k:f.eligible)if(!f.graph.get(k))return false;
    std::set<std::string> requires_review;
    if(!f.graph.condition.empty())requires_review.insert("");
    for(const auto& n:f.graph.nodes)if(!n.condition.empty())requires_review.insert(n.id);
    std::set<std::string> actual;for(const auto& [key,shape]:f.reviewed){if(shape.empty()||shape.size()>128)return false;actual.insert(key);}
    if(actual!=requires_review)return false;
    for(const auto& [id,d]:f.effects){const auto* n=f.graph.get(id);if(!n||n->info.empty()||d.dialogue!=f.graph.id||
       d.phrase!=id||d.give_info!=n->info||!tq::compatible(d,f.journal))return false;}
    return true;
}
inline bool same(const Frame& a,const Frame& b){
    if(!valid(a)||!valid(b)||!tq::same_scope(a.scope,b.scope)||!(a.graph==b.graph)||a.journal.book.rows!=b.journal.book.rows||a.journal.roots!=b.journal.roots||
       !(a.bags==b.bags)||a.eligible!=b.eligible||a.reviewed!=b.reviewed||a.npc_label!=b.npc_label||a.effects.size()!=b.effects.size())return false;
    for(const auto& [id,d]:a.effects){const auto it=b.effects.find(id);if(it==b.effects.end()||!tq::same_definition(d,it->second))return false;}
    return true;
}
struct Choice{std::string id,label;};
struct Offer{std::uint64_t token{};std::vector<Choice> options;};
struct Step{std::string selected,npc_reply;std::optional<Offer> next;std::optional<tq::Definition> quest;};
class Session final{
    using Time=tq::Clock::time_point;
    std::optional<Frame> frame_;std::optional<Offer> offer_;Time until_{};
    std::uint64_t next_{};const std::thread::id thread_=std::this_thread::get_id();
    bool owner()const noexcept{return thread_==std::this_thread::get_id();}
    static bool eligible(const Frame& f,const Node& n){return f.eligible.count(n.id)!=0;}
    static const Node* npc_after(const Frame& f,const Node& guest){
        const Node* reply=nullptr;for(const auto& id:guest.next){const auto* n=f.graph.get(id);if(n&&eligible(f,*n)){if(reply)return nullptr;reply=n;}}
        return reply; // stock AI randomly chooses among equivalent replies; never guess
    }
    static bool viable(const Frame& f,const Node& n,std::map<std::string,bool>& memo){
        auto old=memo.find(n.id);if(old!=memo.end())return old->second;
        bool ok=false;if(eligible(f,n)){
            if(n.next.empty())ok=n.info.empty()||f.effects.count(n.id);
            else if(const auto* npc=npc_after(f,n)){
                if(npc->next.empty())ok=!n.info.empty()?f.effects.count(n.id)!=0:(npc->info.empty()||f.effects.count(npc->id));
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
        offer_=pending;return pending;
    }
public:
    bool active()const noexcept{return owner()&&frame_&&offer_;}
    bool expired(Time now)const noexcept{return active()&&(!tq::valid(frame_->scope)||now>=until_);}
    std::optional<Offer> offer()const {return active()?offer_:std::nullopt;}
    const Frame* frame()const noexcept{return active()?&*frame_:nullptr;}
    void clear()noexcept{if(owner()){offer_.reset();frame_.reset();until_={};}}
    std::optional<Offer> begin(const Frame& f,Time now)noexcept{
        if(!owner()||active())return {};
        try{if(!valid(f))return {};frame_=f;until_=now+std::chrono::seconds(20);
            auto first=choices(f,{"0"});if(!first)clear();return first;
        }catch(...){clear();return {};}
    }
    bool current(const Frame& f,Time now)const noexcept{
        try{return active()&&now<until_&&same(*frame_,f);}catch(...){return false;}
    }
    std::optional<Step> choose(const Frame& f,std::uint64_t token,const std::string& id,Time now)noexcept{
        if(!active()||offer_->token!=token)return {};
        // An invalid token or unrelated selection is never consumed as a
        // different valid response; exact stale source closes the session.
        try{
            if(!current(f,now)){clear();return {};}
            const auto option=std::find_if(offer_->options.begin(),offer_->options.end(),[&](const auto& c){return c.id==id;});
            if(option==offer_->options.end())return {};
            Step result;result.selected=option->label;offer_.reset();const auto* selected=f.graph.get(id);
            if(!selected){clear();return {};}
            const Node* terminal=selected;
            if(!selected->next.empty()){
                const auto* response=npc_after(f,*selected);if(!response){clear();return {};}
                result.npc_reply=response->label;terminal=response;
            }
            if(terminal->next.empty()){
                const auto* effect=!selected->info.empty()?selected:terminal;
                if(!effect->info.empty()){const auto it=f.effects.find(effect->id);if(it==f.effects.end()){clear();return {};}result.quest=it->second;}
                clear();return result;
            }
            // Only unique, previously verified NPC reply; only original next
            // actor nodes may be selected in the following generation.
            result.next=choices(f,terminal->next);if(!result.next){clear();return {};}
            until_=now+std::chrono::seconds(20);return result;
        }catch(...){clear();return {};}
    }
};
}
