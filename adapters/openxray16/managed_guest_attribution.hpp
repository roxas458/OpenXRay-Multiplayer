#pragma once
#include "oxrmp/personal_profile.hpp"
#include "oxrmp/local_lifetime.hpp"
#include "oxrmp/dropin_bootstrap.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <mutex>
#include <utility>
#include <vector>

namespace oxrmp::managed_projectile_native {class TargetReceiver;}
namespace oxrmp::managed_guest_attribution {
// This optional local stock-save annotation is a historical receipt, NOT a
// network event, a stock killer ID, a target lookup, or a quest reward. The
// enclosing verified ALife save contains the actual canonical world changes.
inline constexpr std::uint32_t chunk_tag=0x4154584fu;
inline constexpr std::size_t capacity=8192,header_size=60,row_size=100,death_row_size=row_size+13,checksum_size=8;
using Bytes=std::vector<std::uint8_t>;
struct Context {
    party_profile::World world;
    personal::Guid campaign{};
    bool valid()const noexcept{return world.valid()&&campaign!=personal::Guid{};}
};
inline bool operator==(const Context& a,const Context& b)noexcept{return a.world==b.world&&a.campaign==b.campaign;}
// Native census incarnation and stock spawn/section are evidence of the
// exact historical target at commit, not an address or an ID to resolve in
// another live scene. The enclosing receipt ordinal distinguishes a new
// history even after a process restarts with reused local counters.
struct Target {
    std::uint64_t epoch{},level{},scene{},load{},incarnation{},section{};
    std::uint32_t generation{},frame{};
    std::uint16_t spawn=UINT16_MAX;
    std::uint8_t kind{};
    std::uint64_t destroy_revision{};
    bool valid()const noexcept{return epoch&&level&&scene&&load&&incarnation&&section&&generation&&(generation&1u)&&frame&&destroy_revision&&(kind==1||kind==2);}
};
inline bool operator==(const Target& a,const Target& b)noexcept{
    return a.epoch==b.epoch&&a.level==b.level&&a.scene==b.scene&&a.load==b.load&&a.incarnation==b.incarnation&&a.section==b.section&&
        a.generation==b.generation&&a.frame==b.frame&&a.spawn==b.spawn&&a.kind==b.kind&&a.destroy_revision==b.destroy_revision;
}
// Exact original native CEntity level-death stamp and matching canonical
// CSE/ALife game-death stamp. Unknown legacy terminal rows stay unknown.
struct NativeDeath {
    std::uint64_t game_time{};
    std::uint32_t level_time{};
    bool valid()const noexcept{return game_time&&level_time;}
};
inline bool operator==(const NativeDeath& a,const NativeDeath& b)noexcept{return a.game_time==b.game_time&&a.level_time==b.level_time;}
struct Receipt {
    std::uint64_t ordinal{};
    personal::Guid member{};
    Target target;
    float before{},after{};
    bool alive{};
    std::optional<NativeDeath> death{};
};
inline bool valid(const Receipt& r)noexcept{
    return r.ordinal&&r.member!=personal::Guid{}&&r.target.valid()&&std::isfinite(r.before)&&r.before>0.f&&r.before<=1.f&&
        std::isfinite(r.after)&&(r.death?(!r.alive&&r.after==-1.f&&r.death->valid()):r.after>=-.01f)&&r.after<=r.before&&!(r.after==0.f&&std::signbit(r.after))&&r.alive==(r.after>0.f);
}
inline bool operator==(const Receipt& a,const Receipt& b)noexcept{
    return a.ordinal==b.ordinal&&a.member==b.member&&a.target==b.target&&a.before==b.before&&a.after==b.after&&a.alive==b.alive&&a.death==b.death;
}
// Weak native lifetime marks are used only by the live synchronous owner.
// serial is an actual one-shot local stock impact receipt, NOT a client
// sequence/input or a detached trajectory probe. Never serialized.
enum class SourceDomain : std::uint8_t { gear=1,flight=2 };
struct Source {
    lifetime::Mark lease,role,child;
    std::uint64_t serial{};
    lifetime::Mark transaction; // live gear journal or exact paid native flight; never serialized
    SourceDomain domain=SourceDomain::gear;
    bool valid()const noexcept{return (domain==SourceDomain::gear||domain==SourceDomain::flight)&&serial&&lease.alive()&&role.alive()&&child.alive()&&transaction.alive()&&
        !lease.same(role)&&!lease.same(child)&&!role.same(child)&&!transaction.same(lease)&&!transaction.same(role)&&!transaction.same(child);}
    bool same_owner(const Source& x)const noexcept{return lease.same(x.lease)&&role.same(x.role);}
    bool same(const Source& x)const noexcept{return valid()&&x.valid()&&same_owner(x)&&child.same(x.child)&&serial==x.serial&&domain==x.domain&&transaction.same(x.transaction);}
};
// A transient typed verification receipt, never stored in the save or
// network. Only TargetReceiver can seal the actual local+CSE/ALife readback.
class NativeDeathWitness final {
    friend class ::oxrmp::managed_projectile_native::TargetReceiver;
    NativeDeath observation_;
    Source source_;
    Target target_;
    NativeDeathWitness(NativeDeath observation,const Source& source,const Target& target)noexcept:
        observation_(observation),source_(source),target_(target){}
public:
    bool matches(const Source& source,const Target& target)const noexcept{
        return observation_.valid()&&source_.same(source)&&target_==target;
    }
    const NativeDeath& observation()const noexcept{return observation_;}
};
struct Snapshot {
    Context context;
    std::vector<Receipt> entries;
};
inline bool valid(const Snapshot& s)noexcept{
    if(!s.context.valid()||s.entries.empty()||s.entries.size()>capacity)return false;
    for(std::size_t i=0;i<s.entries.size();++i){const auto& r=s.entries[i];if(!valid(r)||r.ordinal!=i+1||r.member==s.context.campaign)return false;}
    return true;
}
namespace detail {
inline void put(Bytes& out,std::uint64_t value,unsigned n){for(unsigned i=0;i<n;++i){out.push_back(static_cast<std::uint8_t>(value));value>>=8;}}
inline std::uint64_t checksum(const std::uint8_t* p,std::size_t n)noexcept{auto h=UINT64_C(14695981039346656037);while(n--){h^=*p++;h*=UINT64_C(1099511628211);}return h;}
struct Reader {
    const std::uint8_t* p;std::size_t n;
    std::uint64_t take(unsigned count)noexcept{std::uint64_t out=0;for(unsigned i=0;i<count;++i)out|=std::uint64_t(*p++)<<(i*8);n-=count;return out;}
};
inline void put_guid(Bytes& b,personal::Guid id){for(auto x:id)put(b,x,8);}
inline personal::Guid guid(Reader& r)noexcept{return {r.take(8),r.take(8)};}
inline void put_target(Bytes& b,const Target& t){for(auto x:{t.epoch,t.level,t.scene,t.load,t.incarnation,t.section})put(b,x,8);put(b,t.generation,4);put(b,t.frame,4);put(b,t.spawn,2);put(b,t.kind,1);put(b,t.destroy_revision,8);}
inline Target target(Reader& r)noexcept{
    Target t{r.take(8),r.take(8),r.take(8),r.take(8),r.take(8),r.take(8),static_cast<std::uint32_t>(r.take(4)),static_cast<std::uint32_t>(r.take(4)),static_cast<std::uint16_t>(r.take(2)),static_cast<std::uint8_t>(r.take(1)),r.take(8)};return t;
}
}
inline Bytes encode(const Snapshot& s){
    if(!valid(s))return {};
    const bool witnessed=std::any_of(s.entries.begin(),s.entries.end(),[](const Receipt& r){return r.death.has_value();});
    Bytes b{'O','X','T','A',static_cast<std::uint8_t>(witnessed?2:1),0,0,0};b.reserve(header_size+(witnessed?death_row_size:row_size)*s.entries.size()+checksum_size);
    detail::put_guid(b,s.context.campaign);detail::put_guid(b,s.context.world.spawn);detail::put_guid(b,s.context.world.graph);detail::put(b,s.entries.size(),4);
    for(const auto& r:s.entries){detail::put(b,r.ordinal,8);detail::put_guid(b,r.member);detail::put_target(b,r.target);
        detail::put(b,managed_wound::bits(r.before),4);detail::put(b,managed_wound::bits(r.after),4);detail::put(b,r.alive?1u:0u,1);
        if(witnessed){const auto death=r.death.value_or(NativeDeath{});detail::put(b,r.death.has_value()?1u:0u,1);
            detail::put(b,death.game_time,8);detail::put(b,death.level_time,4);}
    }
    detail::put(b,detail::checksum(b.data(),b.size()),checksum_size);return b;
}
inline std::optional<Snapshot> decode(const void* ptr,std::size_t n)noexcept{
    try{
        const auto* p=static_cast<const std::uint8_t*>(ptr);constexpr std::array<std::uint8_t,4> magic{'O','X','T','A'};
        if(!p||n<header_size+row_size+checksum_size||n>header_size+capacity*death_row_size+checksum_size||!std::equal(magic.begin(),magic.end(),p)||
           (p[4]!=1&&p[4]!=2)||p[5]||p[6]||p[7])return {};
        const bool witnessed=p[4]==2;bool any_witness=false;
        detail::Reader trailing{p+n-checksum_size,checksum_size};if(trailing.take(checksum_size)!=detail::checksum(p,n-checksum_size))return {};
        detail::Reader r{p+8,n-8-checksum_size};Snapshot s{};
        s.context.campaign=detail::guid(r);s.context.world.spawn=detail::guid(r);s.context.world.graph=detail::guid(r);
        const auto count=r.take(4);if(!count||count>capacity||r.n!=(witnessed?death_row_size:row_size)*count)return {};
        s.entries.reserve(static_cast<std::size_t>(count));
        for(std::size_t i=0;i<count;++i){Receipt entry{};entry.ordinal=r.take(8);entry.member=detail::guid(r);entry.target=detail::target(r);
            entry.before=managed_wound::value(static_cast<std::uint32_t>(r.take(4)));entry.after=managed_wound::value(static_cast<std::uint32_t>(r.take(4)));
            const auto alive=r.take(1);if(alive>1)return {};entry.alive=alive!=0;
            if(witnessed){const auto flag=r.take(1);const NativeDeath death{r.take(8),static_cast<std::uint32_t>(r.take(4))};
                if(flag==1){entry.death=death;any_witness=true;}
                else if(flag||death.game_time||death.level_time)return {};
            }
            s.entries.push_back(entry);
        }
        return !r.n&&(!witnessed||any_witness)&&valid(s)?std::optional<Snapshot>(std::move(s)):std::nullopt;
    }catch(...){return {};}
}
enum class Load { absent,present,broken };
struct Read {Load state=Load::broken;std::optional<Snapshot> snapshot;};
// Bounded optional stock root chunk reader. Old saves and unrelated original
// tags are untouched. No native object registry construction or deserialization.
inline Read inspect_root(const void* ptr,std::size_t n)noexcept{
    if(!ptr||!n||n>512u*1024u*1024u)return {};
    detail::Reader r{static_cast<const std::uint8_t*>(ptr),n};Read out{Load::absent,{}};
    for(unsigned chunks=0;r.n;++chunks){
        if(chunks>=64||r.n<8)return {};
        const auto raw=r.take(4),size=r.take(4);if(size>r.n)return {};
        if((raw&0x7fffffffu)==chunk_tag){
            if(raw!=chunk_tag||out.state!=Load::absent)return {};
            out.snapshot=decode(r.p,static_cast<std::size_t>(size));if(!out.snapshot)return {};out.state=Load::present;
        }
        r.p+=size;r.n-=static_cast<std::size_t>(size);
    }
    return out;
}
class Ledger;
class Attempt final {
    friend class Ledger;
    std::uint64_t token_{};lifetime::Mark owner_;
    Attempt(std::uint64_t token,lifetime::Mark owner)noexcept:token_(token),owner_(std::move(owner)){}
public:
    Attempt(Attempt&& a)noexcept:token_(std::exchange(a.token_,0)),owner_(std::move(a.owner_)){}
    Attempt(const Attempt&)=delete;
};
struct Fault {Context context;Target target;};
// One synchronous native owner transaction. It reserves durable capacity
// before any native mutation, so native success never depends on a later
// allocation. A missing final proof after begin must fence the shared writer.
// A full history refuses a new admission BEFORE any stock mutation.
class Ledger final {
    struct Pending {Context context;Source source;Receipt receipt;std::uint64_t token;bool mutating=false;};
    Snapshot snapshot_;
    std::optional<Pending> pending_;
    struct OwnerHistory{personal::Guid member;Source source;};
    // Each living native role has its OWN impact serial high water. The
    // single global pending transaction and receipt ordinal remain shared.
    std::array<std::optional<OwnerHistory>,bootstrap::max_managed_guests> owners_{};
    std::optional<Source> last_; // exact most recent synchronous release only
    std::array<lifetime::Mark,bootstrap::max_managed_guests> outgoing_roles_{};
    bool outgoing_overflow_{}; // impossible under the ordinary role cap; fail closed if violated
    std::uint64_t token_{};
    bool broken_=false,loading_=false;
    lifetime::Owner life_;
    mutable std::mutex mutex_;
    bool blocked_unlocked()const noexcept{return broken_||loading_||pending_.has_value();}
    bool has_history_unlocked()const noexcept{return !snapshot_.entries.empty();}
    static bool live(const OwnerHistory& row)noexcept{return row.source.role.alive()||row.source.lease.alive();}
    bool outgoing_live()const noexcept{
        return outgoing_overflow_||std::any_of(outgoing_roles_.begin(),outgoing_roles_.end(),[](const auto& role){return role.alive();});
    }
    bool ready_unlocked(const Context& context)const noexcept{
        return !blocked_unlocked()&&context.valid()&&snapshot_.entries.size()<capacity&&token_!=UINT64_MAX&&
            !outgoing_live()&&(!has_history_unlocked()||snapshot_.context==context);
    }
    // A disconnected socket alone is not proof its physical role retired.
    // The old exact member stays blocked until that native role mark dies.
    std::optional<OwnerHistory>* owner_slot(const personal::Binding& member,const Source& source)noexcept{
        std::optional<OwnerHistory>* chosen=nullptr;std::optional<OwnerHistory>* free=nullptr;
        for(auto& row:owners_){
            if(row&&!live(*row))row.reset();
            if(!row){if(!free)free=&row;continue;}
            if(row->source.same_owner(source)){
                if(chosen||row->member!=member.player()||source.serial<=row->source.serial)return nullptr;
                chosen=&row;continue;
            }
            // A fresh role under the same retained exact lease/member may
            // start its own counters only after actual old role retirement.
            if(row->source.lease.same(source.lease)&&!row->source.role.alive()&&row->member==member.player()){
                if(chosen)return nullptr;chosen=&row;continue;
            }
            const std::array<lifetime::Mark,4> old{{row->source.lease,row->source.role,row->source.child,row->source.transaction}};
            const std::array<lifetime::Mark,4> next{{source.lease,source.role,source.child,source.transaction}};
            if(row->member==member.player())return nullptr;
            for(const auto& a:old)for(const auto& b:next)if(a.same(b))return nullptr;
        }
        return chosen?chosen:free;
    }
    bool owns(const Attempt& a)const noexcept{return pending_&&a.token_&&pending_->token==a.token_&&life_.mark().same(a.owner_);}
    bool matches_unlocked(const Attempt& a,const personal::Binding& member,const Source& source,const Target& target,float before)const noexcept{
        return owns(a)&&pending_->context.campaign==member.campaign()&&pending_->receipt.member==member.player()&&
            pending_->source.same(source)&&pending_->receipt.target==target&&pending_->receipt.before==before;
    }
    bool committed_unlocked(const Receipt& receipt,const Source& source)const noexcept{
        return !blocked_unlocked()&&last_&&last_->same(source)&&has_history_unlocked()&&snapshot_.entries.back()==receipt;
    }
    void begin_native_load_unlocked()noexcept{
        // Preserve EVERY outgoing actual role until its native retirement,
        // even if the socket already expired or the stock loader entered
        // twice (reader entry followed by exact decoded root staging).
        for(auto& row:owners_)if(row){
            const auto role=row->source.role;
            if(role.alive()&&std::none_of(outgoing_roles_.begin(),outgoing_roles_.end(),[&](const auto& old){return old.same(role);})){
                auto free=std::find_if(outgoing_roles_.begin(),outgoing_roles_.end(),[](const auto& old){return !old.alive();});
                if(free==outgoing_roles_.end())outgoing_overflow_=true;else *free=role;
            }
            row.reset();
        }
        snapshot_=Snapshot{};pending_.reset();last_.reset();broken_=false;loading_=true;
    } // token_ never resets
public:
    bool blocked()const noexcept{std::lock_guard<std::mutex> lock(mutex_);return blocked_unlocked();}
    bool faulted()const noexcept{std::lock_guard<std::mutex> lock(mutex_);return broken_;}
    bool pending()const noexcept{std::lock_guard<std::mutex> lock(mutex_);return pending_.has_value();}
    bool has_history()const noexcept{std::lock_guard<std::mutex> lock(mutex_);return has_history_unlocked();}
    bool ready(const Context& context)const noexcept{
        std::lock_guard<std::mutex> lock(mutex_);
        return ready_unlocked(context);
    }
    bool ready(const Context& context,const personal::Binding& member,const lifetime::Mark& lease)const noexcept{
        std::lock_guard<std::mutex> lock(mutex_);
        if(!ready_unlocked(context)||member.campaign()!=context.campaign||member.player()==context.campaign||!lease.alive())return false;
        bool free=false,matched=false;
        for(const auto& row:owners_){
            if(!row||!live(*row)){free=true;continue;}
            if(row->source.lease.same(lease)){
                if(matched||row->member!=member.player())return false;
                matched=true;
            }else if(row->member==member.player()||row->source.role.same(lease)||row->source.child.same(lease)||row->source.transaction.same(lease))return false;
        }
        return matched||free;
    }
    std::optional<Attempt> begin(const Context& context,const personal::Binding& member,const Source& source,const Target& target,float before)noexcept{
        try{
            const std::lock_guard<std::mutex> lock(mutex_);
            if(!ready_unlocked(context)||member.campaign()!=context.campaign||member.player()==context.campaign||!source.valid()||!target.valid()||
               !source.serial||!std::isfinite(before)||before<=0.f||before>1.f)return {};
            auto* slot=owner_slot(member,source);if(!slot)return {};
            // No vector allocation after the actual stock effect starts.
            if(snapshot_.entries.capacity()==snapshot_.entries.size())snapshot_.entries.reserve((std::min)(capacity,(std::max)(std::size_t(32),snapshot_.entries.size()*2)));
            pending_=Pending{context,source,Receipt{snapshot_.entries.size()+1,member.player(),target,before,before,true},++token_};
            slot->emplace(OwnerHistory{member.player(),source});last_=source;
            return Attempt(token_,life_.mark());
        }catch(...){return {};}
    }
    std::optional<Context> context(const Attempt& a)const noexcept{std::lock_guard<std::mutex> lock(mutex_);return owns(a)?std::optional<Context>(pending_->context):std::nullopt;}
    bool matches(const Attempt& a,const personal::Binding& member,const Source& source,const Target& target,float before)const noexcept{
        std::lock_guard<std::mutex> lock(mutex_);
        return matches_unlocked(a,member,source,target,before);
    }
    // The real target receiver alone crosses this boundary directly before
    // its first stock health/power mutation. A merely reserved impact may
    // be cancelled; a partially applied one may NEVER become a denied retry.
    bool enter_native_mutation(Attempt& a,const personal::Binding& member,const Source& source,const Target& target,float before)noexcept{
        std::lock_guard<std::mutex> lock(mutex_);
        if(!matches_unlocked(a,member,source,target,before)||pending_->mutating)return false;
        pending_->mutating=true;return true;
    }
    bool cancel(Attempt& a)noexcept{
        std::lock_guard<std::mutex> lock(mutex_);
        if(!owns(a)||pending_->mutating)return false;
        pending_.reset();a.token_=0;return true; // signed local serial stays spent, no stock effect
    }
    // The local native receiver MUST reborrow the same actual source and
    // canonical target, then call this only after verified stock readback.
    // Death is representable as history only if native readback proves it;
    // no stock Die/GE_HIT operation or inference from a probe is reachable.
    std::optional<Receipt> commit(Attempt& a,const Context& context,const Source& source,const Target& target,float actual_after,bool actual_alive,const std::optional<NativeDeath>& death={})noexcept{
        std::lock_guard<std::mutex> lock(mutex_);
        if(!owns(a)||!pending_->mutating)return {};
        if(!(pending_->context==context)||!pending_->source.same(source)||!(pending_->receipt.target==target))return {};
        auto receipt=pending_->receipt;receipt.after=actual_after;receipt.alive=actual_alive;receipt.death=death;
        if((!actual_alive&&!death)||!valid(receipt)||snapshot_.entries.size()>=snapshot_.entries.capacity())return {};
        snapshot_.context=context;snapshot_.entries.push_back(receipt);pending_.reset();a.token_=0;return receipt;
    }
    std::optional<Fault> fault(Attempt& a)noexcept{
        std::lock_guard<std::mutex> lock(mutex_);
        if(!owns(a))return {};
        Fault f{pending_->context,pending_->receipt.target};pending_.reset();a.token_=0;broken_=true;return f;
    }
    std::optional<Context> committed_context(const Receipt& receipt,const Source& source)const noexcept{
        std::lock_guard<std::mutex> lock(mutex_);return committed_unlocked(receipt,source)?std::optional<Context>(snapshot_.context):std::nullopt;
    }
    // The final gear-journal release itself may fail. Only an exact live
    // still-owned transaction for this just-committed receipt can poison it.
    // A prior role, retired mark or another source cannot freeze a new world.
    std::optional<Fault> fault_committed(const Receipt& receipt,const Source& source)noexcept{
        std::lock_guard<std::mutex> lock(mutex_);if(!committed_unlocked(receipt,source))return {};
        broken_=true;return Fault{snapshot_.context,receipt.target};
    }
    std::optional<Bytes> writer(const std::optional<Context>& current)const noexcept{
        try{
            const std::lock_guard<std::mutex> lock(mutex_);
            if(blocked_unlocked())return {};
            if(!has_history_unlocked())return Bytes{}; // older untouched stock saves need no chunk
            if(!current||!(snapshot_.context==*current))return {};
            auto bytes=encode(snapshot_);if(bytes.empty())return {};return bytes;
        }catch(...){return {};}
    }
    void begin_native_load()noexcept{std::lock_guard<std::mutex> lock(mutex_);begin_native_load_unlocked();}
    bool restore(Read image,const std::optional<Context>& actual)noexcept{
        std::lock_guard<std::mutex> lock(mutex_);
        if(!loading_)return false;
        loading_=false;
        if(image.state==Load::absent&&!image.snapshot)return true;
        if(image.state!=Load::present||!image.snapshot||!actual||!(image.snapshot->context==*actual)||!valid(*image.snapshot)){broken_=true;return false;}
        snapshot_=std::move(*image.snapshot);return true;
    }
    void new_native_game()noexcept{std::lock_guard<std::mutex> lock(mutex_);begin_native_load_unlocked();loading_=false;}
};
// Stock load can complete before the transport owner thread is active. The
// protected ledger is process-local, not thread-local, so the real loaded
// history survives that hand-off without retaining any native actor pointer.
inline Ledger& ledger(){static Ledger value;return value;}
// Only ALife load entry/decoded root/completed actual graph call these. No
// network reset/fence/reconnect can clear the historical receipt or a fault.
inline Read& staged(){static Read value;return value;} // serial stock native load callbacks only
inline void begin_native_load()noexcept{ledger().begin_native_load();staged()={};}
inline void stage_loaded(const void* bytes,std::size_t n)noexcept{ledger().begin_native_load();staged()=inspect_root(bytes,n);}
inline bool complete_native_load(const std::optional<Context>& actual)noexcept{const bool ok=ledger().restore(std::move(staged()),actual);staged()={};return ok;}
inline void new_native_game()noexcept{ledger().new_native_game();staged()={};}
}
