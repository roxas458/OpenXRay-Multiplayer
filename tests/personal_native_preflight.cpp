// The same stock-oriented read-only adapter body is compiled with real game
// headers by Level.cpp. Here controlled objects exercise every ownership gate
// without executing or emulating the actual game, applying gear, or starting Lua.
#include "oxrmp/personal_apply.hpp"
#include "oxrmp/handoff.hpp"
#include <chrono>
#include <cmath>
#include <cstring>
#include <iostream>
#include <set>
using u16=std::uint16_t;
enum {NO_ACTIVE_SLOT=0,KNIFE_SLOT=1,INV_SLOT_2=2,OUTFIT_SLOT=7,DETECTOR_SLOT=9,eItemPlaceSlot=20,eItemPlaceRuck=21};
constexpr auto INVALID_STORY_ID=UINT32_MAX;
struct Inv;struct CActor;
struct Obj {
    u16 id=10;CActor* parent{};bool ready=true,destroy{},script{},spawn{};
    std::uint32_t story=INVALID_STORY_ID;std::string sect{"bandage"},name{"bandage0010"};
    auto ID()const{return id;}auto H_Parent()const{return parent;}bool getReady()const{return ready;}
    bool getDestroy()const{return destroy;}auto story_id()const{return story;}bool spawn_ini()const{return spawn;}
    bool GetScriptBinderObject()const{return script;}
    const auto& cNameSect()const{return sect;}const auto& cName()const{return name;}
};
struct Eat {unsigned max=1,left=1;unsigned GetMaxUses()const{return max;}unsigned GetRemainingUses()const{return left;}};
struct Box {unsigned short m_boxCurr=20,m_boxSize=20;};
struct CInventoryItem {
    virtual ~CInventoryItem()=default;Inv* m_pInventory{};Obj o;int place=eItemPlaceRuck;
    Eat* e{};Box* box{};bool quest{},upgraded{},dropping{};float condition=1;
    auto& object(){return o;}int CurrPlace()const{return place;}bool GetDropManual()const{return dropping;}
    bool IsQuestItem()const{return quest;}bool has_any_upgrades()const{return upgraded;}bool is_helper_item()const{return false;}
    bool CanTake()const{return true;}bool CanTrade()const{return true;}float GetCondition()const{return condition;}
    auto* cast_eatable_item()const{return e;}auto* cast_weapon_ammo()const{return box;}
};
template<class T> T smart_cast(CInventoryItem* p){return dynamic_cast<T>(p);}
struct CWeaponPM:CInventoryItem{
    struct C {std::string m_ammoSect;};std::vector<std::string> m_ammoTypes{"ammo_9x18_fmj"};std::vector<C> m_magazine;
    int loaded=0;bool silencer=false;bool IsMisfire()const{return false;}bool IsScopeAttached()const{return false;}
    bool IsGrenadeLauncherAttached()const{return false;}bool IsSilencerAttached()const{return silencer;}
    int GetAmmoMagSize()const{return 8;}int GetAmmoElapsed()const{return loaded;}unsigned GetAmmoType()const{return 0;}
};
struct CCustomOutfit:CInventoryItem{};
struct CSimpleDetector:CInventoryItem{bool IsWorking()const{return false;}};
struct Inv {
    CActor* owner{};std::vector<CInventoryItem*> m_ruck,m_all,m_belt;std::array<CInventoryItem*,14> slots{};
    u16 active=0,next=0;auto GetOwner()const{return owner;}u16 FirstSlot()const{return 1;}u16 LastSlot()const{return 13;}
    auto GetNextActiveSlot()const{return next;}auto GetActiveSlot()const{return active;}unsigned ModifyFrame()const{return 5;}
    auto* ItemFromSlot(u16 s)const{return slots[s];}
};
struct CActor {Inv inv;float health=.5f;CActor(){inv.owner=this;}
    auto& inventory(){return inv;}bool Remote()const{return false;}bool getDestroy()const{return false;}
    bool getReady()const{return true;}float GetfHealth()const{return health;}
};
CActor* g_actor=nullptr;
struct Scene{struct{std::map<u16,Obj*> found;Obj* net_Find(u16 k){auto it=found.find(k);return it==found.end()?nullptr:it->second;}}Objects;
    CActor* current{};auto CurrentEntity()const{return current;}
} scene,*g_pGameLevel=&scene;
Scene& Level(){return scene;}
struct Settings{std::set<std::string> fields;bool section_exist(const char*)const{return true;}
    bool line_exist(const char*,const char* key)const{return std::strcmp(key,"class")==0||fields.count(key);}
    bool r_bool(const char*,const char*)const{return true;}
}settings,*pSettings=&settings;
namespace oxrmp::native {bool host=false,party=true;bool is_host(){return host;}
    bool shared_campaign(){return party;}std::uint64_t connection_epoch(){return 1;}}
