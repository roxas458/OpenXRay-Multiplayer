#pragma once
#include "journal_view.hpp"
#include "oxrmp/endpoint.hpp"
#include <array>
#include <functional>
#include <thread>

namespace oxrmp::guest_diary {
// Integration contract ONLY: the future native gameplay owner must obtain
// this scope from actual registered guest actor, independent inventory/owner,
// current control+view, matching campaign world, and active admission lease.
// A normal wire Ready or pending OJ/NPSB/Prepared resource cannot mint a scope.
// No host story task manager or CGameTask is involved in this presentation.
enum class Role { other,prepared_observer,admitted_guest };
struct Scope {
    Role role;
    Profile profile;
    party_profile::World world;
    personal::Binding member;
    personal::Guid story_player;
    std::uint64_t peer{};
    std::uint32_t generation{};
    std::uint16_t native_actor{};
    std::uint32_t native_client{};
    lifetime::Mark socket,scene_life,actor_life,owner_life,lease_life;
    const void* scene{};
    const void* actor{};
    const void* owner{};
    const void* inventory{};
};
inline bool same_profile(const Profile& a,const Profile& b)noexcept{
    return a.game==b.game&&a.protocol==b.protocol&&a.adapter==b.adapter&&a.manifest==b.manifest;
}
inline bool valid(const Scope& s){
    if(s.role!=Role::admitted_guest||s.peer<=1||!(s.generation&1u)||!s.native_actor||s.native_actor==UINT16_MAX||
       !s.native_client||s.native_client==UINT32_MAX||!party_profile::is_campaign(s.profile)||!s.world.valid()||
       s.member.manifest()!=s.profile.manifest||s.member.campaign()==personal::Guid{}||s.member.player()==personal::Guid{}||
       s.story_player==personal::Guid{}||s.story_player==s.member.player())return false;
    const auto at=s.profile.manifest.rfind(':');
    if(at==std::string::npos||party_profile::manifest(s.world,std::string_view(s.profile.manifest).substr(at+1))!=s.profile.manifest)return false;
    const std::array<lifetime::Mark,5> marks{{s.socket,s.scene_life,s.actor_life,s.owner_life,s.lease_life}};
    for(std::size_t i=0;i<marks.size();++i){
        if(!marks[i].alive())return false;
        for(std::size_t j=0;j<i;++j)if(marks[i].same(marks[j]))return false;
    }
    const std::array<const void*,4> objects{{s.scene,s.actor,s.owner,s.inventory}};
    for(std::size_t i=0;i<objects.size();++i){
        if(!objects[i])return false;
        for(std::size_t j=0;j<i;++j)if(objects[i]==objects[j])return false;
    }
    return true;
}
inline bool same_identity(const Scope& a,const Scope& b)noexcept{
    return a.role==b.role&&same_profile(a.profile,b.profile)&&a.world==b.world&&a.member.manifest()==b.member.manifest()&&
        a.member.campaign()==b.member.campaign()&&a.member.player()==b.member.player()&&a.story_player==b.story_player&&
        a.peer==b.peer&&a.generation==b.generation&&a.native_actor==b.native_actor&&a.native_client==b.native_client&&
        a.socket.same(b.socket)&&a.scene_life.same(b.scene_life)&&a.actor_life.same(b.actor_life)&&a.owner_life.same(b.owner_life)&&
        a.lease_life.same(b.lease_life)&&a.scene==b.scene&&a.actor==b.actor&&a.owner==b.owner&&a.inventory==b.inventory;
}
class Gate final {
public:
    // Invoke a trusted native owner synchronously on EACH input/draw/update.
    // Do not store the provider, generate it from packets, or retain engine
    // pointers beyond scoped identity comparisons. Production caller is off.
    using Witness=std::function<std::optional<Scope>()>;
private:
    const std::thread::id thread_=std::this_thread::get_id();
    const Endpoint* endpoint_{};
    std::optional<Scope> scope_;
    bool retired_=false;
    journal_view::Model model_;
    bool owner_thread()const noexcept{return thread_==std::this_thread::get_id();}
    static bool current(const Endpoint& link,const Scope& s){
        return valid(s)&&link.id()==s.peer&&link.admitted_journal_socket(s.profile,s.generation).same(s.socket);
    }
    bool refresh(const Endpoint& endpoint,const Witness& witness)noexcept{
        if(!owner_thread()||retired_||!scope_)return false;
        try{
            auto now=witness?witness():std::nullopt;
            if(&endpoint!=endpoint_||!now||!same_identity(*scope_,*now)||!current(endpoint,*now)){retire();return false;}
            // Never use Endpoint::journal() (retained old edition while a
            // delta arrives), a Pending OJ book, or local native task rows.
            const auto book=endpoint.campaign_quest_baseline(now->profile,now->generation);
            if(!book)return false; // wait; old privately retained focus may resume, never draw its old book
            const auto* old=model_.book();
            if(book->epoch!=now->generation||book->omitted||!book->revision||
               (old&&(book->revision<old->revision||(book->revision==old->revision&&book->rows!=old->rows)))){
                retire();return false;
            }
            model_.update(*book);return true;
        }catch(...){retire();return false;}
    }
public:
    Gate()=default;Gate(const Gate&)=delete;Gate& operator=(const Gate&)=delete;
    bool retired()const noexcept{return owner_thread()?retired_:true;}
    void retire()noexcept{if(owner_thread()){retired_=true;scope_.reset();endpoint_=nullptr;model_.clear();}}
    bool begin(const Endpoint& endpoint,const Witness& witness)noexcept{
        if(!owner_thread()||retired_)return false;
        if(scope_){retire();return false;}
        try{
            auto now=witness?witness():std::nullopt;
            if(!now||!current(endpoint,*now)){retire();return false;}
            scope_=std::move(now);endpoint_=&endpoint;return true;
        }catch(...){retire();return false;}
    }
    bool focus(const Endpoint& endpoint,const Witness& witness,const JournalKey& key,std::uint16_t objective)noexcept{
        return refresh(endpoint,witness)&&model_.focus(key,objective);
    }
    bool press(const Endpoint& endpoint,const Witness& witness,journal_view::Action action,std::size_t step,std::size_t last_detail=0)noexcept{
        return refresh(endpoint,witness)&&model_.press(action,step,last_detail);
    }
    // Immediate owner-frame projection only (reuse journal_view::page); never
    // publish a retained model into the global stock/Free Play HUD mailbox.
    // The callback must not yield, mutate the engine, or retain the model.
    template<class Show> bool visit(const Endpoint& endpoint,const Witness& witness,Show&& draw)noexcept{
        if(!refresh(endpoint,witness))return false;
        try{return bool(draw(static_cast<const journal_view::Model&>(model_)));}catch(...){retire();return false;}
    }
};
}
