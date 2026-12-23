#pragma once
#include "companion_factory_entry.hpp"
#include <array>
#include <cmath>
#include <atomic>
#include <thread>

// COLD, owner-thread-only lab. Private inheritance prevents passing the host to
// stock Connect, Process_spawn, ownership, broadcasts, ALife scripts or the UI.
// Every registered object and the single reference story object belong to this
// private xrServer. No game Level or existing save is accepted.
namespace oxrmp::companion_factory {
class RegistryLab final:private xrServer {
    struct Tag final{};
public:
    class Handle final{
        friend class RegistryLab;
        std::weak_ptr<Tag> scope_;u16 id_;std::uint64_t incarnation_;
        Handle(const std::shared_ptr<Tag>& scope,u16 id,std::uint64_t incarnation):scope_(scope),id_(id),incarnation_(incarnation){}
    public:
        u16 id()const{return id_;}
    };
private:
    struct Child{CSE_ALifeItem* item{};u16 id{};std::uint64_t birth{},possession{};};
    struct GroundRow{Child child;std::uint32_t world;std::uint64_t donor;};
    struct Debit{u16 id;std::uint64_t birth,possession;};
    struct Row{companion::LabLink link;personal::Binding member;companion_native::TransientActor* c{};u16 id{};std::uint64_t serial{};std::optional<Child> child{};std::optional<Debit> spent{};};
    static inline std::atomic<bool> exclusive_{false};
    Endpoint& endpoint_;
    const std::thread::id thread_=std::this_thread::get_id();
    std::shared_ptr<Tag> scope_=std::make_shared<Tag>();
    std::array<std::optional<Row>,7> rows_{};
    std::array<std::optional<personal::Guid>,7> issued_{};
    std::optional<Child> story_kit_{};
    std::uint64_t next_=0,stamp_=0;
    std::array<std::optional<GroundRow>,7> ground_{};
    xrClientData local_;
    CSE_ALifeCreatureActor story_{"oxrmp_lab_story"};
    struct StoryGraph final:CALifeGraphRegistry {explicit StoryGraph(CSE_ALifeCreatureActor* story){m_actor=story;}};
    StoryGraph graph_{&story_};
    const CInifile* settings_=pSettings;
    bool registered_=false,monitor_=false,allocator_fault_=false;
    std::uint32_t unexpected_send_=0;
    explicit RegistryLab(Endpoint& host):endpoint_(host){
        game=nullptr;local_.server=this;local_.ID.set(1);local_.flags.bLocal=true;local_.flags.bConnected=true;
        local_.net_Ready=TRUE;local_.net_Accepted=TRUE;SV_Client=&local_;
        net_players.AddNewClient(&local_);monitor_=true;
        try{
            story_.s_flags.set(M_SPAWN_OBJECT_ASPLAYER,true);story_.ID=PerformIDgen(u16(-1));
            try{entities.emplace(story_.ID,&story_);}catch(...){FreeID(story_.ID,0);throw;}
            story_.owner=&local_;local_.owner=&story_;registered_=true;
        }catch(...){detach_local();throw;}
    }
    void detach_local(){
        if(monitor_){net_players.FindAndEraseClient([this](IClient* c){return c==&local_;});monitor_=false;}
        SV_Client=nullptr;local_.owner=nullptr;local_.server=nullptr;
    }
    bool anchor(){
        return thread_==std::this_thread::get_id()&&Catalog::current()&&settings_==pSettings&&registered_&&!allocator_fault_&&
               graph_.actor()==&story_&&
               GetClientsCount()==1&&GetServerClient()==&local_&&ID_to_client(local_.ID)==&local_&&local_.owner==&story_&&
               story_.owner==&local_&&ID_to_entity(story_.ID)==&story_&&story_.ID_Parent==u16(-1)&&chain_ok(story_,story_kit_,false)&&
               story_.s_flags.is(M_SPAWN_OBJECT_ASPLAYER)&&story_.m_bALifeControl&&story_.can_save()&&!unexpected_send_;
    }
    static bool clean(companion_native::TransientActor& c){
        return !c.m_bALifeControl&&!c.m_bDirectControl&&!c.can_save()&&!c.m_flags.is(c.flCanSave)&&!c.m_alife_simulator&&c.ID_Parent==u16(-1)&&
               c.ID_Phantom==u16(-1)&&!c.RespawnTime&&c.m_story_id==INVALID_STORY_ID&&
               c.m_spawn_story_id==INVALID_SPAWN_STORY_ID&&c.m_tSpawnID==ALife::_SPAWN_ID(-1)&&
               !c.s_flags.is(M_SPAWN_OBJECT_LOCAL)&&!c.s_flags.is(M_SPAWN_OBJECT_ASPLAYER)&&!c.s_flags.is(M_SPAWN_OBJECT_PHANTOM);
    }
    // Never call game->OnDetach()/xrServer::entity_Destroy() here: the general
    // stock path assumes a live game/AI. We can retire only our childless transient
    // row, directly verifying pointer+id+domain before using the stock id allocator.
    bool erase(std::optional<Row>& row){
        if(!row||!row->c||ID_to_entity(row->id)!=row->c||row->c->ID!=row->id||
           row->c->owner!=&local_||!clean(*row->c)||!chain_ok(*row->c,row->child,true)||local_.owner!=&story_)return false;
        if(row->child&&!remove_kit(*row->c,row->child,true))return false;
        auto* c=row->c;entities.erase(row->id);FreeID(row->id,Device.TimerAsync());
        c->owner=nullptr;row.reset();F_entity_Destroy(c);return true;
    }
    void SendBroadcast(ClientID,NET_Packet&,u32)override{++unexpected_send_;}
    void SendTo_LL(ClientID,void*,u32,u32,u32)override{++unexpected_send_;}
public:
    RegistryLab(const RegistryLab&)=delete;
    RegistryLab& operator=(const RegistryLab&)=delete;
    static std::unique_ptr<RegistryLab> open(Endpoint& host,const companion::LabLink& link,const personal::Binding& member){
        if(!Catalog::current()||!fixed_section("oxrmp_companion","OX_COLD")||
           !fixed_section("oxrmp_lab_story","O_ACTOR")||!host.companion_lab_current(link,member))return {};
        bool expected=false;if(!exclusive_.compare_exchange_strong(expected,true))return {};
        try{return std::unique_ptr<RegistryLab>(new RegistryLab(host));}
        catch(...){exclusive_=false;throw;}
    }
    ~RegistryLab(){
        // This class never publishes object references/pointers; no other path
        // can parent or modify one. Fail closed if this invariant changes.
        for(auto& g:ground_)if(g&&!erase_ground(g))std::terminate();
        for(auto& row:rows_)if(row&&!erase(row))std::terminate();
        if(registered_){
            if(story_kit_&&!remove_kit(story_,story_kit_,false))std::terminate();
            if(ID_to_entity(story_.ID)!=&story_||!story_.children.empty()||story_.owner!=&local_)std::terminate();
            entities.erase(story_.ID);FreeID(story_.ID,Device.TimerAsync());story_.owner=nullptr;registered_=false;
        }
        detach_local();exclusive_=false;
    }
    std::optional<Handle> create(const companion::LabLink& link,const personal::Binding& member){
        if(!anchor()||!endpoint_.companion_lab_current(link,member)||next_==UINT64_MAX)return {};
        reap();std::optional<Row>* dest=nullptr;
        for(auto& row:rows_){if(!row){if(!dest)dest=&row;continue;}
            if(row->link.peer()==link.peer()||row->member.player()==member.player())return {};
        }
        if(!dest)return {};
        Row staged{link,member}; // potentially allocating copies happen before the stock map changes
        Catalog::Intent intent{endpoint_,link,member};
        auto* raw=Catalog::create(intent);if(!raw)return {};
        struct Delete{void operator()(CSE_Abstract* p)const{F_entity_Destroy(p);}};
        std::unique_ptr<CSE_Abstract,Delete> held(raw);
        auto* c=dynamic_cast<companion_native::TransientActor*>(raw);
        if(!c||!clean(*c)||!c->children.empty()||c->owner||c->ID!=u16(-1)||!anchor()||!endpoint_.companion_lab_current(link,member))return {};
        graph_.update(c); // stock non-direct-control early return, never replaces the story actor
        if(graph_.actor()!=&story_)return {};
        const auto id=PerformIDgen(u16(-1));
        try{
            if(!entities.emplace(id,c).second){allocator_fault_=true;return {};} // never release another object's ID
        }catch(...){FreeID(id,Device.TimerAsync());throw;}
        c->ID=id;c->owner=&local_;staged.id=id;staged.c=c;staged.serial=++next_;
        static_assert(std::is_nothrow_move_constructible_v<Row>);
        dest->emplace(std::move(staged));held.release();return Handle(scope_,id,next_);
    }
    bool contains(const Handle& h){
        if(!anchor()||h.scope_.lock()!=scope_)return false;
        for(const auto& row:rows_)if(row&&row->serial==h.incarnation_&&row->id==h.id_&&
            ID_to_entity(h.id_)==row->c&&row->c->ID==h.id_&&row->c->owner==&local_&&clean(*row->c)&&chain_ok(*row->c,row->child,true))
            return endpoint_.companion_lab_current(row->link,row->member);
        return false;
    }
    bool retire(const Handle& h){
        if(!anchor()||h.scope_.lock()!=scope_)return false;
        for(auto& row:rows_)if(row&&row->serial==h.incarnation_&&row->id==h.id_)return erase(row);
        return false;
    }
    unsigned reap(){unsigned n=0;if(!anchor())return n;
        const auto world=endpoint_.ground_generation();
        for(auto& g:ground_)if(g&&g->world!=world&&!erase_ground(g))allocator_fault_=true;
        for(auto& row:rows_)if(row&&!endpoint_.companion_lab_current(row->link,row->member)&&erase(row))++n;
        return n;
    }
    #include "companion_factory_medkit.inc"
    #include "companion_factory_ground.inc"
    bool story_intact(){return anchor();}
    std::size_t entity_count(){return thread_==std::this_thread::get_id()?GetEntitiesNum():0;}
};
}
