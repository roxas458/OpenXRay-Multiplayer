#pragma once
#include "remote_scene_evidence.hpp"
#include "oxrmp/local_lifetime.hpp"
namespace oxrmp::remote_scene::detail {
// Game-owner thread only. Any native pointer below is an opaque comparison key
// while an independent registration/level lifecycle observes all transitions.
// NEVER dereference remembered pointers. Production resolves the current slot.
struct Scope {
    bootstrap::Token ticket{};registry_origin::Bound origin{};
    const void* peer{};const void* level{};const void* list{};
    std::uint16_t local=UINT16_MAX,story=UINT16_MAX,guest=UINT16_MAX;
    lifetime::Mark link;
    bool valid()const{
        return link.alive()&&peer&&level&&list&&origin.scope.valid()&&registry_origin::valid(origin.origin)&&origin.origin.kind==AgentKind::stalker&&
            ticket.session&&ticket.serial&&ticket.peer>1&&ticket.epoch==origin.scope.base.epoch&&
            local!=UINT16_MAX&&story!=UINT16_MAX&&guest!=UINT16_MAX&&story!=guest&&local!=story&&local!=guest&&origin.origin.server!=story&&origin.origin.server!=guest&&
            local==origin.origin.server; // no independent SP IDs and no unproven remapping
    }
    bool same(const Scope& s)const{
        return link.same(s.link)&&ticket==s.ticket&&registry_origin::same_origin(origin,s.origin)&&peer==s.peer&&level==s.level&&list==s.list&&
               local==s.local&&story==s.story&&guest==s.guest;
    }
};
class Book final {
    enum class Phase {empty,waiting,creating,slot,registered,live,retired};
    Phase phase_=Phase::empty;
    Scope scope_{};const void* source_{};const void* object_{};
    std::shared_ptr<const unsigned char> birth_;lifetime::Mark source_life_;
    void retire(){birth_.reset();source_life_={};source_=object_=nullptr;phase_=Phase::retired;}
public:
    Book()=default;Book(const Book&)=delete;Book& operator=(const Book&)=delete;
    bool engaged()const{return scope_.link.alive()&&phase_!=Phase::empty&&phase_!=Phase::retired;}
    bool expect(const Scope& scope,const void* source,const void* previous,lifetime::Mark life){
        if(phase_!=Phase::empty||!scope.valid()||!source||previous||!life.alive())return false;
        scope_=scope;source_life_=std::move(life);source_=source;phase_=Phase::waiting;return true;
    }
    // Called at the exact stock caller after Objects.Create(), before virtual
    // net_Spawn(E). Merely finding an existing matching stalker cannot pass.
    void created(const void* list,const void* e,const void* obj,const void* occupant){
        if(list!=scope_.list||!engaged()||e!=source_)return;
        if(phase_!=Phase::waiting||!source_life_.alive()||!obj||occupant){retire();return;}
        object_=obj;phase_=Phase::creating;
    }
    // Bracket ONLY the pinned stock net_Register call, on its owner thread.
    void before(const void* list,std::uint16_t id,const void* e,const void* obj,const void* prior){
        if(list!=scope_.list||!engaged()||id!=scope_.local)return;
        if(phase_!=Phase::creating||!source_life_.alive()||e!=source_||obj!=object_||prior){retire();return;}
        phase_=Phase::slot;
    }
    void after(const void* list,std::uint16_t id,const void* obj,const void* found){
        if(list!=scope_.list||!engaged()||id!=scope_.local)return;
        if(phase_!=Phase::slot||!source_life_.alive()||obj!=object_||found!=obj){retire();return;}phase_=Phase::registered;
    }
    void completed(const void* list,const void* e,const void* obj,const void* found,bool genuine_remote){
        if(list!=scope_.list||!engaged()||e!=source_)return;
        if(phase_!=Phase::registered||!source_life_.alive()||obj!=object_||found!=obj||!genuine_remote){retire();return;}
        try{birth_=std::make_shared<const unsigned char>(0);}catch(...){retire();return;}
        source_=nullptr;source_life_={};phase_=Phase::live;
    }
    void unregistering(const void* list,std::uint16_t id,const void* obj){
        if(list==scope_.list&&engaged()&&(id==scope_.local||obj==object_))retire();
    }
    void cancel_source(const void* e){if(engaged()&&e&&e==source_)retire();}
    void fence(){if(engaged())retire();}
    void level_gone(const void* level){if(level&&level==scope_.level){retire();scope_={};phase_=Phase::empty;}}
    const Scope* active()const{return engaged()?&scope_:nullptr;}
    std::optional<Evidence> evidence()const{
        if(!engaged()||phase_!=Phase::live||!birth_)return {};
        return Evidence(birth_);
    }
    bool matches(const Evidence& proof,const Scope& now,const void* object,const void* found,bool genuine_remote){
        if(phase_!=Phase::live||proof.birth_.lock()!=birth_||!scope_.same(now))return false;
        if(!genuine_remote||!object||found!=object_){retire();return false;}
        return object==object_; // asking about another object never grants or consumes the valid lease
    }
};
}
