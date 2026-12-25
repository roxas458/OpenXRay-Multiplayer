#pragma once
#include "oxrmp/personal_profile.hpp"
#include "oxrmp/local_lifetime.hpp"
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <mutex>
#include <utility>
#include <vector>

namespace oxrmp::managed_guest_attribution {
// This optional local stock-save annotation is a historical receipt, NOT a
// network event, a stock killer ID, a target lookup, or a quest reward. The
// enclosing verified ALife save contains the actual canonical world changes.
inline constexpr std::uint32_t chunk_tag=0x4154584fu;
inline constexpr std::size_t capacity=8192,header_size=60,row_size=100,checksum_size=8;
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
struct Receipt {
    std::uint64_t ordinal{};
    personal::Guid member{};
    Target target;
    float before{},after{};
    bool alive{};
};
inline bool valid(const Receipt& r)noexcept{
    return r.ordinal&&r.member!=personal::Guid{}&&r.target.valid()&&std::isfinite(r.before)&&r.before>0.f&&r.before<=1.f&&
        std::isfinite(r.after)&&r.after>=-.01f&&r.after<=r.before&&!(r.after==0.f&&std::signbit(r.after))&&r.alive==(r.after>0.f);
}
inline bool operator==(const Receipt& a,const Receipt& b)noexcept{
    return a.ordinal==b.ordinal&&a.member==b.member&&a.target==b.target&&a.before==b.before&&a.after==b.after&&a.alive==b.alive;
}
// Weak native lifetime marks are used only by the live synchronous owner.
// serial is an actual one-shot local stock impact receipt, NOT a client
// sequence/input or a detached trajectory probe. Never serialized.
struct Source {
    lifetime::Mark lease,role,child;
    std::uint64_t serial{};
    lifetime::Mark transaction; // same unique stock PM custody journal; never serialized
    bool valid()const noexcept{return serial&&lease.alive()&&role.alive()&&child.alive()&&transaction.alive()&&
        !lease.same(role)&&!lease.same(child)&&!role.same(child)&&!transaction.same(lease)&&!transaction.same(role)&&!transaction.same(child);}
    bool same_owner(const Source& x)const noexcept{return lease.same(x.lease)&&role.same(x.role);}
    bool same(const Source& x)const noexcept{return valid()&&x.valid()&&same_owner(x)&&child.same(x.child)&&serial==x.serial&&transaction.same(x.transaction);}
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
    Bytes b{'O','X','T','A',1,0,0,0};b.reserve(header_size+row_size*s.entries.size()+checksum_size);
    detail::put_guid(b,s.context.campaign);detail::put_guid(b,s.context.world.spawn);detail::put_guid(b,s.context.world.graph);detail::put(b,s.entries.size(),4);
    for(const auto& r:s.entries){detail::put(b,r.ordinal,8);detail::put_guid(b,r.member);detail::put_target(b,r.target);
        detail::put(b,managed_wound::bits(r.before),4);detail::put(b,managed_wound::bits(r.after),4);detail::put(b,r.alive?1u:0u,1);}
    detail::put(b,detail::checksum(b.data(),b.size()),checksum_size);return b;
}
inline std::optional<Snapshot> decode(const void* ptr,std::size_t n)noexcept{
    try{
        const auto* p=static_cast<const std::uint8_t*>(ptr);constexpr std::array<std::uint8_t,8> signature{'O','X','T','A',1,0,0,0};
        if(!p||n<header_size+row_size+checksum_size||n>header_size+capacity*row_size+checksum_size||!std::equal(signature.begin(),signature.end(),p))return {};
        detail::Reader trailing{p+n-checksum_size,checksum_size};if(trailing.take(checksum_size)!=detail::checksum(p,n-checksum_size))return {};
        detail::Reader r{p+signature.size(),n-signature.size()-checksum_size};Snapshot s{};
        s.context.campaign=detail::guid(r);s.context.world.spawn=detail::guid(r);s.context.world.graph=detail::guid(r);
        const auto count=r.take(4);if(!count||count>capacity||r.n!=row_size*count)return {};
        s.entries.reserve(static_cast<std::size_t>(count));
        for(std::size_t i=0;i<count;++i){Receipt entry{};entry.ordinal=r.take(8);entry.member=detail::guid(r);entry.target=detail::target(r);
            entry.before=managed_wound::value(static_cast<std::uint32_t>(r.take(4)));entry.after=managed_wound::value(static_cast<std::uint32_t>(r.take(4)));
            const auto alive=r.take(1);if(alive>1)return {};entry.alive=alive!=0;s.entries.push_back(entry);}
        return !r.n&&valid(s)?std::optional<Snapshot>(std::move(s)):std::nullopt;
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
    std::optional<Source> last_; // weak lifetime + high water; never an actor ID
    std::optional<Source> retired_history_; // any still-live outgoing owner must actually retire before new history
    std::uint64_t token_{};
    bool broken_=false,loading_=false;
    lifetime::Owner life_;
    mutable std::mutex mutex_;
    bool blocked_unlocked()const noexcept{return broken_||loading_||pending_.has_value();}
    bool has_history_unlocked()const noexcept{return !snapshot_.entries.empty();}
    bool owns(const Attempt& a)const noexcept{return pending_&&a.token_&&pending_->token==a.token_&&life_.mark().same(a.owner_);}
    bool matches_unlocked(const Attempt& a,const personal::Binding& member,const Source& source,const Target& target,float before)const noexcept{
        return owns(a)&&pending_->context.campaign==member.campaign()&&pending_->receipt.member==member.player()&&
            pending_->source.same(source)&&pending_->receipt.target==target&&pending_->receipt.before==before;
    }
    bool committed_unlocked(const Receipt& receipt,const Source& source)const noexcept{
        return !blocked_unlocked()&&last_&&last_->same(source)&&has_history_unlocked()&&snapshot_.entries.back()==receipt;
    }
    void begin_native_load_unlocked()noexcept{
        if(last_&&last_->lease.alive()&&last_->role.alive())retired_history_=last_;
        snapshot_=Snapshot{};pending_.reset();last_.reset();broken_=false;loading_=true;
    } // token_ never resets
public:
    bool blocked()const noexcept{std::lock_guard<std::mutex> lock(mutex_);return blocked_unlocked();}
    bool faulted()const noexcept{std::lock_guard<std::mutex> lock(mutex_);return broken_;}
    bool pending()const noexcept{std::lock_guard<std::mutex> lock(mutex_);return pending_.has_value();}
    bool has_history()const noexcept{std::lock_guard<std::mutex> lock(mutex_);return has_history_unlocked();}
    bool ready(const Context& context)const noexcept{
        std::lock_guard<std::mutex> lock(mutex_);
        return !blocked_unlocked()&&context.valid()&&snapshot_.entries.size()<capacity&&token_!=UINT64_MAX&&
            (!retired_history_||!retired_history_->lease.alive()||!retired_history_->role.alive())&&(!has_history_unlocked()||snapshot_.context==context);
    }
    std::optional<Attempt> begin(const Context& context,const personal::Binding& member,const Source& source,const Target& target,float before)noexcept{
        try{
            const std::lock_guard<std::mutex> lock(mutex_);
            if(blocked_unlocked()||!context.valid()||member.campaign()!=context.campaign||member.player()==context.campaign||!source.valid()||!target.valid()||
               !std::isfinite(before)||before<=0.f||before>1.f||snapshot_.entries.size()>=capacity||token_==UINT64_MAX||
               (has_history_unlocked()&&!(snapshot_.context==context)))return {};
            if(retired_history_){
                if(retired_history_->lease.alive()&&retired_history_->role.alive())return {};
                retired_history_.reset();
            }
            if(last_){
                if(last_->same_owner(source)){if(source.serial<=last_->serial)return {};}
                else if(last_->lease.alive()&&last_->role.alive())return {}; // never replace another still-live native role
            }
            // No vector allocation after the actual stock effect starts.
            if(snapshot_.entries.capacity()==snapshot_.entries.size())snapshot_.entries.reserve((std::min)(capacity,(std::max)(std::size_t(32),snapshot_.entries.size()*2)));
            pending_=Pending{context,source,Receipt{snapshot_.entries.size()+1,member.player(),target,before,before,true},++token_};last_=source;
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
    std::optional<Receipt> commit(Attempt& a,const Context& context,const Source& source,const Target& target,float actual_after,bool actual_alive)noexcept{
        std::lock_guard<std::mutex> lock(mutex_);
        if(!owns(a)||!pending_->mutating)return {};
        if(!(pending_->context==context)||!pending_->source.same(source)||!(pending_->receipt.target==target))return {};
        auto receipt=pending_->receipt;receipt.after=actual_after;receipt.alive=actual_alive;
        if(!valid(receipt)||snapshot_.entries.size()>=snapshot_.entries.capacity())return {};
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
