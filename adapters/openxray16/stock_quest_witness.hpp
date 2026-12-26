#pragma once
#include "oxrmp/journal.hpp"
#include "oxrmp/party_profile.hpp"
#include "journal_capture.hpp"
#include <map>
#include <optional>
// Single stock host actor, single already-approved native phrase. All address
// cookies are compared locally only; never dereferenced or sent to another peer.
namespace oxrmp::stock_quest {
struct Context {
    party_profile::World world; std::uint64_t epoch{},level{};std::uint32_t generation{};
    const void* actor{};const void* registry{};
    bool valid()const noexcept{return world.valid()&&epoch&&level&&(generation&1u)&&actor&&registry;}
};
inline bool operator==(const Context& a,const Context& b)noexcept{return a.world==b.world&&a.epoch==b.epoch&&
    a.level==b.level&&a.generation==b.generation&&a.actor==b.actor&&a.registry==b.registry;}
struct Caller {
    std::uint64_t peer{};DialogueChoice choice{};
    auto key()const noexcept{return std::tie(peer,choice.sequence,choice.generation,choice.level,choice.npc,choice.dialogue,choice.phrase);}
    bool valid()const noexcept{return peer&&(peer==1||choice.sequence)&&choice.generation&&choice.level&&choice.npc&&choice.dialogue&&choice.phrase;}
};
struct View {
    Context context;JournalBook book;
    std::map<JournalKey,const void*> roots; // native task continuity, not an item or reward proof
    bool valid()const{
        if(!context.valid()||book.omitted||book.revision||book.epoch||!valid_journal(book))return false;
        std::size_t count=0;
        for(const auto& row:book.rows)if(!row.objective){auto it=roots.find(row.key);
            // Same-tick duplicate native grants cannot be attributed by registry order alone.
            if(row.key.occurrence||it==roots.end()||!it->second)return false;
            ++count;}
        return count==roots.size();
    }
};
// Actor 0 is the stock campaign owner. Other owner rows are neither progress
// for the shared story nor evidence of a separate guest's item/reward.
template<class Registry> auto owner_rows(const Registry& registry) {
    const auto& owners=registry.objects();const auto it=owners.find(0);
    using Rows=decltype(&it->second);
    return it==owners.end()?Rows{}:&it->second;
}
// Passive canonical journal is deliberately weaker than a Pass attribution:
// bounded omissions/repeated grants are truthful display rows. The stock
// manager must already be bound to the exact actor-0 vector (or both absent).
// Never call GetGameTasks() to initialize a registry merely for observation.
template<class Registry,class Rows,class Read> std::optional<JournalBook> capture_observation(
    const Registry& registry,const Rows* manager_rows,Read&& read){
    const auto* canonical=owner_rows(registry);
    if(canonical!=manager_rows)return {};
    if(!canonical)return JournalBook{};
    auto book=read(*canonical);
    if(book.revision||book.epoch||!valid_journal(book))return {};
    return book;
}
// The exact actor-0 ALife registry, never the independent manager fallback.
// Missing owner 0 is an empty canonical journal; never allocate one to observe it.
template<class Registry,class Read> std::optional<View> capture_registry(Context c,const Registry& registry,Read&& read){
    View v{c,{},{}};
    if(!c.valid()||c.registry!=&registry)return {};
    const auto* rows=owner_rows(registry);if(!rows)return v;
    if(rows->size()>journal_rows_max)return {};
    for(const auto& row:*rows){
        const auto* t=row.game_task;
        if(!t||!t->m_ID.size()||row.task_id!=t->m_ID||!t->GetObjectivesCount(false))return {};
        JournalKey key{journal_capture::content(t->m_ID.c_str()),t->m_ReceiveTime,0};
        if(!key.task||!v.roots.emplace(key,t).second)return {};
    }
    auto book=read(*rows);if(!book)return {};v.book=std::move(*book);
    if(!v.valid())return {};
    return v;
}
// At most one verified dialogue action on the owner thread, including a
// different native window entered recursively by an engine/script callback.
class Window {
    static inline thread_local Window* owner_=nullptr;
    bool enabled_,entered_=false,clean_=true;
public:
    class Deferred;
private:
    static inline thread_local const Deferred* deferred_=nullptr;
public:
    // The physical handoff spans owner frames. Keep one exact host-wide
    // write reservation until its retained local receipt is disposed.
    class Deferred final{
    public:
        explicit Deferred(const Window& current)noexcept{
            if(owner_==&current&&current.clean()&&!deferred_)deferred_=this;
        }
        Deferred(const Deferred&)=delete;Deferred& operator=(const Deferred&)=delete;
        ~Deferred(){if(deferred_==this)deferred_=nullptr;}
        bool held()const noexcept{return deferred_==this;}
    };
    explicit Window(bool enabled,const Deferred* continuation=nullptr):enabled_(enabled){
        if(!enabled)return;
        if(owner_){owner_->clean_=false;return;}
        if(deferred_!=continuation)return;
        owner_=this;entered_=true;
    }
    ~Window(){if(entered_)owner_=nullptr;}
    Window(const Window&)=delete;Window& operator=(const Window&)=delete;
    bool permitted()const{return !enabled_||entered_;}
    bool clean()const{return entered_&&clean_;}
};
// A verified full journal may change several roots or only objectives in one native callback.
// An empty key/card publishes that journal without attributing a single quest or reward.
struct Proof {Context context;Caller caller;JournalKey key;TaskCard card;JournalBook journal;};
// Local-only once gate. No API in this component can grant, turn in, pay or undo a task.
class Pass {
    std::optional<View> before_;Caller caller_;
public:
    Pass(std::optional<View> before,Caller caller):before_(std::move(before)),caller_(caller){}
    Pass(const Pass&)=delete;Pass& operator=(const Pass&)=delete;
    std::optional<Proof> finish(std::optional<View> after,const Caller& who)noexcept{
        auto before=std::move(before_);before_.reset();
        try{
            if(!before||!after||!who.valid()||caller_.key()!=who.key()||!before->valid()||!after->valid()||
                !(before->context==after->context)||who.choice.level!=after->context.level)return {};
            std::map<JournalKey,QuestPhase> previous;
            for(const auto& r:before->book.rows)if(!r.objective)previous.emplace(r.key,r.phase);
            for(const auto& [key,instance]:before->roots){
                auto found=after->roots.find(key);if(found==after->roots.end()||found->second!=instance)return {};
            }
            const JournalRow* changed=nullptr;TaskChange transition=TaskChange::none;std::size_t transitions=0;
            for(const auto& row:after->book.rows){
                if(row.objective)continue;
                auto it=previous.find(row.key);
                if(it!=previous.end()&&it->second==row.phase)continue;
                ++transitions;
                if(it==previous.end()){
                    if(row.phase!=QuestPhase::active)return {};
                    transition=TaskChange::accepted;
                }else if(it->second==QuestPhase::active&&row.phase!=QuestPhase::active){
                    transition=row.phase==QuestPhase::completed?TaskChange::completed:TaskChange::failed;
                }else return {};
                changed=&row;
            }
            if(before->book.rows==after->book.rows)return {};
            if(transitions!=1)return Proof{after->context,who,{},{},std::move(after->book)};
            auto label=changed->title;
            while(label.size()>dialogue_label_max || (!label.empty()&&!valid_dialogue_label(label)))label.pop_back();
            if(label.empty())return {};
            return Proof{after->context,who,changed->key,{transition,std::move(label)},std::move(after->book)};
        }catch(...){return {};}
    }
};
// Cheap actor/registry/world identity proof, independent of how many journal
// rows can be rendered. It supplies no inventory owner or script authority.
std::optional<Context> context(const Caller&) noexcept;
std::optional<View> current(const Caller&) noexcept;
bool publish(const Proof&) noexcept;
// Passive host-only postcommit refresh; no synthetic dialogue caller, native
// quest mutation, guest payment or task-change attribution.
bool refresh_canonical_journal() noexcept;
}
