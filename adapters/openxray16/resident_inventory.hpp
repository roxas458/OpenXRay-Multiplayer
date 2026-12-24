#pragma once
#include "oxrmp/personal_profile_store.hpp"
#include "oxrmp/journal.hpp"
#include "oxrmp/resident_links.hpp"
#include <array>
#include <atomic>
#include <cmath>
#include <functional>
#include <memory>
#include <thread>
#include <type_traits>

namespace oxrmp::resident_inventory {
using Point=std::array<float,3>;
struct Scope {Profile target;personal::Guid campaign{};std::uint64_t session{};std::uint32_t world{};};
// Host-local enrollment must prove a durable personal binding separately from
// the current ready socket. No network decoder or implicit first-join here.
struct Enrollment {resident::Link link;personal::Binding key;personal::Record record;};
struct SnapshotMember {personal::Binding key;std::uint32_t expected_revision;personal::State state;};
enum class Origin {new_members,returning_checkpoint};
// One fixed host-authored delivery rule, not a network item/reward command.
// This context does not independently authorize either payment or completion.
struct QuestPayment {JournalKey key;std::uint16_t objective{};std::uint32_t revision{};std::uint64_t sequence{};};
// Repeatable owner-thread witness of the exact bound member / current native
// interaction / still-uncommitted authored quest. It must NOT mutate quest or
// stock actor state. Durable completion belongs to the authoritative quest
// checkpoint; this book's replay ledger protects only its own live scope.
using QuestWitness=std::function<bool(const Scope&,const resident::Link&,const personal::Binding&,const QuestPayment&)>;
// These callbacks are supplied by the host game owner's verified checkpoint
// and enrollment paths, not by a message from a guest. Store checks sidecar
// identity/bytes, but cannot independently attest that the live native world
// really loaded that save or that a socket belongs to a durable member.
using CheckpointWitness=std::function<bool(const Scope&,personal::CheckpointKey)>;
using PairingWitness=std::function<bool(const Scope&,const resident::Link&,const personal::Binding&)>;
inline bool same_checkpoint(personal::CheckpointKey a,personal::CheckpointKey b){
    return a.level==b.level&&a.receipt==b.receipt&&a.byte_count==b.byte_count;
}
inline bool same(const personal::Binding& a,const personal::Binding& b){
    return a.manifest()==b.manifest()&&a.campaign()==b.campaign()&&a.player()==b.player();
}
inline bool finite(const Point& p){for(auto x:p)if(!std::isfinite(x)||std::abs(x)>100000.f)return false;return true;}
inline bool nearby(const Point& a,const Point& b,float radius){
    if(!finite(a)||!finite(b))return false;
    double d=0;for(unsigned i=0;i<3;++i){const auto diff=double(a[i])-b[i];d+=diff*diff;}
    return d<=double(radius)*radius;
}
// Six existing pristine personal-profile consumables; no weapon/upgrade,
// script, ammo, equipped item or arbitrary string is a private stock recipe.
inline constexpr std::array<personal::Kind,6> supplies{{personal::Kind::medkit,personal::Kind::bandage,personal::Kind::antirad,
    personal::Kind::bread,personal::Kind::sausage,personal::Kind::tin}};
// Compatibility policy for the existing one-medkit observer action protocol.
// A richer native catalog can be enabled explicitly without changing that
// protocol or interpreting other typed profile rows as native inventory.
template<class Kit>struct MedkitsOnly {
    static bool supports(personal::Kind k){return k==personal::Kind::medkit;}
    static bool ready(){return Kit::config();}
    static std::unique_ptr<Kit> create(personal::Kind k){return supports(k)?Kit::create():nullptr;}
    static bool valid(const Kit& item,personal::Kind k){return supports(k)&&item.detached();}
};
// One native world per underlying native object domain, even if a different
// supported catalog is selected. Two Books cannot materialize the same
// profiles through a legacy and an expanded policy simultaneously.
template<class Kit>struct Exclusive {static inline std::atomic<bool> owned{false};};
// Book is a host-private owner-thread resource. The real adapter instantiation
// uses actual native CSEs; tests may use a type with the same detached/create contract.
// Ownership changes only by moving the SAME unique native object. Stocks with
// no native representation are NOT constructed and are preserved unchanged in
// the typed snapshot. No game inventory, engine ID, or object escapes this API.
template<class Kit,class Catalog=MedkitsOnly<Kit>>class Book final{
    static constexpr unsigned bag_capacity=32,member_capacity=7,ground_capacity=32;
    using Tag=unsigned char;
    using Guard=std::function<bool(const Scope&)>;
    using Pose=std::function<std::optional<Point>(const resident::Link&)>;
    using Reach=std::function<bool(const Point&,const Point&)>;
public:
    class Member final{
        friend class Book;
        std::weak_ptr<Tag> scope_;
        std::uint64_t serial_{},peer_{};
        Member(const std::shared_ptr<Tag>& scope,std::uint64_t serial,std::uint64_t peer):scope_(scope),serial_(serial),peer_(peer){}
    public: std::uint64_t peer()const noexcept{return peer_;}
    };
    class Carry final{
        friend class Book;
        Member member_;std::uint64_t birth_{},possession_{};personal::Kind kind_{};
        Carry(const Member& who,std::uint64_t birth,std::uint64_t possession,personal::Kind kind):member_(who),birth_(birth),possession_(possession),kind_(kind){}
    public:std::uint64_t instance()const noexcept{return birth_;}personal::Kind kind()const noexcept{return kind_;}
    };
    class QuestReceipt final{
        friend class Book;
        QuestPayment payment_;personal::Guid player_;std::uint64_t consumed_;Carry reward_;
        QuestReceipt(const QuestPayment& payment,personal::Guid player,std::uint64_t consumed,const Carry& reward)noexcept
            :payment_(payment),player_(player),consumed_(consumed),reward_(reward){}
    public:
        const QuestPayment& payment()const noexcept{return payment_;}
        const personal::Guid& player()const noexcept{return player_;}
        std::uint64_t consumed()const noexcept{return consumed_;}
        const Carry& reward()const noexcept{return reward_;}
    };
    class Ground final{
        friend class Book;
        std::weak_ptr<Tag> scope_;std::uint64_t birth_{},possession_{};personal::Kind kind_{};Point position_{};
        Ground(const std::shared_ptr<Tag>& scope,std::uint64_t birth,std::uint64_t possession,personal::Kind kind,const Point& p)
            :scope_(scope),birth_(birth),possession_(possession),kind_(kind),position_(p){}
    public:std::uint64_t instance()const noexcept{return birth_;}personal::Kind kind()const noexcept{return kind_;}const Point& position()const noexcept{return position_;}
    };
    class Snapshot final{
        friend class Book;
        std::weak_ptr<Tag> scope_;std::uint64_t stamp_{};
        std::vector<SnapshotMember> members_;
        Snapshot(const std::shared_ptr<Tag>& scope,std::uint64_t stamp,std::vector<SnapshotMember> members):scope_(scope),stamp_(stamp),members_(std::move(members)){}
    public:const std::vector<SnapshotMember>& members()const noexcept{return members_;}
    };
private:
    struct Slot {
        std::unique_ptr<Kit> object;std::uint64_t birth{},possession{};personal::Kind kind{};
        // One pristine native unit belongs to exactly one persisted stack row.
        // This ID never leaves the private book except inside the typed State.
        std::uint16_t profile_row{};
        bool verified()const{return object&&birth&&possession&&Catalog::supports(kind)&&Catalog::valid(*object,kind);}
    };
    struct Bag {
        std::array<Slot,bag_capacity> slots{};
        unsigned count()const{unsigned n=0;for(const auto& s:slots)if(s.object)++n;return n;}
        unsigned count(personal::Kind kind)const{unsigned n=0;for(const auto& s:slots)if(s.object&&s.kind==kind)++n;return n;}
        Slot* space(){for(auto& s:slots)if(!s.object)return &s;return nullptr;}
        bool verified(const personal::State& state)const{
            std::array<unsigned,personal::capacity> counts{};
            for(const auto& slot:slots)if(slot.object){
                if(!slot.verified()||!slot.profile_row)return false;
                const auto row=std::lower_bound(state.items.begin(),state.items.end(),slot.profile_row,
                    [](const personal::Item& i,std::uint16_t id){return i.id<id;});
                if(row==state.items.end()||row->id!=slot.profile_row||row->kind!=slot.kind)return false;
                ++counts[static_cast<std::size_t>(row-state.items.begin())];
            }
            for(std::size_t i=0;i<state.items.size();++i){
                const auto& row=state.items[i];
                if(counts[i]!=(Catalog::supports(row.kind)?row.count:0u))return false;
            }
            return true;
        }
    };
    struct Row{
        resident::Link link;personal::Binding key;personal::Record baseline;personal::State current;
        std::uint64_t serial{};Bag bag{};
        explicit Row(const Enrollment& e):link(e.link),key(e.key),baseline(e.record),current(e.record.state){}
    };
    struct OnGround {Slot item;};
    const Scope scope_;const Guard guard_,may_change_;const Pose pose_;const Reach reach_;const Origin origin_;
    const std::thread::id thread_=std::this_thread::get_id();
    std::shared_ptr<Tag> tag_;
    std::uint64_t serial_{};
    mutable bool revoked_=false;
    std::optional<personal::CheckpointKey> restore_key_;
    bool restored_=false,exchange_busy_=false;
    // Never evict a completed task in this native scope just to admit another.
    // No persistent authority: the caller must restore its exact quest phase
    // against the same common save before accepting any new authored payment.
    std::array<std::optional<JournalKey>,64> paid_{};
    std::array<std::optional<Row>,member_capacity> rows_{};
    std::array<OnGround,ground_capacity> ground_{};
    bool active()const{
        if(thread_!=std::this_thread::get_id()||revoked_)return false;
        if(!tag_||!scope_.session||!(scope_.world&1)||scope_.campaign==personal::Guid{}||
           !party_profile::is_campaign(scope_.target)||!guard_||!guard_(scope_)||!Catalog::ready()){
            revoked_=true;return false;
        }
        return true;
    }
    bool frozen()const{return active()&&!exchange_busy_&&may_change_&&!may_change_(scope_);}
    bool ready()const{return origin_==Origin::new_members||restored_;}
    bool writable()const{return ready()&&active()&&may_change_&&may_change_(scope_);}
    bool can_change()const{return thread_==std::this_thread::get_id()&&!exchange_busy_&&writable();}
    static unsigned units(const personal::State& s){
        unsigned n=0;for(const auto& i:s.items)if(Catalog::supports(i.kind))n+=i.count;return n;
    }
    static bool verified(const Row& r){return personal::valid(r.current)&&r.bag.verified(r.current)&&r.bag.count()==units(r.current);}
    bool scope_key(const personal::Binding& k)const{return k.campaign()==scope_.campaign&&k.manifest()==scope_.target.manifest;}
    static bool debit(personal::State& next,const Slot& kit){
        if(!kit.verified()||!kit.profile_row)return false;
        auto it=std::find_if(next.items.begin(),next.items.end(),[&](const personal::Item& i){return i.id==kit.profile_row&&i.kind==kit.kind;});
        if(it==next.items.end()||!it->count)return false;
        if(--it->count==0)next.items.erase(it);
        return personal::valid(next);
    }
    static std::optional<std::uint16_t> credit(personal::State& next,personal::Kind kind){
        if(!Catalog::supports(kind))return {};
        auto it=std::find_if(next.items.begin(),next.items.end(),[&](const personal::Item& i){return i.kind==kind&&i.count<1024;});
        std::uint16_t id=1;
        if(it!=next.items.end()){++it->count;id=it->id;}
        else{
            if(next.items.size()>=personal::capacity)return {};
            for(const auto& i:next.items){if(i.id!=id)break;++id;}
            auto dest=std::lower_bound(next.items.begin(),next.items.end(),id,[](const personal::Item& i,std::uint16_t n){return i.id<n;});
            next.items.insert(dest,{id,kind,1,1000,0});
        }
        return personal::valid(next)?std::optional<std::uint16_t>{id}:std::nullopt;
    }
    const Row* row(const Member& m)const{
        if(m.scope_.lock()!=tag_)return nullptr;
        for(const auto& r:rows_)if(r&&r->serial==m.serial_&&r->link.id==m.peer_&&r->link.socket.alive()&&verified(*r))return &*r;
        return nullptr;
    }
    Row* row(const Member& m){return const_cast<Row*>(static_cast<const Book&>(*this).row(m));}
    bool in_reach(const Point& a,const Point& b)const{return nearby(a,b,2.f)&&reach_&&reach_(a,b);}
    std::optional<Point> position(const Row& r)const {
        auto p=pose_?pose_(r.link):std::nullopt;return p&&finite(*p)?p:std::nullopt;
    }
    Slot* carried(Row& r,const Member& who,const Carry& c){
        if(c.member_.scope_.lock()!=tag_||c.member_.serial_!=who.serial_||c.member_.peer_!=who.peer_)return nullptr;
        for(auto& k:r.bag.slots)if(k.object&&k.kind==c.kind_&&k.birth==c.birth_&&k.possession==c.possession_)return &k;
        return nullptr;
    }
    bool enough(std::uint64_t n=1)const noexcept {return serial_<=UINT64_MAX-n;}
    static std::optional<Row> stage(const Enrollment& e,std::uint64_t& serial){
        if(!e.record.revision||!personal::valid(e.record.state)||units(e.record.state)>bag_capacity||
           serial>UINT64_MAX-(1+units(e.record.state)))return {};
        Row staged(e);auto next=serial+1;staged.serial=next;
        for(const auto& row:staged.current.items)if(Catalog::supports(row.kind))for(unsigned i=0;i<row.count;++i){
            auto kit=Catalog::create(row.kind);if(!kit||!Catalog::valid(*kit,row.kind))return {};
            ++next;*staged.bag.space()=Slot{std::move(kit),next,next,row.kind,row.id};
        }
        if(!verified(staged))return {};
        static_assert(std::is_nothrow_move_constructible_v<Row>);
        serial=next;return staged;
    }
public:
    Book(Scope scope,Guard current,Guard changes,Pose pose,Reach reach,Origin origin):scope_(std::move(scope)),guard_(std::move(current)),may_change_(std::move(changes)),pose_(std::move(pose)),reach_(std::move(reach)),origin_(origin){
        // One private owner-thread world per engine process. Never stage a
        // second live book from the same durable data during a failed reload.
        auto tag=std::make_shared<Tag>(0);bool expected=false;
        if(Exclusive<Kit>::owned.compare_exchange_strong(expected,true))tag_=std::move(tag);
    }
    ~Book(){
        if(!tag_)return;
        ground_={};rows_={};tag_.reset();Exclusive<Kit>::owned=false;
    }
    Book(const Book&)=delete;Book& operator=(const Book&)=delete;
    // On reconnect in THIS world preserve unsaved inventory changes; a stale
    // durable baseline must never recreate a kit while someone else holds it.
    std::optional<Member> enroll(const Enrollment& e){
        if(origin_!=Origin::new_members||!can_change()||!scope_key(e.key)||e.link.id<=1||!e.link.socket.alive()||!e.record.revision||
           !personal::valid(e.record.state)||units(e.record.state)>bag_capacity||!enough(1+units(e.record.state)))return {};
        std::optional<Row>* available=nullptr;
        for(auto& r:rows_){
            if(!r){if(!available)available=&r;continue;}
            if(same(r->key,e.key)){
                if(r->baseline.revision!=e.record.revision||!(r->baseline.state==e.record.state)||!verified(*r))return {};
                if(r->link.socket.alive()){
                    if(r->link.id!=e.link.id||!r->link.socket.same(e.link.socket))return {};
                    return Member(tag_,r->serial,r->link.id);
                }
                for(const auto& other:rows_)if(other&&&*other!=&*r&&other->link.socket.alive()&&
                    (other->link.id==e.link.id||other->link.socket.same(e.link.socket)))return {};
                r->link=e.link;r->serial=++serial_;return Member(tag_,r->serial,r->link.id);
            }
            if(r->link.socket.alive()&&(r->link.id==e.link.id||r->link.socket.same(e.link.socket)))return {};
        }
        if(!available)return {}; // retain disconnected participants until common checkpoint/rollback
        auto next=serial_;auto staged=stage(e,next);
        if(!staged||!can_change()||!verified(*staged)||!e.link.socket.alive())return {};
        const auto member=Member(tag_,staged->serial,staged->link.id);available->emplace(std::move(*staged));serial_=next;return member;
    }
    // Returning books have no independent-profile/starter enrollment path.
    // Restore every exact trusted member (even those still disconnected) as
    // one all-or-nothing native group *before* opening changes in this world.
    // Rebuilding only the current socket would silently erase other members
    // at the next save, or give them an old baseline item a second time.
    bool restore_checkpoint(const personal::Store& store,personal::CheckpointKey key,
                            const std::vector<personal::Binding>& roster,const CheckpointWitness& witness){
        if(origin_!=Origin::returning_checkpoint||restored_||!frozen()||!witness||!key.level||!key.receipt||!key.byte_count||
           roster.empty()||roster.size()>member_capacity||!witness(scope_,key))return false;
        if(restore_key_&&!same_checkpoint(*restore_key_,key))return false;
        restore_key_=key; // never change the selected save within this book
        for(std::size_t i=0;i<roster.size();++i){
            if(!scope_key(roster[i])||roster[i].player()==personal::Guid{})return false;
            for(std::size_t j=0;j<i;++j)if(same(roster[i],roster[j]))return false;
        }
        auto saved=store.load_checkpoint(scope_.target,scope_.campaign,key);
        if(saved.status!=personal::Status::restored||saved.members.size()!=roster.size())return false;
        for(const auto& row:saved.members){
            if(!scope_key(row.key)||!row.expected_revision||!personal::valid(row.state)||units(row.state)>bag_capacity||
               std::none_of(roster.begin(),roster.end(),[&](const auto& member){return same(member,row.key);}))return false;
        }
        std::array<std::optional<Row>,member_capacity> staged{};std::uint64_t next=serial_;
        for(std::size_t n=0;n<saved.members.size();++n){
            const auto& row=saved.members[n];
            auto entry=stage(Enrollment{{},row.key,{row.expected_revision,row.state}},next);
            if(!entry)return false;
            staged[n].emplace(std::move(*entry));
        }
        // A scope or receipt can have changed during file IO/native creation.
        // Nothing became visible until both checks and every row succeeded.
        if(!frozen()||!witness(scope_,key))return false;
        for(const auto& row:staged)if(row&&!verified(*row))return false;
        for(const auto& row:rows_)if(row)return false;
        static_assert(std::is_nothrow_move_assignable_v<decltype(rows_)>);
        rows_=std::move(staged);serial_=next;restored_=true;return true;
    }
    // Existing restored rows only. An absent binding is not first arrival.
    // The local host must prove the exact current connection/member pairing;
    // a nickname, claimed GUID or merely having a live socket cannot do so.
    std::optional<Member> enroll_restored(const resident::Link& link,const personal::Binding& key,const PairingWitness& pairing){
        if(origin_!=Origin::returning_checkpoint||!restored_||!can_change()||!scope_key(key)||link.id<=1||!link.socket.alive()||
           !enough()||!pairing||!pairing(scope_,link,key))return {};
        Row* match=nullptr;
        for(auto& row:rows_)if(row){
            if(same(row->key,key))match=&*row;
            else if(row->link.socket.alive()&&(row->link.id==link.id||row->link.socket.same(link.socket)))return {};
        }
        if(!match||!verified(*match))return {};
        if(match->link.socket.alive()){
            if(match->link.id!=link.id||!match->link.socket.same(link.socket))return {};
            return Member(tag_,match->serial,match->link.id);
        }
        if(!can_change()||!link.socket.alive()||!pairing(scope_,link,key))return {};
        match->link=link;match->serial=++serial_;return Member(tag_,match->serial,link.id);
    }
    // Distinguish an actually empty valid bag from an invalid/stale member.
    std::optional<unsigned> count(const Member& m,personal::Kind kind=personal::Kind::medkit)const{
        if(!active()||!ready()||!Catalog::supports(kind))return {};
        const auto* r=row(m);return r?std::optional<unsigned>{r->bag.count(kind)}:std::nullopt;
    }
    // Unknown distinguishes an unmaterialized/unsupported profile type from
    // a proved, empty native stack. No medicine-only viewer sees phantom gear.
    using Counts=std::array<std::optional<unsigned>,supplies.size()>;
    std::optional<Counts> counts(const Member& m)const{
        if(!active()||!ready())return {};
        const auto* r=row(m);if(!r)return {};
        Counts out{};for(std::size_t n=0;n<supplies.size();++n)if(Catalog::supports(supplies[n]))out[n]=r->bag.count(supplies[n]);return out;
    }
    std::vector<Carry> inspect(const Member& m,personal::Kind kind=personal::Kind::medkit)const{
        std::vector<Carry> out;if(!active()||!Catalog::supports(kind))return out;auto* r=row(m);if(!r)return out;
        out.reserve(r->bag.count(kind));for(const auto& k:r->bag.slots)if(k.object&&k.kind==kind)out.push_back(Carry(m,k.birth,k.possession,k.kind));return out;
    }
    std::vector<Ground> visible(const Member& m,personal::Kind kind=personal::Kind::medkit)const{
        std::vector<Ground> out;if(!active()||!Catalog::supports(kind))return out;auto* r=row(m);if(!r)return out;
        const auto p=position(*r);if(!p)return out;
        for(const auto& g:ground_)if(g.item.kind==kind&&g.item.verified()&&!g.item.profile_row&&nearby(*p,g.item.object->position(),32.f))
            out.push_back(Ground(tag_,g.item.birth,g.item.possession,g.item.kind,g.item.object->position()));
        return out;
    }
    std::optional<Carry> transfer(const Member& from,const Carry& before,const Member& to){
        if(!can_change()||!enough())return {};
        auto* src=row(from);auto* dst=row(to);
        if(!src||!dst||src==dst)return {};
        const auto a=position(*src),b=position(*dst);if(!a||!b||!in_reach(*a,*b))return {};
        auto* kit=carried(*src,from,before);auto* slot=dst->bag.space();if(!kit||!slot)return {};
        auto next_from=src->current,next_to=dst->current;
        if(!debit(next_from,*kit))return {};
        const auto dest_row=credit(next_to,kit->kind);if(!dest_row)return {};
        if(!can_change()||!verified(*src)||!verified(*dst)||!src->link.socket.alive()||!dst->link.socket.alive())return {};
        // Preflight and all allocation complete. A single move changes native
        // ownership; both profile copies become visible in the same frame.
        static_assert(std::is_nothrow_move_assignable_v<personal::State>);
        *slot=std::move(*kit);slot->possession=++serial_;slot->profile_row=*dest_row;*kit={};
        src->current=std::move(next_from);dst->current=std::move(next_to);
        return Carry(to,slot->birth,slot->possession,slot->kind);
    }
    // Called only as the final fallible operation of an independently proved
    // authored quest commit. The caller must stage all quest/journal allocations
    // first and publish its prepared completion without callbacks or exceptions
    // in the same owner call after receiving a receipt. A stock Lua task manager
    // is not such a transaction provider. A refusal leaves physical custody and
    // all personal rows intact; no remote input selects section, count or reward.
    std::optional<QuestReceipt> exchange_medkit_for_antirad(const Member& member,const Carry& payment,
                                      const QuestPayment& intent,const QuestWitness& witness){
        constexpr auto spent=personal::Kind::medkit,grant=personal::Kind::antirad;
        if(!can_change()||!enough()||!Catalog::supports(spent)||!Catalog::supports(grant)||!intent.key.task||
           intent.objective||!intent.revision||!intent.sequence||!witness||payment.kind_!=spent)return {};
        auto* owner=row(member);if(!owner||!owner->current.health)return {};
        auto* old=carried(*owner,member,payment);if(!old)return {};
        std::optional<JournalKey>* free=nullptr;
        for(auto& key:paid_){if(key&&*key==intent.key)return {};if(!key&&!free)free=&key;}
        if(!free)return {};
        // The entire stage/revalidate/commit stays in this owner stack. Block
        // nested native custody writes or checkpoint capture from callbacks.
        exchange_busy_=true;
        struct Release {bool& busy;~Release(){busy=false;}}release{exchange_busy_};
        if(!witness(scope_,owner->link,owner->key,intent))return {};
        auto next=owner->current;
        if(!debit(next,*old))return {};
        const auto dest_row=credit(next,grant);if(!dest_row)return {};
        auto reward=Catalog::create(grant);if(!reward||!Catalog::valid(*reward,grant))return {};
        // Re-use the exact vacated bag slot; even a full bag can trade one unit.
        // Both actual objects must still be valid AFTER the final host witness,
        // which may observe a newly expired socket, world or NPC interaction.
        if(!witness(scope_,owner->link,owner->key,intent)||!writable()||!verified(*owner)||
           !owner->link.socket.alive()||!Catalog::valid(*reward,grant)||carried(*owner,member,payment)!=old)return {};
        const auto birth=serial_+1,consumed=old->birth;
        const QuestReceipt receipt(intent,owner->key.player(),consumed,Carry(member,birth,birth,grant));
        static_assert(std::is_nothrow_move_assignable_v<Slot>&&std::is_nothrow_move_assignable_v<personal::State>&&
            std::is_nothrow_copy_constructible_v<QuestReceipt>);
        // Commit performs no allocation/callback/IO. The exact native payment
        // is destroyed and only one verified new native reward takes its place.
        *old=Slot{std::move(reward),birth,birth,grant,*dest_row};owner->current=std::move(next);
        *free=intent.key;serial_=birth;return receipt;
    }
    std::optional<Ground> drop(const Member& owner,const Carry& before){
        if(!can_change()||!enough())return {};
        auto* src=row(owner);if(!src)return {};
        const auto at=position(*src);auto* kit=carried(*src,owner,before);if(!at||!kit)return {};
        for(auto& g:ground_)if(!g.item.object){
            auto state=src->current;if(!debit(state,*kit)||!can_change()||!verified(*src)||!src->link.socket.alive())return {};
            g.item=std::move(*kit);g.item.possession=++serial_;g.item.profile_row=0;g.item.object->place(*at);*kit={};src->current=std::move(state);
            return Ground(tag_,g.item.birth,g.item.possession,g.item.kind,g.item.object->position());
        }
        return {};
    }
    std::optional<Carry> pickup(const Member& owner,const Ground& before){
        if(!can_change()||!enough()||before.scope_.lock()!=tag_)return {};
        auto* dst=row(owner);if(!dst)return {};const auto at=position(*dst);auto* slot=dst->bag.space();if(!at||!slot)return {};
        for(auto& g:ground_)if(g.item.object&&g.item.kind==before.kind_&&g.item.birth==before.birth_&&g.item.possession==before.possession_){
            if(!g.item.verified()||g.item.profile_row||!in_reach(*at,g.item.object->position()))return {};
            auto state=dst->current;const auto dest_row=credit(state,g.item.kind);
            if(!dest_row||!can_change()||!verified(*dst)||!g.item.verified()||!dst->link.socket.alive())return {};
            *slot=std::move(g.item);slot->possession=++serial_;slot->profile_row=*dest_row;slot->object->place({});g={};dst->current=std::move(state);
            return Carry(owner,slot->birth,slot->possession,slot->kind);
        }
        return {};
    }
    // Freeze candidate only when all physical private kits are in a known bag.
    // Uncommitted ground objects are not included in the old stock save; never
    // omit them silently. Include all enrolled members, even disconnected ones.
    std::optional<Snapshot> snapshot()const{
        if(!active()||exchange_busy_||!ready())return {};
        for(const auto& g:ground_)if(g.item.object)return {};
        std::vector<SnapshotMember> out;out.reserve(member_capacity);
        for(const auto& r:rows_)if(r){if(!verified(*r))return {};out.push_back({r->key,r->baseline.revision,r->current});}
        if(out.empty())return {};
        return Snapshot(tag_,serial_,std::move(out));
    }
    bool current(const Snapshot& s)const{
        if(!active()||exchange_busy_||!ready()||s.scope_.lock()!=tag_||s.stamp_!=serial_)return false;
        for(const auto& g:ground_)if(g.item.object)return false;
        for(const auto& row:rows_)if(row&&!verified(*row))return false;
        return true;
    }
    // Use as checkpoint_members<personal::CheckpointMember>(snapshot) after
    // entering the passive common-save fence. No per-person Store::update.
    template<class CheckpointMember>std::optional<std::vector<CheckpointMember>> checkpoint_members(const Snapshot& s)const{
        if(!current(s)||!may_change_||may_change_(scope_))return {};
        std::vector<CheckpointMember> out;out.reserve(s.members_.size());
        for(const auto& m:s.members_)out.push_back({m.key,m.expected_revision,m.state});
        return out;
    }
};
}
