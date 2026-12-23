#pragma once
#ifndef OXRMP_COMPANION_FACTORY_LAB
#error This fixture-only catalog entry cannot be compiled into a normal game
#endif
#include "companion_native.hpp"
#include "oxrmp/endpoint.hpp"
#include "object_factory.h"
#include <utility>

// Closed C++ catalog entry; not registered by the production build. Not a
// network packet decoder. The frontend side is intentionally unavailable.
namespace oxrmp::companion_factory {
class RegistryLab;
inline constexpr auto cls=xray::make_clsid("OX_COLD ");
inline bool cold_context() noexcept {
    return GEnv.isDedicatedServer&&!GEnv.ScriptEngine&&!g_ai_space&&!g_pGamePersistent&&!g_pGameLevel&&!g_actor;
}
inline bool fixed_section(const char* section,const char* expected_class){
    if(!pSettings||!pSettings->section_exist(section)||pSettings->line_count(section)!=3)return false;
    const auto exact=[&](const char* key,const char* expected){
        if(!pSettings->line_exist(section,key))return false;
        const auto text=pSettings->r_string(section,key);return text&&!xr_strcmp(text,expected);
    };
    return exact("class",expected_class)&&exact("max_item_mass","35")&&exact("ef_creature_type","1");
}
class Catalog final: public CObjectItemAbstract {
    friend class RegistryLab;
    struct Intent{Endpoint& host;const companion::LabLink& link;const personal::Binding& member;};
    static inline thread_local const Intent* active_{};
    static inline Catalog* installed_{};
    const CObjectFactory* owner_;
    static bool current() noexcept {return installed_&&installed_->owner_==g_object_factory&&cold_context();}
    static CSE_Abstract* create(Intent& i){
        if(active_||!current()||!fixed_section("oxrmp_companion","OX_COLD")||
           !i.host.companion_lab_current(i.link,i.member))return nullptr;
        active_=&i;
        struct End{~End(){active_=nullptr;}}end;
        return F_entity_Create("oxrmp_companion",true);
    }
public:
    explicit Catalog(const CObjectFactory& owner):CObjectItemAbstract(cls,"oxrmp_cold_fixture"),owner_(&owner){
        if(!cold_context()||installed_)std::terminate();
        installed_=this;
    }
    ~Catalog() override {if(installed_==this)installed_=nullptr;}
    ObjectFactory::ClientObjectBaseClass* client_object()const override{return nullptr;}
    CSE_Abstract* server_object(LPCSTR section)const override{
        // A caller cannot borrow/reenter/retain this permission, change its
        // section, or invoke the ordinary factory independently.
        auto* i=std::exchange(active_,nullptr);
        if(!i||!section||xr_strcmp(section,"oxrmp_companion")||installed_!=this||!current()||!fixed_section(section,"OX_COLD")||!i->host.companion_lab_current(i->link,i->member))return nullptr;
        auto* object=xr_new<companion_native::TransientActor>();
        try{return object->init();}catch(...){xr_delete(object);throw;}
    }
};
}
