#pragma once
#include "host_save_baseline.hpp"
#include "oxrmp/dropin_bootstrap.hpp"
#include <bitset>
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
struct Object {std::uint16_t id,parent,spawn;std::uint64_t section;};
struct Journal {std::uint32_t owners{},tasks{};std::uint64_t bytes{},digest{};};
struct Sample {Scope party;std::vector<Object> objects;std::uint64_t object_digest{},clock{};Journal journal;};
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
        if(!packet(body,1,s)||!packet(body,0,update)||!string0(s,63,true,&row.section)||!string0(s,255,false)||s.n<46)return false;
        s.skip(28);row.id=static_cast<std::uint16_t>(s.le(2));s.skip(2);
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
// A single CMemoryWriter, on the same thread, must produce both ranges.
// A recursive save invalidates the outer pass even if the inner save fails.
class Writer;
inline thread_local Writer* active=nullptr;
class Writer {
    const void* owner_;Scope scope_;Writer* prev_;bool open_,have_=false;
    std::size_t first_{},end_{};std::uint32_t owners_{},tasks_{};
public:
    Writer(const void* owner,Scope scope)noexcept:owner_(owner),scope_(std::move(scope)),prev_(active),
        open_(owner&&scope_.valid()&&!prev_){if(prev_)prev_->open_=false;active=this;}
    ~Writer(){active=prev_;}
    Writer(const Writer&)=delete;Writer& operator=(const Writer&)=delete;
    bool watches(const void* owner)const noexcept{return open_&&owner_==owner;}
    void journal(const void* owner,std::size_t first,std::size_t end,std::size_t owners,std::size_t tasks)noexcept{
        if(!open_)return;
        if(owner_!=owner||have_||end<=first||end-first>32u*1024u*1024u||owners>65535||tasks>65535){open_=false;return;}
        have_=true;first_=first;end_=end;owners_=static_cast<std::uint32_t>(owners);tasks_=static_cast<std::uint32_t>(tasks);
    }
    Frozen freeze(const void* data,std::size_t n,std::uint32_t expected,std::uint64_t clock)noexcept{
        if(!open_||!have_||active!=this)return {};
        open_=false;
        try{
            if(!data||n>512u*1024u*1024u||end_>n)return {};
            const auto* p=static_cast<const std::uint8_t*>(data);detail::View root{p,n};auto f=std::make_shared<Sample>();
            f->party=scope_;f->clock=clock;bool roster=false,book=false;
            for(unsigned i=0;root.n;++i){std::uint32_t t{};detail::View v{};
                if(i>=64||!root.next(t,v))return {};
                if(t==2){if(roster||!detail::objects(v,expected,*f))return {};roster=true;}
                if(t==9){const auto offset=static_cast<std::size_t>(v.p-p);
                    if(book||first_<offset||end_>offset+v.n||end_-first_<7)return {};
                    detail::View j{p+first_,end_-first_};if(j.le(4)!=owners_)return {};
                    f->journal={owners_,tasks_,j.n,checkpoint_file::fingerprint(j.p,j.n)};book=true;
                }
            }
            return roster&&book?f:Frozen{};
        }catch(...){return {};}
    }
};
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
