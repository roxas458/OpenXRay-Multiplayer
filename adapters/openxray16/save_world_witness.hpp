#pragma once
#include "host_save_baseline.hpp"
#include "oxrmp/dropin_bootstrap.hpp"
#include <array>
#include <bitset>
#include <cstring>
#include <memory>

// This observer describes ONLY actual local writer output. No path, network
// input, deserialization, engine setters or callbacks are reachable from it.
namespace oxrmp::save_world_witness {
struct Scope {
    party_profile::World world;
    std::uint64_t epoch{},level{};
    std::uint16_t actor=UINT16_MAX;
    std::vector<std::uint64_t> members; // host (1), then ready transport peers
    bool valid()const noexcept{return world.valid()&&epoch&&level&&actor!=UINT16_MAX&&!members.empty()&&
        members.size()<=8&&members.front()==1&&std::adjacent_find(members.begin(),members.end(),
            [](auto a,auto b){return a>=b;})==members.end();}
};
inline bool operator==(const Scope& a,const Scope& b)noexcept{return a.epoch==b.epoch&&a.level==b.level&&a.actor==b.actor&&
    a.world==b.world&&a.members==b.members;}
struct Object {
    std::uint16_t id,parent,spawn;std::uint64_t section;
    std::uint64_t alias{}; // actual CSE name_replace (original script instance identity)
    std::array<std::uint32_t,6> transform{}; // exact stock Spawn_Write position and angles
    bool check_transform{}; // original creatures only, not stock inventory physics
};
inline bool same_identity(const Object& a,const Object& b)noexcept{
    return a.id==b.id&&a.parent==b.parent&&a.spawn==b.spawn&&a.section==b.section&&a.alias==b.alias;
}
inline bool same_object(const Object& a,const Object& b)noexcept{
    return same_identity(a,b)&&a.check_transform==b.check_transform&&(!a.check_transform||a.transform==b.transform);
}
inline bool matches_packet(const Object& saved,const Object& native)noexcept{
    return same_identity(saved,native)&&(!native.check_transform||saved.transform==native.transform);
}
inline bool same_packet_objects(const std::vector<Object>& saved,const std::vector<Object>& native)noexcept{
    return saved.size()==native.size()&&std::equal(saved.begin(),saved.end(),native.begin(),matches_packet);
}
inline std::uint32_t float_bits(float v)noexcept{
    static_assert(sizeof(float)==sizeof(std::uint32_t),"native X-Ray packet float layout");
    std::uint32_t bits;std::memcpy(&bits,&v,sizeof(bits));return bits;
}
// This is the actual stock CALifeObjectRegistry's identity set, not the
// rendering/network census. Includes offline objects and exact stock
// persistence eligibility. Pointer identities are transient before/after
// writer observations only and are never retained in the frozen Sample.
struct RegistryRow {
    Object object;
    std::uintptr_t instance{};
    std::vector<std::uint16_t> children;
};
inline bool operator==(const RegistryRow& a,const RegistryRow& b)noexcept{
    return same_object(a.object,b.object)&&a.instance==b.instance&&a.children==b.children;
}
struct RegistryPlan {
    std::vector<RegistryRow> rows;
    std::vector<std::int32_t> index;
    std::vector<bool> rooted;
};
template<class Row> std::optional<Object> registry_object(Row* entity,std::uint16_t id)noexcept{
    if(!entity||id==UINT16_MAX||entity->ID!=id||entity->ID_Parent==id)return {};
    const auto* name=entity->s_name.c_str();
    if(!name||!*name)return {};
    const auto n=std::strlen(name);
    if(n>63)return {}; // actual pinned CSE saved section field
    const auto section=checkpoint_file::fingerprint(name,n);
    if(!section)return {};
    // Spawn_Write writes the original instance alias, while Spawn_Read
    // restores that same alias. This stock native accessor never calls Lua.
    const auto* alias=entity->name_replace();if(!alias)alias="";
    const auto alias_size=std::strlen(alias);if(alias_size>255)return {};
    Object row{id,entity->ID_Parent,entity->m_tSpawnID,section,checkpoint_file::fingerprint(alias,alias_size)};
    // Stock CSE's cast is a trivial native type query. Creature UPDATE_Read
    // keeps the Spawn_Write position; inventory UPDATE_Read can deliberately
    // replace o_Position with a physics state, so do not compare that case.
    if(entity->cast_creature_abstract()){
        const auto& position=entity->o_Position;const auto& angle=entity->o_Angle;
        row.transform={float_bits(position.x),float_bits(position.y),float_bits(position.z),
                       float_bits(angle.x),float_bits(angle.y),float_bits(angle.z)};
        row.check_transform=true;
    }
    return row;
}
// Raw canonical structure only. NEVER invoke a CSE virtual eligibility
// method here: script-backed can_save is a Lua wrapper, and repeating even
// a const callback can alter the original stock campaign. Decisions are
// observed at their real call sites, once, in the original writer below.
template<class Map> std::optional<RegistryPlan> persistent_registry(const Map& native)noexcept{
    try{
        if(native.empty()||native.size()>UINT16_MAX)return {};
        RegistryPlan p;p.rows.reserve(native.size());p.index.assign(65536,-1);
        std::size_t refs=0;
        for(const auto& entry:native){
            const auto o=registry_object(entry.second,entry.first);if(!o||p.index[o->id]>=0||(!p.rows.empty()&&p.rows.back().object.id>=o->id))return {};
            if(entry.second->children.size()>2u*UINT16_MAX-refs)return {};
            refs+=entry.second->children.size();
            RegistryRow row{*o,reinterpret_cast<std::uintptr_t>(entry.second),{}};
            row.children.assign(entry.second->children.begin(),entry.second->children.end());
            p.index[o->id]=static_cast<std::int32_t>(p.rows.size());p.rows.push_back(std::move(row));
        }
        // Structural corruption can make the original recursive traversal
        // unsafe. A missing unregistered transient child retains the stock
        // skip, and actual eligibility of a registered orphan is resolved
        // ONLY by the stock decisions, not a second script callback.
        std::vector<unsigned> inbound(p.rows.size(),0);
        for(const auto& row:p.rows)for(const auto id:row.children){
            const auto at=p.index[id];if(at<0)continue;
            if(p.rows[at].object.parent!=row.object.id||++inbound[at]!=1)return {};
        }
        p.rooted.assign(p.rows.size(),false);
        std::vector<std::size_t> todo;todo.reserve(p.rows.size());
        for(std::size_t i=0;i<p.rows.size();++i){
            if(p.rows[i].object.parent!=UINT16_MAX)continue;
            todo.push_back(i);
            while(!todo.empty()){
                const auto at=todo.back();todo.pop_back();
                if(p.rooted[at])return {};
                p.rooted[at]=true;
                for(auto it=p.rows[at].children.rbegin();it!=p.rows[at].children.rend();++it)if(p.index[*it]>=0)
                    todo.push_back(static_cast<std::size_t>(p.index[*it]));
            }
        }
        return p;
    }catch(...){return {};}
}
struct StockDecision {
    std::optional<bool> root_save,root_redundant;
    struct Child {std::uint16_t id;bool present,save;};
    std::vector<Child> children;
};
// Reconstruct the exact original selection from the observed original
// virtual calls, not from assumptions about their value or purity. The
// root and child calls for the same object need NOT return equal values:
// those are distinct calls the stock recursion makes, and only the
// observed child decision determines the child serialization.
inline std::optional<std::vector<Object>> observed_persistent(const RegistryPlan& p,const std::vector<StockDecision>& choices,
    const std::vector<std::uint16_t>& entered)noexcept{
    try{
        if(p.rows.size()!=choices.size()||p.rows.size()!=p.rooted.size()||p.index.size()!=65536)return {};
        std::vector<Object> expected;expected.reserve(p.rows.size());
        std::vector<bool> seen(p.rows.size(),false);
        std::vector<std::size_t> todo;todo.reserve(p.rows.size());
        for(std::size_t i=0;i<p.rows.size();++i){
            const auto& d=choices[i];const auto& r=p.rows[i];
            if(!d.root_save||(*d.root_save!=d.root_redundant.has_value())||(*d.root_save&&!p.rooted[i]))return {};
            if(r.object.parent!=UINT16_MAX||!*d.root_save||*d.root_redundant)continue;
            todo.push_back(i);
            while(!todo.empty()){
                const auto at=todo.back();todo.pop_back();
                if(seen[at])return {};
                seen[at]=true;
                const auto& row=p.rows[at];const auto& cd=choices[at].children;
                if(cd.size()!=row.children.size()||expected.size()>=entered.size()||entered[expected.size()]!=row.object.id)return {};
                expected.push_back(row.object);
                for(std::size_t j=cd.size();j>0;--j){
                    const auto& child=cd[j-1];const auto index=p.index[child.id];
                    if(child.id!=row.children[j-1]||child.present!=(index>=0)||(!child.present&&child.save))return {};
                    if(child.save)todo.push_back(static_cast<std::size_t>(index));
                }
            }
        }
        for(std::size_t i=0;i<p.rows.size();++i)if(!seen[i]&&!choices[i].children.empty())return {};
        return !expected.empty()&&expected.size()==entered.size()?std::optional<std::vector<Object>>(std::move(expected)):std::nullopt;
    }catch(...){return {};}
}
struct Journal {std::uint32_t owners{},tasks{};std::uint64_t bytes{},digest{};};
// Observed in the actual native CSE actor STATE_Write before the
// script-backed S_ACTOR wrapper appends its own bytes. Offsets include the
// original M_SPAWN header. Value only; no packet/object pointer is frozen.
struct ActorStateBoundary {std::uint32_t native_end{},packet_size{};std::uint16_t holder=UINT16_MAX;};
struct Sample {Scope party;std::vector<Object> objects;std::uint64_t object_digest{},clock{};Journal journal;
    std::optional<ActorStateBoundary> actor_state;};
using Frozen=std::shared_ptr<const Sample>;
struct Proof {Frozen data;party_profile::Guid campaign{};bootstrap::BaselineId base;std::uint32_t journal_revision{};};
namespace detail {
using View=host_save_baseline::detail::View;
inline bool string0(View& v,std::size_t limit,bool nonempty,std::uint64_t* id=nullptr){
    const auto* z=static_cast<const std::uint8_t*>(std::memchr(v.p,0,(std::min)(v.n,limit+1)));
    if(!z||(z==v.p&&nonempty))return false;
    const auto n=static_cast<std::size_t>(z-v.p);if(id)*id=checkpoint_file::fingerprint(v.p,n);
    v.skip(n+1);return true;
}
inline bool packet(View& body,unsigned type,View& p){
    if(body.n<2)return false;
    const auto n=static_cast<std::size_t>(body.le(2));body.skip(2);
    if(n<2||n>body.n)return false;
    p={body.p,n};body.skip(n);if(p.le(2)!=type)return false;
    p.skip(2);return true;
}
inline bool objects(View body,std::uint32_t expected,Sample& out){
    if(!expected||expected>UINT16_MAX||body.n<4||body.le(4)!=expected)return false;
    out.object_digest=checkpoint_file::fingerprint(body.p,body.n);
    body.skip(4);out.objects.reserve(expected);std::bitset<65536> seen;bool actor=false;
    for(std::uint32_t i=0;i<expected;++i){
        View s{},update{};Object row{}; // actual generic CSE_Abstract::Spawn_Write prefix at pinned v128
        if(!packet(body,1,s)||!packet(body,0,update)||!string0(s,63,true,&row.section)||!string0(s,255,false,&row.alias)||s.n<46)return false;
        s.skip(2); // the two stock u8 fields before o_Position
        for(auto& part:row.transform){
            part=static_cast<std::uint32_t>(s.le(4));s.skip(4);
        }
        s.skip(2);row.id=static_cast<std::uint16_t>(s.le(2));s.skip(2);
        row.parent=static_cast<std::uint16_t>(s.le(2));s.skip(4); // parent + phantom
        if((s.le(2)&33)!=33)return false; // M_SPAWN_VERSION | M_SPAWN_OBJECT_LOCAL
        s.skip(2);if(s.le(2)!=128)return false;
        s.skip(6);const auto custom=static_cast<std::size_t>(s.le(2));s.skip(2);
        if(custom>s.n||s.n-custom<4)return false;
        s.skip(custom);row.spawn=static_cast<std::uint16_t>(s.le(2));s.skip(2);
        if(s.le(2)!=s.n||row.id==UINT16_MAX||seen[row.id]||
            (row.parent!=UINT16_MAX&&!seen[row.parent]))return false;
        seen.set(row.id);if(row.id==out.party.actor){if(row.parent!=UINT16_MAX)return false;actor=true;}
        out.objects.push_back(row);
    }
    return actor&&!body.n;
}
}
// Reader check after stock objects().load and exact ID registration, before
// ordinary on_register / Lua after-load effects. Unlike a writer plan EVERY
// row in the restored native registry must occur once in the actual file.
template<class Map> bool verify_loaded_registry(const void* ptr,std::size_t n,const Map& actual,std::uint16_t actor)noexcept{
    try{
        if(!ptr||!n||n>512u*1024u*1024u||actor==UINT16_MAX||actual.empty()||actual.size()>UINT16_MAX)return false;
        Sample sample;sample.party.actor=actor;bool found=false;
        detail::View root{static_cast<const std::uint8_t*>(ptr),n};
        for(unsigned chunks=0;root.n;++chunks){
            std::uint32_t tag{};detail::View body{};
            if(chunks>=64||!root.next(tag,body))return false;
            if((tag&0x7fffffffu)!=2)continue;
            if(tag!=2||found||!detail::objects(body,static_cast<std::uint32_t>(actual.size()),sample))return false;
            found=true;
        }
        if(!found||sample.objects.size()!=actual.size())return false;
        for(const auto& saved:sample.objects){
            const auto it=actual.find(saved.id);if(it==actual.end())return false;
            const auto native=registry_object(it->second,saved.id);
            if(!native||!matches_packet(saved,*native))return false;
        }
        return true;
    }catch(...){return false;}
}
// The task and info registries are distinct canonical native stock state.
// On a marked restore, capture the byte range the actual stock reader
// consumes for each; after the full registry pass, read back precisely those
// two native dictionaries (not a localized/truncated UI journal). This
// covers every persisted flag, task/root, objective and saved task selector,
// including inactive/offline entries, without a list of supported quests.
enum class StoryRegistry{tasks,info};
class StoryReader;
inline thread_local StoryReader* story_reader=nullptr;
class StoryReader final{
    struct Range{std::size_t first{},end{};bool captured{},verified{};};
    const void* owner_;
    const std::uint8_t* data_;
    const bool required_;
    StoryReader* previous_;
    bool valid_{};
    std::size_t first_{},end_{};
    std::array<Range,2> ranges_{};
    static std::size_t index(StoryRegistry id)noexcept{return id==StoryRegistry::tasks?0:1;}
public:
    StoryReader(const void* owner,const void* bytes,std::size_t n,bool required)noexcept:
        owner_(owner),data_(static_cast<const std::uint8_t*>(bytes)),required_(required),previous_(story_reader){
        if(previous_)previous_->valid_=false;
        story_reader=this;
        if(!required_||previous_||!owner_||!data_||!n||n>512u*1024u*1024u)return;
        detail::View root{data_,n};bool found=false;
        for(unsigned chunks=0;root.n;++chunks){
            std::uint32_t tag{};detail::View body{};
            if(chunks>=64||!root.next(tag,body))return;
            if((tag&0x7fffffffu)!=9)continue;
            if(tag!=9||found)return;
            first_=static_cast<std::size_t>(body.p-data_);end_=first_+body.n;found=true;
        }
        valid_=found;
    }
    ~StoryReader(){story_reader=previous_;}
    StoryReader(const StoryReader&)=delete;StoryReader& operator=(const StoryReader&)=delete;
    bool watches(const void* owner)const noexcept{return required_&&story_reader==this&&owner==owner_;}
    void invalidate()noexcept{valid_=false;}
    bool ready()const noexcept{return valid_;}
    void captured(const void* owner,StoryRegistry id,std::size_t first,std::size_t end)noexcept{
        if(!valid_)return;
        auto& range=ranges_[index(id)];
        const auto& other=ranges_[1-index(id)];
        if(!watches(owner)||range.captured||first<first_||end>end_||end<=first||
           end-first>32u*1024u*1024u||(other.captured&&first<other.end&&other.first<end)){
            valid_=false;return;
        }
        range={first,end,true,false};
    }
    bool compare(const void* owner,StoryRegistry id,const void* bytes,std::size_t size)noexcept{
        if(!valid_)return false;
        auto& range=ranges_[index(id)];
        if(!watches(owner)||!range.captured||range.verified||!bytes||size!=range.end-range.first||
           !(std::memcmp(data_+range.first,bytes,size)==0)){valid_=false;return false;}
        range.verified=true;return true;
    }
    bool complete()const noexcept{return !required_||(valid_&&ranges_[0].verified&&ranges_[1].verified);}
};
template<class Reader,class Restore>
void read_story_registry(Reader& reader,StoryRegistry id,Restore&& original){
    auto* const read=story_reader;
    if(!read||!read->watches(&reader)){original();return;}
    const auto first=reader.tell();
    original(); // original load exactly once, same stream and ordering
    read->captured(&reader,id,first,reader.tell());
}
template<class Writer,class Registry,class Reader,class Shape>
void verify_story_registry(Registry& books,Reader& reader,StoryRegistry kind,Shape&& shape)noexcept{
    auto* const read=story_reader;
    if(!read||!read->watches(&reader)||!read->ready())return;
    try{
        if(!shape(books)){read->invalidate();return;}
        Writer exact;
        // Qualified base call: CALifeRegistryContainer overrides the same
        // virtual save signature. Never dispatch to the enclosing container.
        // Pinned stock task/INFO_DATA save methods only write native values,
        // never call script conditions, issue rewards or invoke on_register.
        books.Registry::save(exact);
        (void)read->compare(&reader,kind,exact.pointer(),exact.size());
    }catch(...){read->invalidate();}
}
// The exact stock serializer asserts task_id==game_task->m_ID. Avoid
// serializing invalid native roots, and bound total task/flag row counts
// before allocating a second temporary registry image at load time.
template<class Registry,class Check>
bool story_rows(const Registry& registry,std::size_t cap,Check&& check)noexcept{
    try{
        const auto& owners=registry.objects();
        if(owners.size()>65535)return false;
        std::size_t count{};
        for(const auto& owner:owners){
            if(owner.second.size()>cap-count)return false;
            count+=owner.second.size();
            for(const auto& row:owner.second)if(!check(row))return false;
        }
        return true;
    }catch(...){return false;}
}
// A single CMemoryWriter, on the same thread, must produce both ranges.
// A recursive save invalidates the outer pass even if the inner save fails.
class Writer;
inline thread_local Writer* active=nullptr;
class Writer {
    const void* owner_;Scope scope_;Writer* prev_;bool open_,watching_,have_=false;
    std::size_t first_{},end_{};std::uint32_t owners_{},tasks_{};
    std::optional<RegistryPlan> registry_;
    std::vector<StockDecision> decisions_;
    std::vector<std::uint16_t> entered_;
    std::vector<Object> expected_;
    bool registry_verified_=false;
    const void* actor_packet_{};
    std::uintptr_t actor_instance_{};
    std::optional<ActorStateBoundary> actor_state_;
    bool actor_packet_seen_{},actor_packet_complete_{},actor_packet_fault_{};
    void actor_fault()noexcept{actor_packet_fault_=true;actor_packet_=nullptr;actor_instance_=0;actor_state_.reset();}
public:
    Writer(const void* owner,Scope scope)noexcept:owner_(owner),scope_(std::move(scope)),prev_(active),
        open_(owner&&scope_.valid()&&!prev_),watching_(open_){if(prev_)prev_->open_=false;active=this;}
    ~Writer(){active=prev_;}
    Writer(const Writer&)=delete;Writer& operator=(const Writer&)=delete;
    bool watches(const void* owner)const noexcept{return open_&&owner_==owner;}
    template<class Map> bool registry_begin(const void* owner,const Map& actual)noexcept{
        if(!open_)return !watching_; // only ordinary unwatched stock writers proceed
        if(owner_!=owner||active!=this||registry_||registry_verified_){open_=false;return false;}
        registry_=persistent_registry(actual);
        if(!registry_){open_=false;return false;}
        try{
            decisions_.resize(registry_->rows.size());entered_.reserve(registry_->rows.size());
            for(std::size_t i=0;i<decisions_.size();++i)decisions_[i].children.reserve(registry_->rows[i].children.size());
        }catch(...){open_=false;return false;}
        return true;
    }
    std::optional<std::size_t> registry_row(const void* owner,std::uint16_t id,std::uintptr_t instance)noexcept{
        if(!open_)return {};
        if(owner_!=owner||active!=this||!registry_){open_=false;return {};}
        const auto i=registry_->index[id];
        if(i<0||registry_->rows[i].instance!=instance){open_=false;return {};}
        return static_cast<std::size_t>(i);
    }
    void root_save(const void* owner,std::uint16_t id,std::uintptr_t instance,bool save)noexcept{
        const auto row=registry_row(owner,id,instance);if(!row)return;
        auto& d=decisions_[*row];if(d.root_save){open_=false;return;}d.root_save=save;
    }
    void root_redundant(const void* owner,std::uint16_t id,std::uintptr_t instance,bool redundant)noexcept{
        const auto row=registry_row(owner,id,instance);if(!row)return;
        auto& d=decisions_[*row];
        if(!d.root_save||!*d.root_save||d.root_redundant){open_=false;return;}d.root_redundant=redundant;
    }
    void object_enter(const void* owner,std::uint16_t id,std::uintptr_t instance)noexcept{
        const auto row=registry_row(owner,id,instance);if(!row)return;
        if(entered_.size()>=decisions_.size()){open_=false;return;}
        entered_.push_back(id); // pre-reserved, no allocation in stock callback
    }
    // Actual CALifeObjectRegistry::save lends its one native actor0 spawn
    // packet to the nested base STATE_Write hook. Not every legacy/common
    // reader requires this extra witness, but a route will never substitute
    // a guessed byte offset for an absent, reentrant or unrelated writer.
    void actor_packet_begin(const void* owner,std::uint16_t id,std::uintptr_t instance,const void* packet)noexcept{
        if(!open_||id!=0||scope_.actor!=id)return;
        if(actor_packet_seen_||!packet||!registry_row(owner,id,instance)||entered_.empty()||entered_.back()!=id){actor_fault();return;}
        actor_packet_seen_=true;actor_packet_=packet;actor_instance_=instance;
    }
    void actor_state_end(const void* packet,std::uint16_t id,std::uintptr_t instance,
                         std::uint32_t end,std::uint16_t holder)noexcept{
        if(!open_||!actor_packet_)return;
        if(packet!=actor_packet_){
            if(instance==actor_instance_)actor_fault(); // same actor, reentrant different packet
            return;
        }
        if(id!=0||instance!=actor_instance_||actor_state_||end<4){actor_fault();return;}
        actor_state_=ActorStateBoundary{end,0,holder};
    }
    void actor_packet_end(const void* owner,std::uint16_t id,std::uintptr_t instance,const void* packet,std::uint32_t size)noexcept{
        if(!open_||id!=0||scope_.actor!=id)return;
        if(actor_packet_fault_||!actor_packet_seen_||actor_packet_complete_||owner!=owner_||
           packet!=actor_packet_||instance!=actor_instance_||!actor_state_||actor_state_->native_end>size){actor_fault();return;}
        actor_state_->packet_size=size;actor_packet_complete_=true;actor_packet_=nullptr;actor_instance_=0;
    }
    void child_save(const void* owner,std::uint16_t parent,std::uintptr_t parent_instance,std::uint16_t child,
                    std::uintptr_t child_instance,bool save)noexcept{
        const auto row=registry_row(owner,parent,parent_instance);if(!row)return;
        const auto& r=registry_->rows[*row];auto& d=decisions_[*row];const auto child_at=registry_->index[child];
        if(d.children.size()>=r.children.size()||r.children[d.children.size()]!=child||
           ((child_at>=0)!=(child_instance!=0))||(child_at>=0&&registry_->rows[child_at].instance!=child_instance)||(!child_instance&&save)){
            open_=false;return;
        }
        d.children.push_back({child,child_instance!=0,save}); // pre-reserved
    }
    template<class Map> bool registry_end(const void* owner,const Map& actual)noexcept{
        if(!open_)return !watching_;
        if(owner_!=owner||active!=this||!registry_||registry_verified_){open_=false;return false;}
        auto after=persistent_registry(actual);
        if(!after||after->rows!=registry_->rows){open_=false;return false;}
        auto expected=observed_persistent(*registry_,decisions_,entered_);
        if(!expected){open_=false;return false;}
        expected_=std::move(*expected);registry_.reset();decisions_.clear();entered_.clear();
        registry_verified_=true;return true;
    }
    void journal(const void* owner,std::size_t first,std::size_t end,std::size_t owners,std::size_t tasks)noexcept{
        if(!open_)return;
        if(owner_!=owner||have_||end<=first||end-first>32u*1024u*1024u||owners>65535||tasks>65535){open_=false;return;}
        have_=true;first_=first;end_=end;owners_=static_cast<std::uint32_t>(owners);tasks_=static_cast<std::uint32_t>(tasks);
    }
    Frozen freeze(const void* data,std::size_t n,std::uint32_t expected,std::uint64_t clock)noexcept{
        if(!open_||!have_||!registry_verified_||active!=this||expected_.size()!=expected)return {};
        open_=false;
        try{
            if(!data||n>512u*1024u*1024u||end_>n)return {};
            const auto* p=static_cast<const std::uint8_t*>(data);detail::View root{p,n};auto f=std::make_shared<Sample>();
            f->party=scope_;f->clock=clock;
            if(actor_packet_complete_&&!actor_packet_fault_)f->actor_state=actor_state_;
            bool roster=false,book=false;
            for(unsigned i=0;root.n;++i){std::uint32_t t{};detail::View v{};
                if(i>=64||!root.next(t,v))return {};
                if(t==2){if(roster||!detail::objects(v,expected,*f))return {};roster=true;}
                if(t==9){const auto offset=static_cast<std::size_t>(v.p-p);
                    if(book||first_<offset||end_>offset+v.n||end_-first_<7)return {};
                    detail::View j{p+first_,end_-first_};if(j.le(4)!=owners_)return {};
                    f->journal={owners_,tasks_,j.n,checkpoint_file::fingerprint(j.p,j.n)};book=true;
                }
            }
            return roster&&book&&same_packet_objects(f->objects,expected_)?f:Frozen{};
        }catch(...){return {};}
    }
};
// These are inserted immediately around the actual original native
// CALifeObjectRegistry::save branches. They only record the result already
// returned by the stock virtual call, never call a script/virtual method.
inline void stock_root_save(const void* owner,std::uint16_t id,std::uintptr_t instance,bool save)noexcept{
    if(active)active->root_save(owner,id,instance,save);
}
inline void stock_root_redundant(const void* owner,std::uint16_t id,std::uintptr_t instance,bool redundant)noexcept{
    if(active)active->root_redundant(owner,id,instance,redundant);
}
inline void stock_object_enter(const void* owner,std::uint16_t id,std::uintptr_t instance)noexcept{
    if(active)active->object_enter(owner,id,instance);
}
inline void stock_actor_packet_begin(const void* owner,std::uint16_t id,std::uintptr_t instance,const void* packet)noexcept{
    if(active)active->actor_packet_begin(owner,id,instance,packet);
}
inline void stock_actor_state_end(const void* packet,std::uint16_t id,std::uintptr_t instance,
                                  std::uint32_t end,std::uint16_t holder)noexcept{
    if(active)active->actor_state_end(packet,id,instance,end,holder);
}
inline void stock_actor_packet_end(const void* owner,std::uint16_t id,std::uintptr_t instance,const void* packet,std::uint32_t size)noexcept{
    if(active)active->actor_packet_end(owner,id,instance,packet,size);
}
inline void stock_child_save(const void* owner,std::uint16_t parent,std::uintptr_t parent_instance,std::uint16_t child,
                             std::uintptr_t child_instance,bool save)noexcept{
    if(active)active->child_save(owner,parent,parent_instance,child,child_instance,save);
}
inline void journal_range(const void* owner,std::size_t a,std::size_t b,std::size_t owners,std::size_t tasks)noexcept{
    if(active)active->journal(owner,a,b,owners,tasks);
}
// The stock registry serializer runs once, even when witnessing is disabled.
template<class Registry,class Stream,class Serialize>
void write_journal(Registry& books,Stream& writer,Serialize&& original){
    auto* const pass=active;
    if(!pass||!pass->watches(&writer)){original();return;}
    const auto first=writer.tell();
    original();
    const auto last=writer.tell();
    const auto& owners=books.objects();std::size_t tasks=0;
    for(const auto& row:owners){
        if(row.second.size()>65535-tasks){tasks=65536;break;}
        tasks+=row.second.size();
    }
    pass->journal(&writer,first,last,owners.size(),tasks);
}
class Ledger {
    party_profile::Guid campaign_{};party_profile::World world_{};std::uint64_t epoch_{},level_{},digest_{};
    std::uint32_t revision_{},last_generation_{};
public:
    std::optional<Proof> seal(const Frozen& f,const Scope& now,const party_profile::Guid& campaign,
        const bootstrap::BaselineId& b,std::uint32_t objects)noexcept{
        if(!f||!now.valid()||!(f->party==now)||campaign==party_profile::Guid{}||now.level!=b.level||
            now.epoch!=b.epoch||!b.generation||!b.receipt||!checkpoint_size::valid_image(b.byte_count)||
            !objects||objects!=f->objects.size())return {};
        const bool same=campaign==campaign_&&world_==now.world&&epoch_==now.epoch&&level_==now.level;
        if(same&&(b.generation<=last_generation_||(digest_!=f->journal.digest&&revision_==UINT32_MAX)))return {};
        revision_=same?(revision_+unsigned(digest_!=f->journal.digest)):1;
        campaign_=campaign;world_=now.world;epoch_=now.epoch;level_=now.level;digest_=f->journal.digest;last_generation_=b.generation;
        return Proof{f,campaign,b,revision_};
    }
};
}
