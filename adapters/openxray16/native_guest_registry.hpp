#pragma once
#include "resident_section.hpp"
#include "pending_resident_book.hpp"
#include "oxrmp/observer_action.hpp"
#include "oxrmp/native_guest_actor.hpp"
#include "oxrmp/endpoint.hpp"
#include "xrServer.h"
#include "xrServer_Objects_ALife_Monsters.h"
#include "object_factory.h"
#include <atomic>
#include <cmath>
#include <functional>
#include <thread>

namespace oxrmp::native_guest {
// Pre-admission native server transaction, not a gameplay actor/client.
// Requires the exact narrow xrServer friend; currently compiled only in the
// isolated native fixture. No Connect, Process_spawn, Spawn_Write, broadcasts,
// Lua, ALife registration, stock scene spawn or Ready state is involved.
class Registry final {
    using Scope=observer_control::Scope;
    using Lease=observer_control::Lease;
    using BodyPose=companion_input::BodyPose;
    static constexpr double radians=3.14159265358979323846/18000.;
public:
    struct Seed{BodyPose body;std::int16_t pitch{};};
private:
    class Actor final:public CSE_ALifeCreatureActor {
    public:
        explicit Actor(const Seed& seed):CSE_ALifeCreatureActor(resident::stock_actor_section()){
            const auto& p=seed.body;
            // Same version stamp as the stock ALife local constructor, not a
            // fabricated Spawn_Read result. Stock verify_entities requires it.
            m_wVersion=SPAWN_VERSION;m_bALifeControl=false;m_bDirectControl=false;m_bOnline=false;
            m_flags.set(flCanSave,false);m_dwMoney=0;
            s_flags.set(M_SPAWN_OBJECT_LOCAL|M_SPAWN_OBJECT_ASPLAYER|M_SPAWN_OBJECT_PHANTOM,false);
            o_Position.set(p.position[0]*.01f,p.position[1]*.01f,p.position[2]*.01f);
            o_model=float(p.yaw*radians);o_torso.yaw=o_model;o_torso.pitch=float(seed.pitch*radians);o_torso.roll=0.f;
            set_health(p.health*.001f);
        }
        bool can_save() const override{return false;}
        void spawn_supplies() override{}
        bool clean()const{
            return m_wVersion==SPAWN_VERSION&&!m_bALifeControl&&!m_bDirectControl&&!m_bOnline&&!m_alife_simulator&&
                !can_save()&&!m_flags.is(flCanSave)&&!net_Ready&&!s_flags.test(M_SPAWN_OBJECT_LOCAL|M_SPAWN_OBJECT_ASPLAYER|M_SPAWN_OBJECT_PHANTOM)&&
                ID_Parent==UINT16_MAX&&ID_Phantom==UINT16_MAX&&children.empty()&&!RespawnTime&&
                m_story_id==INVALID_STORY_ID&&m_spawn_story_id==INVALID_SPAWN_STORY_ID&&m_tSpawnID==ALife::_SPAWN_ID(-1)&&
                client_data.empty()&&!m_ini_string.size()&&!m_dwMoney;
        }
        std::optional<Seed> observed()const{
            if(!g_Alive()||!std::isfinite(o_Position.x)||!std::isfinite(o_Position.y)||!std::isfinite(o_Position.z)||
               std::abs(o_Position.x)>100000.f||std::abs(o_Position.y)>100000.f||std::abs(o_Position.z)>100000.f||
               !std::isfinite(o_model)||std::abs(o_model)>3.14160f||!std::isfinite(o_torso.pitch)||std::abs(o_torso.pitch)>1.55335f||
               !std::isfinite(get_health())||get_health()>1.f)return {};
            BodyPose p{{std::int32_t(std::lround(o_Position.x*100)),std::int32_t(std::lround(o_Position.y*100)),
                std::int32_t(std::lround(o_Position.z*100))},
                std::int16_t(std::clamp(std::lround(o_model/radians),-18000L,18000L)),
                std::uint16_t(std::lround(get_health()*1000))};
            return companion_input::valid(p)?std::optional<Seed>{{p,std::int16_t(std::clamp(std::lround(o_torso.pitch/radians),-8900L,8900L))}}:std::nullopt;
        }
    };
public:
    class Handle final {
        friend class Registry;
        lifetime::Mark book_,actor_;u16 id_;std::uint64_t birth_;
        Handle(lifetime::Mark b,lifetime::Mark a,u16 id,std::uint64_t birth):book_(b),actor_(a),id_(id),birth_(birth){}
    public:
        u16 id()const noexcept{return id_;} // real, host-side stock registry ID
    };
    // Read-only, local evidence from the actual registered CSE. No capability
    // to move it, access a mutable object, or mint a client-side Ready packet.
    using Observation=native_guest_actor::Observation;
    using Current=std::function<bool()>; // exact native Level, story graph and owner-thread world proof
    using Excluded=std::function<bool(u16)>; // true only if absent from the host ALife registry
    using Pose=std::function<std::optional<Seed>(const Lease&)>; // actual local native Body, not guest packet pose
private:
    struct Row{
        Lease lease;personal::Binding member;xrClientData* client;ClientID client_id;lifetime::Mark client_lifetime;
        std::unique_ptr<Actor> actor; lifetime::Owner mark;
        u16 id=UINT16_MAX;std::uint64_t birth{};
        Row(const Lease& l,const personal::Binding& b,xrClientData& c,lifetime::Mark client_life,std::unique_ptr<Actor> a)
            :lease(l),member(b),client(&c),client_id(c.ID),client_lifetime(client_life),actor(std::move(a)){}
    };
    Endpoint& endpoint_;xrServer& server_;CSE_ALifeCreatureActor& story_;xrClientData& host_;
    const Scope scope_;const Current current_;const Excluded excluded_;const Pose pose_;
    const std::thread::id thread_=std::this_thread::get_id();
    const CInifile* settings_=pSettings;
    // A native X-Ray process has one active server/scene owner. A new endpoint
    // must not open another Registry while any old staged row can still exist.
    static inline std::atomic<bool> exclusive_{false};
    bool owns_domain_=false;
    lifetime::Owner life_;bool fault_=false;
    // Process-wide serials and weak lease claims survive Registry replacement.
    // The exclusive owner is their only writer. A prior local grant cannot
    // mint a new CSE just because its previous Registry was torn down.
    static inline std::uint64_t birth_serial_=0;
    std::array<std::optional<Row>,bootstrap::max_guests> rows_{};
    static inline std::array<std::optional<Lease>,bootstrap::max_guests> claimed_{};
    bool story_anchor()const{
        return owns_domain_&&thread_==std::this_thread::get_id()&&settings_==pSettings&&scope_.active()&&scope_.server==&server_&&scope_.story==&story_&&
            server_.GetServerClient()==&host_&&host_.server==&server_&&host_.flags.bLocal&&host_.flags.bConnected&&
            host_.owner==&story_&&story_.owner==&host_&&story_.m_bALifeControl&&story_.s_flags.is(M_SPAWN_OBJECT_ASPLAYER)&&
            story_.can_save()&&story_.ID!=UINT16_MAX&&server_.ID_to_entity(story_.ID)==&story_&&server_.ID_to_client(host_.ID)==&host_;
    }
    bool open()const{
        return !fault_&&story_anchor()&&story_.g_Alive()&&endpoint_.ground_generation()==scope_.world&&current_&&current_();
    }
    bool candidate(const xrClientData& c)const{
        return &c!=&host_&&c.server==&server_&&c.ID.value()!=0&&c.ID.value()!=host_.ID.value()&&
            server_.ID_to_client(c.ID)==&c&&!c.flags.bLocal&&!c.flags.bConnected&&!c.net_Ready&&!c.net_Accepted&&!c.net_PassUpdates;
    }
    bool paired(const Lease& l,const personal::Binding& b)const noexcept{
        try{if(!open()||!l.alive()||l.session()!=scope_.session||l.world()!=scope_.world||l.offer().base.level!=scope_.level||
           !observer_action::matches(b,l.offer()))return false;
        const auto verified=endpoint_.observer_action_binding(l);return verified&&observer_action::same(*verified,b);
        }catch(...){return false;}
    }
    bool exact_client(const Row& r)const{
        return r.client_lifetime.alive()&&r.client&&server_.ID_to_client(r.client_id)==r.client&&candidate(*r.client);
    }
    bool enrolled(const Row& r)const{
        return exact_client(r)&&r.actor&&r.mark.mark().alive()&&r.id!=UINT16_MAX&&r.id!=story_.ID&&r.actor->ID==r.id&&
            server_.ID_to_entity(r.id)==r.actor.get()&&r.actor->owner==r.client&&r.client->owner==r.actor.get()&&
            r.actor->clean()&&excluded_&&excluded_(r.id);
    }
    Row* find(const Handle& h){
        if(!life_.mark().same(h.book_))return nullptr;
        for(auto& row:rows_)if(row&&row->id==h.id_&&row->birth==h.birth_&&row->mark.mark().same(h.actor_))return &*row;
        return nullptr;
    }
    // Only our exact childless, pre-Ready native row. Revoke local handle first
    // and unlink both owner directions before releasing the stock ID/CSE.
    bool erase(Row& r,bool unpublished=false){
        if(!story_anchor()||!exact_client(r)||!r.actor||r.id==UINT16_MAX||r.actor->ID!=r.id||
           server_.ID_to_entity(r.id)!=r.actor.get()||r.actor->owner!=r.client||r.client->owner!=r.actor.get()||
           !r.actor->clean()||(!unpublished&&(!excluded_||!excluded_(r.id))))return false;
        r.mark.retire();
        r.client->owner=nullptr;r.actor->owner=nullptr;
        server_.entities.erase(r.id);server_.FreeID(r.id,Device.TimerAsync());r.actor->ID=UINT16_MAX;
        r.actor.reset();return true;
    }
public:
    Registry(Endpoint& endpoint,xrServer& server,CSE_ALifeCreatureActor& story,xrClientData& host,
             Scope scope,Current current,Excluded excluded,Pose pose)
        :endpoint_(endpoint),server_(server),story_(story),host_(host),scope_(scope),current_(std::move(current)),
         excluded_(std::move(excluded)),pose_(std::move(pose)){
        bool expected=false;owns_domain_=exclusive_.compare_exchange_strong(expected,true);
    }
    Registry(const Registry&)=delete;Registry& operator=(const Registry&)=delete;
    // The owner MUST retire this registry before the native server/client
    // objects are released. In the closed test fixture no other writer can
    // change our row. A violated invariant is not an invitation to erase an
    // unrelated stock ID or leave a dangling pointer in the engine registry.
    ~Registry(){
        life_.retire();
        if(!owns_domain_)return;
        for(auto& row:rows_)if(row&&!erase(*row))std::terminate();
        exclusive_=false;
    }
    std::optional<Handle> create(const Lease& l,const personal::Binding& b,xrClientData& client,lifetime::Mark client_life){
        if(!paired(l,b)||!client_life.alive()||!candidate(client)||client.owner||birth_serial_==UINT64_MAX||!excluded_||!pose_)return {};
        std::optional<Row>* dest=nullptr;std::optional<Lease>* claim=nullptr;
        for(auto& row:rows_){
            if(!row){if(!dest)dest=&row;continue;}
            if(row->client==&client||row->client_lifetime.same(client_life)||row->lease.same_lifetime(l)||observer_action::same(row->member,b))return {};
        }
        for(auto& old:claimed_){
            if(old&&!old->alive())old.reset();
            if(old&&old->same_lifetime(l))return {};
            if(!old&&!claim)claim=&old;
        }
        if(!dest||!claim||!pSettings||!g_object_factory||!pSettings->section_exist("actor")||
           !pSettings->line_exist("actor","class")||!pSettings->line_exist("actor","max_item_mass")||
           !pSettings->line_exist("actor","ef_creature_type")||pSettings->r_clsid("actor","class")!=story_.m_tClassID)return {};
        const auto p=pose_(l);if(!p||!companion_input::valid(p->body)||p->pitch<-8900||p->pitch>8900)return {};
        // All potentially allocating copies complete before native ownership.
        std::optional<Lease> prepared_claim(l);
        Row stage(l,b,client,client_life,std::make_unique<Actor>(*p));
        if(!stage.actor->clean()||stage.actor->owner||stage.actor->ID!=UINT16_MAX||stage.actor->m_tClassID!=story_.m_tClassID||
           !stage.actor->observed()||!paired(l,b)||!exact_client(stage)||client.owner)return {};
        const auto id=server_.PerformIDgen(u16(-1));
        if(id==UINT16_MAX||server_.ID_to_entity(id)){fault_=true;return {};} // cannot release an ID belonging to another object
        stage.id=id;stage.actor->ID=id;
        try{
            if(!server_.entities.emplace(id,stage.actor.get()).second){fault_=true;return {};}
        }catch(...){server_.FreeID(id,Device.TimerAsync());throw;}
        stage.actor->owner=&client;client.owner=stage.actor.get();
        bool verified=false;
        try{verified=paired(l,b)&&enrolled(stage);}catch(...){}
        if(!verified){
            if(!erase(stage,true))std::terminate(); // unpublished native registration is rolled back, not left in the stock map
            return {};
        }
        stage.birth=++birth_serial_;
        auto handle=Handle(life_.mark(),stage.mark.mark(),id,stage.birth);
        static_assert(std::is_nothrow_move_constructible_v<Row>);
        static_assert(std::is_nothrow_move_assignable_v<decltype(prepared_claim)>);
        dest->emplace(std::move(stage));*claim=std::move(prepared_claim);return handle;
    }
    std::optional<Observation> resolve(const Handle& h,const Lease& l,const personal::Binding& b){
        if(thread_!=std::this_thread::get_id())return {};
        try{auto* r=find(h);
        if(!r||!r->lease.same_lifetime(l)||!observer_action::same(r->member,b)||!paired(l,b)||!enrolled(*r))return {};
        auto actual=r->actor->observed();if(!actual)return {};
        return Observation{r->id,r->client->ID.value(),actual->body,actual->pitch,r->birth,r->lease.offer().token,r->member.player(),scope_.world};
        }catch(...){return {};}
    }
    std::optional<native_guest_actor::Evidence> evidence(const Handle& h,const Lease& l,const personal::Binding& b){
        if(thread_!=std::this_thread::get_id())return {};
        try{
            const auto v=resolve(h,l,b);auto* row=find(h);
            if(!v||!row)return {};
            // Guarded read is invoked only by synchronous owner-thread publish,
            // never by a delayed ENet tick. Weak marks retire before teardown.
            return native_guest_actor::Evidence(native_guest_actor::Source(life_.mark(),row->mark.mark(),row->client_lifetime),
                l,b,*v,[this,h,l,b](){return resolve(h,l,b);});
        }catch(...){return {};}
    }
    bool retire(const Handle& h){
        if(thread_!=std::this_thread::get_id())return false;
        auto* r=find(h);if(!r||!erase(*r))return false;
        for(auto& row:rows_)if(row&&&*row==r){row.reset();return true;}return false;
    }
    unsigned reap(){
        if(thread_!=std::this_thread::get_id())return 0;
        unsigned n=0;for(auto& row:rows_)if(row&&!paired(row->lease,row->member)&&erase(*row)){row.reset();++n;}return n;
    }
};
}