#include "../adapters/openxray16/personal_native_body.inc"
using namespace oxrmp;namespace a=personal_apply;
#define CHECK(b) do{if(!(b)){std::cerr<<"native preflight fixture failed line "<<__LINE__<<": " #b "\n";return 1;}}while(false)
int main(){
    CActor actor;g_actor=&actor;scene.current=&actor;auto audit=[&]{return personal_native::inspect(&actor);};
    CHECK(audit().issue==a::Issue::none&&audit().observation.health==500);
    actor.health=.0004f;CHECK(audit().observation.health==1);actor.health=.5f;
    native::host=true;CHECK(audit().issue==a::Issue::not_guest);native::host=false;
    scene.current=nullptr;CHECK(audit().issue==a::Issue::wrong_actor);scene.current=&actor;
    CInventoryItem med;Eat units;med.e=&units;med.m_pInventory=&actor.inv;med.o.parent=&actor;
    actor.inv.m_ruck={&med};actor.inv.m_all={&med};scene.Objects.found[10]=&med.o;
    auto s=audit();CHECK(s.issue==a::Issue::none&&s.observation.items.size()==1&&s.observation.items[0].kind==personal::Kind::bandage);
    med.quest=true;CHECK(audit().issue==a::Issue::protected_item);med.quest=false;
    med.o.story=23;CHECK(audit().issue==a::Issue::protected_item);med.o.story=INVALID_STORY_ID;
    settings.fields.insert("use2_functor");CHECK(audit().issue==a::Issue::protected_item);settings.fields.clear();
    settings.fields.insert("custom_data");CHECK(audit().issue==a::Issue::protected_item);settings.fields.clear();
    med.o.script=true;CHECK(audit().issue==a::Issue::protected_item);med.o.script=false;
    med.o.spawn=true;CHECK(audit().issue==a::Issue::protected_item);med.o.spawn=false;
    med.upgraded=true;CHECK(audit().issue==a::Issue::protected_item);med.upgraded=false;
    med.o.name="unique";CHECK(audit().issue==a::Issue::protected_item);med.o.name="bandage0010";
    med.o.sect="quest_foo";med.o.name="quest_foo0010";CHECK(audit().issue==a::Issue::unknown_section);
    med.o.sect="bandage";med.o.name="bandage0010";units.left=0;CHECK(audit().issue==a::Issue::unsupported_state);units.left=1;
    actor.inv.m_all.push_back(&med);CHECK(audit().issue==a::Issue::ownership);actor.inv.m_all.pop_back();
    med.o.parent=nullptr;CHECK(audit().issue==a::Issue::ownership);med.o.parent=&actor;
    scene.Objects.found.clear();CHECK(audit().issue==a::Issue::ownership);scene.Objects.found[10]=&med.o;
    actor.inv.m_belt.push_back(&med);CHECK(audit().issue==a::Issue::unsupported_state);actor.inv.m_belt.clear();
    med.dropping=true;CHECK(audit().issue==a::Issue::not_quiescent);med.dropping=false;
    CWeaponPM pm;pm.o.sect="wpn_pm";pm.o.name="wpn_pm0011";pm.o.id=11;pm.place=eItemPlaceSlot;
    pm.m_pInventory=&actor.inv;pm.o.parent=&actor;pm.loaded=2;pm.m_magazine={{"ammo_9x18_fmj"},{"ammo_9x18_fmj"}};
    actor.inv.m_all.push_back(&pm);scene.Objects.found[11]=&pm.o;actor.inv.slots[2]=&pm;actor.inv.next=2;actor.inv.active=2;
    s=audit();CHECK(s.issue==a::Issue::none&&s.observation.hand==2&&s.observation.items[1].rounds==2);
    pm.silencer=true;CHECK(audit().issue==a::Issue::unsupported_state);pm.silencer=false;
    pm.m_magazine[1].m_ammoSect="ammo_9x18_pmm";CHECK(audit().issue==a::Issue::unsupported_state);
    pm.m_magazine[1].m_ammoSect="ammo_9x18_fmj";actor.inv.next=0;CHECK(audit().issue==a::Issue::not_quiescent);
    CHECK(actor.inv.m_all.size()==2&&actor.inv.m_ruck.size()==1&&actor.inv.slots[2]==&pm&&actor.health==.5f&&pm.loaded==2);
    CHECK(!a::native_isolation_available());
    std::cout<<"real adapter body/controlled stock-shaped fixture: classes, roles, ownership, slots, protection; no mutation\n";
}
