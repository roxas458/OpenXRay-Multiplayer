#pragma once
#include "oxrmp/personal_profile.hpp"
#include "oxrmp/local_lifetime.hpp"
#include "oxrmp/dropin_bootstrap.hpp"
#include <array>
#include <functional>
#include <mutex>
#include <thread>
namespace oxrmp::guest_story {
// This is an exclusion role, NOT permission to create/admit an actor or call Lua.
// Host actor0 remains the one canonical story owner. No current production installer.
enum class Role{host_participant,local_frontend,managed_host_participant};
// Canonical story ownership has its own identity domain. This is the verified
// local campaign key, NOT a host personal-profile Binding or account ID.
struct StoryOwnerKey{personal::Guid campaign{};};
struct ManagedIdentity{StoryOwnerKey story;std::uint64_t birth{},grant{},role{};const void* row{};};
inline bool operator==(const StoryOwnerKey& a,const StoryOwnerKey& b){return a.campaign==b.campaign;}
inline bool operator==(const ManagedIdentity& a,const ManagedIdentity& b){return a.story==b.story&&a.birth==b.birth&&a.grant==b.grant&&a.role==b.role&&a.row==b.row;}
inline bool same_managed(const std::optional<ManagedIdentity>& a,const std::optional<ManagedIdentity>& b){return a==b;}
struct Scope{
    Role role;
    Profile profile;party_profile::World world;personal::Binding member;personal::Guid story_player;
    std::uint64_t session{},peer{};std::uint32_t generation{};std::uint16_t native_actor{};std::uint32_t native_client{};
    lifetime::Mark scene_life,actor_life,owner_life,lease_life;
    const void* scene{};const void* actor{};const void* object{};const void* info_owner{};const void* inventory{};const void* native_owner{};
    std::optional<ManagedIdentity> managed{};
};
inline bool live(const Scope& s)noexcept{return s.scene_life.alive()&&s.actor_life.alive()&&s.owner_life.alive()&&s.lease_life.alive();}
inline bool host_role(const Scope& s)noexcept{return s.role==Role::host_participant||s.role==Role::managed_host_participant;}
inline bool same_owner_scope(const Scope& a,const Scope& b){
    return a.role==b.role&&a.profile.game==b.profile.game&&a.profile.adapter==b.profile.adapter&&a.profile.protocol==b.profile.protocol&&a.profile.manifest==b.profile.manifest&&
        a.world==b.world&&a.member.manifest()==b.member.manifest()&&a.member.campaign()==b.member.campaign()&&a.member.player()==b.member.player()&&
        a.story_player==b.story_player&&same_managed(a.managed,b.managed)&&a.session==b.session&&a.generation==b.generation&&a.peer==b.peer&&
        a.native_actor==b.native_actor&&a.native_client==b.native_client&&a.scene_life.same(b.scene_life)&&a.actor_life.same(b.actor_life)&&
        a.owner_life.same(b.owner_life)&&a.lease_life.same(b.lease_life)&&a.scene==b.scene&&a.actor==b.actor&&a.object==b.object&&
        a.info_owner==b.info_owner&&a.inventory==b.inventory&&a.native_owner==b.native_owner;
}
inline bool valid(const Scope& s){
    if((!host_role(s)&&s.role!=Role::local_frontend)||!live(s)||!s.session||s.peer<=1||!(s.generation&1u)||
       !s.native_actor||s.native_actor==UINT16_MAX||!s.native_client||s.native_client==UINT32_MAX||!s.world.valid()||
       !s.scene||!s.actor||!s.object||!s.info_owner||!s.inventory||!s.native_owner||s.scene==s.actor||s.scene==s.object||
       s.native_owner==s.inventory||s.native_owner==s.info_owner||s.native_owner==s.actor||s.inventory==s.actor||
       !party_profile::is_campaign(s.profile)||s.member.manifest()!=s.profile.manifest||s.member.campaign()==personal::Guid{}||
       s.member.player()==personal::Guid{})return false;
    if(s.role==Role::managed_host_participant){
        if(!s.managed||s.story_player!=personal::Guid{}||s.managed->story.campaign!=s.member.campaign()||s.member.player()==s.managed->story.campaign||
           !s.managed->birth||!s.managed->grant||!s.managed->role||!s.managed->row||s.managed->row==s.scene||s.managed->row==s.native_owner)return false;
    }else if(s.managed||s.story_player==personal::Guid{}||s.member.player()==s.story_player)return false;
    // Multiple-inheritance base addresses object/info_owner MAY coincide with
    // actor; the actual native installer checks typed casts, not pointer inequality.
    const auto at=s.profile.manifest.rfind(':');
    if(at==std::string::npos||party_profile::manifest(s.world,std::string_view(s.profile.manifest).substr(at+1))!=s.profile.manifest)return false;
    const std::array<lifetime::Mark,4> marks{{s.scene_life,s.actor_life,s.owner_life,s.lease_life}};
    for(std::size_t i=0;i<marks.size();++i)for(std::size_t j=0;j<i;++j)if(marks[i].same(marks[j]))return false;
    return true;
}
// Two protected roles may coexist only as distinct managed bodies in the
// exact same native host scene and canonical campaign. An expired lease is
// not permission to alias the still-protected original actor, owner or ID.
inline bool coexist_managed(const Scope& a,const Scope& b){
    if(a.role!=Role::managed_host_participant||b.role!=Role::managed_host_participant||!a.managed||!b.managed||
       a.session!=b.session||a.generation!=b.generation||a.scene!=b.scene||!a.scene_life.same(b.scene_life)||
       a.profile.game!=b.profile.game||a.profile.adapter!=b.profile.adapter||a.profile.protocol!=b.profile.protocol||
       a.profile.manifest!=b.profile.manifest||!(a.world==b.world)||a.member.campaign()!=b.member.campaign()||
       !(a.managed->story==b.managed->story)||a.member.player()==b.member.player()||a.peer==b.peer||
       a.native_actor==b.native_actor||a.native_client==b.native_client||a.managed->birth==b.managed->birth||a.managed->role==b.managed->role)return false;
    const std::array<const void*,6> left{{a.actor,a.object,a.info_owner,a.inventory,a.native_owner,a.managed->row}};
    const std::array<const void*,6> right{{b.actor,b.object,b.info_owner,b.inventory,b.native_owner,b.managed->row}};
    for(const auto* x:left)for(const auto* y:right)if(x==y)return false;
    const std::array<lifetime::Mark,3> lm{{a.actor_life,a.owner_life,a.lease_life}},rm{{b.actor_life,b.owner_life,b.lease_life}};
    for(const auto& x:lm)for(const auto& y:rm)if(x.same(y))return false;
    return true;
}
class Book final{
public:
    class Ticket final{
        friend class Book;
        const Book* book_{};std::uint64_t serial_{};lifetime::Mark claim_;
        Ticket(const Book* book,std::uint64_t serial,lifetime::Mark claim):book_(book),serial_(serial),claim_(claim){}
    public:
        // Cleanup identity only. Never substitutes for current()/verified():
        // a native proof must be removed even after its weak claim retires.
        bool same_claim_id(const Ticket& rhs)const noexcept{return book_==rhs.book_&&serial_==rhs.serial_;}
    };
    using Witness=std::function<bool(const Scope&)>;
private:
    struct Entry{Scope scope;lifetime::Owner claim_life;std::uint64_t serial{};bool context=false;};
    mutable std::mutex mutex_;
    std::array<std::optional<Entry>,bootstrap::max_managed_guests> entries_{};
    std::uint64_t serial_{};std::thread::id thread_{};bool installing_=false,entering_=false;
    bool any()const noexcept{for(const auto& row:entries_)if(row)return true;return false;}
    bool any_context()const noexcept{for(const auto& row:entries_)if(row&&row->context)return true;return false;}
    const Entry* matches(const Ticket& t)const noexcept{
        if(t.book_!=this||thread_!=std::this_thread::get_id())return nullptr;
        for(const auto& row:entries_)if(row&&row->serial==t.serial_&&row->claim_life.mark().same(t.claim_))return &*row;
        return nullptr;
    }
    Entry* matches(const Ticket& t)noexcept{return const_cast<Entry*>(static_cast<const Book&>(*this).matches(t));}
    bool can_install(const Scope& s)const{
        if(serial_==UINT64_MAX||any_context()||(thread_!=std::thread::id{}&&thread_!=std::this_thread::get_id()))return false;
        bool free=false;for(const auto& row:entries_)if(row){if(!coexist_managed(row->scope,s))return false;}else free=true;
        return free;
    }
    void clear_thread()noexcept{if(!any()&&!installing_&&!entering_)thread_={};}
    // Never hold the administrative mutex around an engine witness. A
    // separate reservation makes re-entrant installs/enters fail closed,
    // preserving the exact same-scene collision checks across the callback.
    struct Operation final{
        Book& book;bool& pending;
        ~Operation(){std::lock_guard<std::mutex> lock(book.mutex_);pending=false;book.clear_thread();}
    };
    bool blocked(const void* receiver,bool owner)const noexcept{
        std::lock_guard<std::mutex> lock(mutex_);
        for(const auto& row:entries_)if(row){
            // A dead lease does not make an extant guest actor ordinary
            // stock. All protected objects stay blocked until native detach.
            const auto& s=row->scope;
            if(row->context||thread_!=std::this_thread::get_id()||s.role==Role::local_frontend||
               (receiver&&receiver==(owner?s.info_owner:s.object)))return true;
        }
        return false;
    }
public:
    Book()=default;Book(const Book&)=delete;Book& operator=(const Book&)=delete;
    bool active()const noexcept{std::lock_guard<std::mutex> lock(mutex_);return any();}
    bool blocked_object(const void* object)const noexcept{return blocked(object,false);}
    bool blocked_owner(const void* owner)const noexcept{return blocked(owner,true);}
    std::optional<Ticket> install(Scope s,const Witness& actual)noexcept{
        try{
            if(!actual||!valid(s))return {};
            {std::lock_guard<std::mutex> lock(mutex_);
             if(installing_||entering_||!can_install(s))return {};
             installing_=true;thread_=std::this_thread::get_id();}
            Operation guard{*this,installing_};
            if(!actual(s)||!valid(s))return {};
            std::lock_guard<std::mutex> lock(mutex_);
            if(!can_install(s)||!live(s))return {};
            for(auto& row:entries_)if(!row){
                lifetime::Owner next;
                row.emplace(Entry{std::move(s),std::move(next),serial_+1,false});
                return Ticket(this,++serial_,row->claim_life.mark());
            }
            return {};
        }catch(...){return {};}
    }
    std::optional<Scope> current(const Ticket& ticket)const{
        std::lock_guard<std::mutex> lock(mutex_);
        const auto* row=matches(ticket);return row?std::optional<Scope>(row->scope):std::nullopt;
    }
    // Read-only actual role proof. Witness may invalidate/reenter; never
    // return an old ticket or lease after external/native verification.
    std::optional<Scope> verified(const Ticket& ticket,const Witness& actual)const noexcept{
        try{
            auto s=current(ticket);if(!s||!actual||!valid(*s)||!actual(*s))return {};
            auto again=current(ticket);return again&&valid(*again)&&same_owner_scope(*s,*again)?std::move(again):std::nullopt;
        }catch(...){return {};}
    }
    // Explicit participant script context only as an EXTRA exclusion. At
    // most one context for the entire party; it blocks even actor-zero stock
    // calls. A motion-only proof still cannot enter this context.
    bool enter(const Ticket& ticket,const Witness& actual)noexcept{
        try{
            auto s=current(ticket);if(!s||!actual||!live(*s))return false;
            {std::lock_guard<std::mutex> lock(mutex_);if(!matches(ticket)||any_context()||entering_||installing_)return false;entering_=true;}
            Operation guard{*this,entering_};
            if(!actual(*s))return false;
            std::lock_guard<std::mutex> lock(mutex_);auto* row=matches(ticket);
            if(!row||any_context()||!live(row->scope))return false;
            row->context=true;return true;
        }catch(...){return false;}
    }
    void leave(const Ticket& ticket)noexcept{std::lock_guard<std::mutex> lock(mutex_);if(auto* row=matches(ticket))row->context=false;}
    // Actual scene/registry and actor-lifetime proof REQUIRED. Merely expired
    // control, disconnected socket or new owner cannot resume stock callbacks.
    bool release(const Ticket& ticket,const Witness& detached)noexcept{
        try{
            auto s=current(ticket);if(!s||s->actor_life.alive()||!detached||!detached(*s))return false;
            std::lock_guard<std::mutex> lock(mutex_);
            const auto* selected=matches(ticket);
            if(!selected||any_context()||entering_||selected->scope.actor_life.alive())return false;
            for(auto& row:entries_)if(row&& &*row==selected){row.reset();clear_thread();return true;}
            return false;
        }catch(...){return false;}
    }
};
}
